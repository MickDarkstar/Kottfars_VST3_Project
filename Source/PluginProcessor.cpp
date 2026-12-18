#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "BinaryData.h"
#include <cmath>

namespace
{
    using FilterCoefficients = std::array<float, 5>;
    constexpr double pi = 3.14159265358979323846;
    constexpr float butterworthQ1 = 0.5411961f;
    constexpr float butterworthQ2 = 1.3065630f;
    constexpr float stageBias = 0.15f;
    constexpr float stageBiasOffset = 0.1488850336f;

    FilterCoefficients normaliseCoefficients(double b0, double b1, double b2,
                                             double a0, double a1, double a2)
    {
        return {static_cast<float>(b0 / a0), static_cast<float>(b1 / a0),
                static_cast<float>(b2 / a0), static_cast<float>(a1 / a0),
                static_cast<float>(a2 / a0)};
    }

    FilterCoefficients makeHighPass(double sampleRate, float frequency, float q)
    {
        const double omega = 2.0 * pi * frequency / sampleRate;
        const double cosine = std::cos(omega);
        const double alpha = std::sin(omega) / (2.0 * q);
        return normaliseCoefficients((1.0 + cosine) * 0.5, -(1.0 + cosine),
                                     (1.0 + cosine) * 0.5, 1.0 + alpha, -2.0 * cosine, 1.0 - alpha);
    }

    FilterCoefficients makeLowPass(double sampleRate, float frequency, float q)
    {
        const double omega = 2.0 * pi * frequency / sampleRate;
        const double cosine = std::cos(omega);
        const double alpha = std::sin(omega) / (2.0 * q);
        return normaliseCoefficients((1.0 - cosine) * 0.5, 1.0 - cosine,
                                     (1.0 - cosine) * 0.5, 1.0 + alpha, -2.0 * cosine, 1.0 - alpha);
    }

    FilterCoefficients makePeak(double sampleRate, float frequency, float gainDb, float q)
    {
        const double omega = 2.0 * pi * frequency / sampleRate;
        const double cosine = std::cos(omega);
        const double alpha = std::sin(omega) / (2.0 * q);
        const double amplitude = std::pow(10.0, gainDb / 40.0);
        return normaliseCoefficients(1.0 + alpha * amplitude, -2.0 * cosine,
                                     1.0 - alpha * amplitude, 1.0 + alpha / amplitude, -2.0 * cosine,
                                     1.0 - alpha / amplitude);
    }

    FilterCoefficients makeLowShelf(double sampleRate, float frequency, float gainDb)
    {
        const double omega = 2.0 * pi * frequency / sampleRate;
        const double cosine = std::cos(omega);
        const double amplitude = std::pow(10.0, gainDb / 40.0);
        const double alpha = std::sin(omega) * 0.5 * std::sqrt(2.0);
        const double beta = 2.0 * std::sqrt(amplitude) * alpha;
        return normaliseCoefficients(amplitude * ((amplitude + 1.0) - (amplitude - 1.0) * cosine + beta),
                                     2.0 * amplitude * ((amplitude - 1.0) - (amplitude + 1.0) * cosine),
                                     amplitude * ((amplitude + 1.0) - (amplitude - 1.0) * cosine - beta),
                                     (amplitude + 1.0) + (amplitude - 1.0) * cosine + beta,
                                     -2.0 * ((amplitude - 1.0) + (amplitude + 1.0) * cosine),
                                     (amplitude + 1.0) + (amplitude - 1.0) * cosine - beta);
    }

    FilterCoefficients makeHighShelf(double sampleRate, float frequency, float gainDb)
    {
        const double omega = 2.0 * pi * frequency / sampleRate;
        const double cosine = std::cos(omega);
        const double amplitude = std::pow(10.0, gainDb / 40.0);
        const double alpha = std::sin(omega) * 0.5 * std::sqrt(2.0);
        const double beta = 2.0 * std::sqrt(amplitude) * alpha;
        return normaliseCoefficients(amplitude * ((amplitude + 1.0) + (amplitude - 1.0) * cosine + beta),
                                     -2.0 * amplitude * ((amplitude - 1.0) + (amplitude + 1.0) * cosine),
                                     amplitude * ((amplitude + 1.0) + (amplitude - 1.0) * cosine - beta),
                                     (amplitude + 1.0) - (amplitude - 1.0) * cosine + beta,
                                     2.0 * ((amplitude - 1.0) - (amplitude + 1.0) * cosine),
                                     (amplitude + 1.0) - (amplitude - 1.0) * cosine - beta);
    }
}

KottfarsAudioProcessor::KottfarsAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorEditor *KottfarsAudioProcessor::createEditor()
{
    return new KottfarsAudioProcessorEditor(*this);
}

juce::AudioProcessorValueTreeState::ParameterLayout KottfarsAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "meat", juce::String::fromUTF8("K\xc3\xb6ttfaktor"),
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.62f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "gate", "Gate", juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.75f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "output", "Output", juce::NormalisableRange<float>(-24.0f, 6.0f, 0.1f), -4.9f));
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        "cab", "Cabinet", juce::StringArray{"Megabite", "Load IR", "Bypass"}, 0));
    return layout;
}

bool KottfarsAudioProcessor::loadImpulseResponse(const juce::File &file)
{
    if (!file.existsAsFile() || !file.getFileExtension().equalsIgnoreCase(".wav"))
        return false;

    cabinetConvolution.loadImpulseResponse(file,
                                           juce::dsp::Convolution::Stereo::yes,
                                           juce::dsp::Convolution::Trim::yes,
                                           0,
                                           juce::dsp::Convolution::Normalise::yes);
    resetConvolutionRequested.store(true, std::memory_order_release);
    if (auto *cabParameter = parameters.getParameter("cab"); cabParameter != nullptr)
        cabParameter->setValueNotifyingHost(0.5f);
    return true;
}

void KottfarsAudioProcessor::resetImpulseResponse()
{
    if (auto *cabParameter = parameters.getParameter("cab"); cabParameter != nullptr)
        cabParameter->setValueNotifyingHost(0.0f);
    int defaultIrSize = 0;
    if (const char *defaultIrData = BinaryData::getNamedResource("Megabite-IR.wav", defaultIrSize);
        defaultIrData != nullptr && defaultIrSize > 0)
    {
        cabinetConvolution.loadImpulseResponse(defaultIrData,
                                               static_cast<size_t>(defaultIrSize),
                                               juce::dsp::Convolution::Stereo::yes,
                                               juce::dsp::Convolution::Trim::yes,
                                               0,
                                               juce::dsp::Convolution::Normalise::yes);
    }
    resetConvolutionRequested.store(true, std::memory_order_release);
}

void KottfarsAudioProcessor::disableCabinet()
{
    if (auto *cabParameter = parameters.getParameter("cab"); cabParameter != nullptr)
        cabParameter->setValueNotifyingHost(1.0f);
    resetConvolutionRequested.store(true, std::memory_order_release);
}

bool KottfarsAudioProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return in == out && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void KottfarsAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    const auto maximumBlockSize = static_cast<juce::uint32>(juce::jmax(1, samplesPerBlock));
    const auto outputChannels = static_cast<juce::uint32>(getTotalNumOutputChannels());
    const juce::dsp::ProcessSpec specification{sampleRate, maximumBlockSize, outputChannels};

    oversampling.initProcessing(maximumBlockSize);
    oversampling.reset();
    setLatencySamples(juce::roundToInt(oversampling.getLatencyInSamples()));
    cabinetConvolution.prepare(specification);

    int defaultIrSize = 0;
    if (const char *defaultIrData = BinaryData::getNamedResource("Megabite-IR.wav", defaultIrSize);
        defaultIrData != nullptr && defaultIrSize > 0)
    {
        cabinetConvolution.loadImpulseResponse(defaultIrData,
                                               static_cast<size_t>(defaultIrSize),
                                               juce::dsp::Convolution::Stereo::yes,
                                               juce::dsp::Convolution::Trim::yes,
                                               0,
                                               juce::dsp::Convolution::Normalise::yes);
        defaultIrLoaded = true;
    }

    const auto oversampledRate = sampleRate * static_cast<double>(oversampling.getOversamplingFactor());
    interstageLowPassCoeff = 1.0f - std::exp(-2.0f * static_cast<float>(pi) * 5500.0f / static_cast<float>(oversampledRate));
    interstageHighPassCoeff = 1.0f - std::exp(-2.0f * static_cast<float>(pi) * 90.0f / static_cast<float>(oversampledRate));
    dcBlockCoeff = std::exp(-2.0f * static_cast<float>(pi) * 20.0f / static_cast<float>(oversampledRate));
    gateEnvelopeAttackCoeff = std::exp(-1.0f / (static_cast<float>(sampleRate) * 0.002f));
    gateEnvelopeReleaseCoeff = std::exp(-1.0f / (static_cast<float>(sampleRate) * 0.075f));
    gateAttackCoeff = std::exp(-1.0f / (static_cast<float>(sampleRate) * 0.002f));
    gateReleaseCoeff = std::exp(-1.0f / (static_cast<float>(sampleRate) * 0.035f));

    const auto initialMeat = parameters.getRawParameterValue("meat")->load();
    const auto initialOutputDb = parameters.getRawParameterValue("output")->load();
    meatSmoother.reset(oversampledRate, 0.03);
    meatSmoother.setCurrentAndTargetValue(initialMeat);
    outputGainSmoother.reset(sampleRate, 0.05);
    outputGainSmoother.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(initialOutputDb));
    lastMeatTarget = initialMeat;
    lastOutputDb = initialOutputDb;

    for (auto &c : channel)
    {
        c = {};
        const auto clampedPreHpfFreq = std::clamp(110.0f + 50.0f * initialMeat, 110.0f, 155.0f);
        c.preHighPass.setCoefficients(makeHighPass(sampleRate, clampedPreHpfFreq, 0.70710678f));
        c.preMidBoost.setCoefficients(makePeak(sampleRate, 950.0f, 6.0f, 1.4f));
        c.toneScoop.setCoefficients(makePeak(sampleRate, 420.0f, -4.5f, 1.1f));
        c.toneThump.setCoefficients(makeLowShelf(sampleRate, 105.0f, 1.0f + 1.5f * initialMeat));
        c.tonePresence.setCoefficients(makeHighShelf(sampleRate, 4200.0f, 3.5f));
        c.fallbackCab[0].setCoefficients(makePeak(sampleRate, 115.0f, 2.0f, 0.9f));
        c.fallbackCab[1].setCoefficients(makePeak(sampleRate, 2400.0f, 2.5f, 1.1f));
        c.fallbackCab[2].setCoefficients(makeLowPass(sampleRate, 6200.0f, butterworthQ1));
        c.fallbackCab[3].setCoefficients(makeLowPass(sampleRate, 6200.0f, butterworthQ2));
        c.fallbackCab[4].setCoefficients(makeHighPass(sampleRate, 75.0f, butterworthQ1));
        c.fallbackCab[5].setCoefficients(makeHighPass(sampleRate, 75.0f, butterworthQ2));
    }
}

void KottfarsAudioProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &)
{
    juce::ScopedNoDenormals noDenormals;
    if (resetConvolutionRequested.exchange(false, std::memory_order_acq_rel))
        cabinetConvolution.reset();

    const int numChannels = juce::jmin(2, getTotalNumInputChannels());
    const int n = buffer.getNumSamples();
    const float meatTarget = parameters.getRawParameterValue("meat")->load();
    const float gateAmount = parameters.getRawParameterValue("gate")->load();
    const float outputDb = parameters.getRawParameterValue("output")->load();
    const int cabChoice = juce::jlimit(0, 2,
                                       juce::roundToInt(parameters.getParameter("cab")->getValue() * 2.0f));
    const bool cabConvolutionEnabled = cabChoice != 2;

    if (meatTarget != lastMeatTarget)
    {
        meatSmoother.setTargetValue(meatTarget);
        const auto highPassFrequency = 110.0f + 50.0f * meatTarget;
        const auto coefficients = makeHighPass(sr, highPassFrequency, 0.70710678f);
        for (auto &c : channel)
        {
            c.preHighPass.setCoefficients(coefficients);
            c.toneThump.setCoefficients(makeLowShelf(sr, 105.0f, 1.0f + 1.5f * meatTarget));
        }
        lastMeatTarget = meatTarget;
    }

    if (outputDb != lastOutputDb)
    {
        outputGainSmoother.setTargetValue(juce::Decibels::decibelsToGain(outputDb));
        lastOutputDb = outputDb;
    }

    const float gateOpenThreshold = juce::Decibels::decibelsToGain(-75.0f + 40.0f * gateAmount);
    const float gateCloseThreshold = gateOpenThreshold * 0.3981f;

    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto *x = buffer.getWritePointer(ch);
        auto &s = channel[ch];

        for (int i = 0; i < n; ++i)
        {
            const float input = x[i];

            // Fast transient / slow release detector drives a musical input gate.
            const float rectified = std::abs(input);
            const float envCoeff = rectified > s.envelope
                                       ? gateEnvelopeAttackCoeff
                                       : gateEnvelopeReleaseCoeff;
            s.envelope = envCoeff * s.envelope + (1.0f - envCoeff) * rectified;
            if (gateAmount < 0.001f)
                s.gateOpen = true;
            else if (s.gateOpen ? s.envelope < gateCloseThreshold : s.envelope > gateOpenThreshold)
                s.gateOpen = !s.gateOpen;

            const float gateTarget = s.gateOpen ? 1.0f : 0.0f;
            const float gateCoeff = s.gateOpen ? gateAttackCoeff : gateReleaseCoeff;
            s.gateGain = gateCoeff * s.gateGain + (1.0f - gateCoeff) * gateTarget;

            // A real guitar DI needs useful gain before the distortion stages.
            constexpr float inputSensitivityGain = 6.0f;
            x[i] = s.preMidBoost.process(s.preHighPass.process(input * inputSensitivityGain)) * s.gateGain;
        }
    }

    const juce::dsp::AudioBlock<const float> inputBlock(buffer);
    auto oversampledBlock = oversampling.processSamplesUp(inputBlock);
    const auto oversampledSamples = oversampledBlock.getNumSamples();

    for (size_t sample = 0; sample < oversampledSamples; ++sample)
    {
        const float meat = meatSmoother.getNextValue();
        const std::array<float, 4> stageDrive{
            3.2f, 4.0f, 1.2f + 9.0f * meat, 1.2f + 11.0f * meat};

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto *samples = oversampledBlock.getChannelPointer(static_cast<size_t>(ch));
            float value = samples[sample];

            for (size_t stage = 0; stage < stageDrive.size(); ++stage)
            {
                const bool biasedStage = stage < 2;
                value = std::tanh(value * stageDrive[stage] + (biasedStage ? stageBias : 0.0f));

                if (stage >= 2)
                    value = std::tanh(value * (1.35f + 0.65f * meat));

                if (biasedStage)
                {
                    auto &dc = channel[static_cast<size_t>(ch)].dcBlocks[stage];
                    const float dcBlocked = value - dc.previousInput + dcBlockCoeff * dc.previousOutput;
                    dc.previousInput = value;
                    dc.previousOutput = dcBlocked;
                    value = dcBlocked;
                }

                if (stage < 3)
                {
                    auto &filter = channel[static_cast<size_t>(ch)].interstage[stage];
                    filter.lowPass += interstageLowPassCoeff * (value - filter.lowPass);
                    filter.highPassState += interstageHighPassCoeff * (filter.lowPass - filter.highPassState);
                    value = filter.lowPass - filter.highPassState;
                }
            }

            samples[sample] = value;
        }
    }

    juce::dsp::AudioBlock<float> outputBlock(buffer);
    oversampling.processSamplesDown(outputBlock);

    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto *samples = buffer.getWritePointer(ch);
        auto &state = channel[static_cast<size_t>(ch)];
        for (int i = 0; i < n; ++i)
        {
            float value = state.toneScoop.process(samples[i]);
            value = state.toneThump.process(value);
            value = state.tonePresence.process(value);

            // The bundled Megabite IR and custom IRs replace the algorithmic cab.
            // Only cab bypass mode returns the post-EQ preamp directly.

            samples[i] = value;
        }
    }

    if (cabConvolutionEnabled)
    {
        juce::dsp::AudioBlock<float> block(buffer);
        juce::dsp::ProcessContextReplacing<float> context(block);
        cabinetConvolution.process(context);
    }

    for (int i = 0; i < n; ++i)
    {
        const float outputGain = outputGainSmoother.getNextValue();
        for (int ch = 0; ch < numChannels; ++ch)
            buffer.getWritePointer(ch)[i] *= outputGain;
    }

    for (int ch = numChannels; ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear(ch, 0, n);
}

void KottfarsAudioProcessor::getStateInformation(juce::MemoryBlock &destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void KottfarsAudioProcessor::setStateInformation(const void *data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter()
{
    return new KottfarsAudioProcessor();
}
