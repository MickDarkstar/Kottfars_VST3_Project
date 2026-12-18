#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "BinaryData.h"
#include <algorithm>
#include <cmath>

namespace
{
    using FilterCoefficients = std::array<float, 5>;
    constexpr double pi = 3.14159265358979323846;
    constexpr float stageBias = 0.16f;
    constexpr float stageBiasOffset = 0.15864850f;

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

    interstageLowPassCoeff = 1.0f - std::exp(-2.0f * static_cast<float>(pi) * 5800.0f / static_cast<float>(oversampledRate));
    interstageHighPassCoeff = 1.0f - std::exp(-2.0f * static_cast<float>(pi) * 95.0f / static_cast<float>(oversampledRate));
    dcBlockCoeff = std::exp(-2.0f * static_cast<float>(pi) * 20.0f / static_cast<float>(oversampledRate));

    gateEnvelopeAttackCoeff = std::exp(-1.0f / (static_cast<float>(sampleRate) * 0.0015f));
    gateEnvelopeReleaseCoeff = std::exp(-1.0f / (static_cast<float>(sampleRate) * 0.055f));
    gateAttackCoeff = std::exp(-1.0f / (static_cast<float>(sampleRate) * 0.0015f));
    gateReleaseCoeff = std::exp(-1.0f / (static_cast<float>(sampleRate) * 0.025f));

    const auto initialMeat = parameters.getRawParameterValue("meat")->load();
    const auto initialOutputDb = parameters.getRawParameterValue("output")->load();
    meatSmoother.reset(oversampledRate, 0.02);
    meatSmoother.setCurrentAndTargetValue(initialMeat);
    outputGainSmoother.reset(sampleRate, 0.04);
    outputGainSmoother.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(initialOutputDb));
    lastMeatTarget = initialMeat;
    lastOutputDb = initialOutputDb;

    for (auto &c : channel)
    {
        c = {};
        const float clampedPreHpfFreq = std::clamp(115.0f + 45.0f * initialMeat, 115.0f, 160.0f);
        c.preHighPass.setCoefficients(makeHighPass(sampleRate, clampedPreHpfFreq, 0.70710678f));
        c.preMidBoost.setCoefficients(makePeak(sampleRate, 920.0f, 6.5f, 1.35f));
        c.toneScoop.setCoefficients(makePeak(sampleRate, 410.0f, -4.5f, 1.15f));
        c.toneThump.setCoefficients(makeLowShelf(sampleRate, 100.0f, 1.0f + 1.5f * initialMeat));
        c.tonePresence.setCoefficients(makeHighShelf(sampleRate, 4200.0f, 3.5f));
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
        const float clampedPreHpfFreq = std::clamp(115.0f + 45.0f * meatTarget, 115.0f, 160.0f);
        const auto hpfCoeffs = makeHighPass(sr, clampedPreHpfFreq, 0.70710678f);
        const auto thumpCoeffs = makeLowShelf(sr, 100.0f, 1.0f + 1.5f * meatTarget);
        for (auto &c : channel)
        {
            c.preHighPass.setCoefficients(hpfCoeffs);
            c.toneThump.setCoefficients(thumpCoeffs);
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

            constexpr float inputSensitivityGain = 7.5f;
            const float conditioned = s.preMidBoost.process(s.preHighPass.process(input * inputSensitivityGain));
            x[i] = conditioned * s.gateGain;
        }
    }

    const juce::dsp::AudioBlock<const float> inputBlock(buffer);
    auto oversampledBlock = oversampling.processSamplesUp(inputBlock);
    const auto oversampledSamples = oversampledBlock.getNumSamples();

    for (size_t sample = 0; sample < oversampledSamples; ++sample)
    {
        const float meat = meatSmoother.getNextValue();
        const float stageDrives[4] = {
            2.4f + 2.2f * meat,
            2.8f + 4.8f * meat,
            3.2f + 6.5f * meat,
            2.2f + 3.8f * meat};

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto *samples = oversampledBlock.getChannelPointer(static_cast<size_t>(ch));
            auto &s = channel[static_cast<size_t>(ch)];
            float value = samples[sample];

            for (int stage = 0; stage < 4; ++stage)
            {
                const float biasedInput = value * stageDrives[stage] + stageBias;
                value = std::tanh(biasedInput) - stageBiasOffset;

                auto &dc = s.dcBlocks[static_cast<size_t>(stage)];
                const float dcBlocked = value - dc.previousInput + dcBlockCoeff * dc.previousOutput;
                dc.previousInput = value;
                dc.previousOutput = dcBlocked;
                value = dcBlocked;

                if (stage < 3)
                {
                    auto &filter = s.interstage[static_cast<size_t>(stage)];
                    filter.lowPass += interstageLowPassCoeff * (value - filter.lowPass);
                    filter.highPassState += interstageHighPassCoeff * (filter.lowPass - filter.highPassState);
                    value = filter.lowPass - filter.highPassState;
                }
            }

            samples[sample] = std::tanh(value * 1.45f) * 0.85f;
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