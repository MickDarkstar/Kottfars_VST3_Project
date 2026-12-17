#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

KottfarsAudioProcessor::KottfarsAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorEditor* KottfarsAudioProcessor::createEditor()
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
    return layout;
}

bool KottfarsAudioProcessor::loadImpulseResponse(const juce::File& file)
{
    if (!file.existsAsFile() || !file.getFileExtension().equalsIgnoreCase(".wav"))
        return false;

    cabinetConvolution.loadImpulseResponse(file,
        juce::dsp::Convolution::Stereo::yes,
        juce::dsp::Convolution::Trim::yes,
        0,
        juce::dsp::Convolution::Normalise::yes);
    resetConvolutionRequested.store(true, std::memory_order_release);
    customIrEnabled.store(true, std::memory_order_release);
    return true;
}

void KottfarsAudioProcessor::resetImpulseResponse()
{
    customIrEnabled.store(false, std::memory_order_release);
    resetConvolutionRequested.store(true, std::memory_order_release);
}

bool KottfarsAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return in == out && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void KottfarsAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    cabinetConvolution.prepare({ sampleRate, static_cast<juce::uint32>(samplesPerBlock),
        static_cast<juce::uint32>(getTotalNumOutputChannels()) });
    // Two cascaded first-order stages form the preamp and speaker band limits.
    inputHpCoeff = 1.0f - std::exp(-2.0f * juce::MathConstants<float>::pi * 95.0f / (float) sr);
    lowMidCoeff = 1.0f - std::exp(-2.0f * juce::MathConstants<float>::pi * 320.0f / (float) sr);
    cabHpCoeff = 1.0f - std::exp(-2.0f * juce::MathConstants<float>::pi * 75.0f / (float) sr);
    cabLpCoeff = 1.0f - std::exp(-2.0f * juce::MathConstants<float>::pi * 6500.0f / (float) sr);
    cabMidCoeff = 1.0f - std::exp(-2.0f * juce::MathConstants<float>::pi * 1600.0f / (float) sr);
    for (auto& c : channel) c = {};
}

void KottfarsAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if (resetConvolutionRequested.exchange(false, std::memory_order_acq_rel))
        cabinetConvolution.reset();

    const int numChannels = juce::jmin(2, getTotalNumInputChannels());
    const int n = buffer.getNumSamples();
    const float meat = parameters.getRawParameterValue("meat")->load();
    const float gateAmount = parameters.getRawParameterValue("gate")->load();
    const float outputDb = parameters.getRawParameterValue("output")->load();
    const bool useCustomIr = customIrEnabled.load(std::memory_order_acquire);

    // The single gain control drives two smooth stages after pre-EQ.
    const float preampDrive = 1.0f + 11.0f * std::pow(meat, 1.45f);
    const float powerStageDrive = 1.4f + 1.8f * meat;
    const float asymmetry = 0.018f * meat;
    const float outputTrim = juce::Decibels::decibelsToGain(outputDb);
    const float gateOpenThreshold = juce::Decibels::decibelsToGain(-75.0f + 40.0f * gateAmount);
    const float gateCloseThreshold = gateOpenThreshold * 0.3981f;
    const float attack = std::exp(-1.0f / ((float) sr * 0.002f));
    const float release = std::exp(-1.0f / ((float) sr * 0.075f));
    const float gateRelease = std::exp(-1.0f / ((float) sr * 0.035f));

    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* x = buffer.getWritePointer(ch);
        auto& s = channel[ch];

        for (int i = 0; i < n; ++i)
        {
            const float input = x[i];

            // Fast transient / slow release detector drives a musical input gate.
            const float rectified = std::abs(input);
            const float envCoeff = rectified > s.envelope ? attack : release;
            s.envelope = envCoeff * s.envelope + (1.0f - envCoeff) * rectified;
            if (s.gateOpen ? s.envelope < gateCloseThreshold : s.envelope > gateOpenThreshold)
                s.gateOpen = !s.gateOpen;

            const float gateTarget = s.gateOpen ? 1.0f : 0.0f;
            const float gateCoeff = s.gateOpen ? attack : gateRelease;
            s.previous = gateCoeff * s.previous + (1.0f - gateCoeff) * gateTarget;
            const float gate = s.previous;

            // Tight low end before the nonlinear stage.
            s.inputHpState1 += inputHpCoeff * (input - s.inputHpState1);
            const float highPassed1 = input - s.inputHpState1;
            s.inputHpState2 += inputHpCoeff * (highPassed1 - s.inputHpState2);
            const float highPassed = highPassed1 - s.inputHpState2;
            s.lowMidState += lowMidCoeff * (highPassed - s.lowMidState);
            const float tightened = highPassed - 0.20f * s.lowMidState;
            const float pushed = tightened * preampDrive * gate;

            // Staged clipping adds gain while preserving pick attack and note separation.
            const float preampStage = std::tanh(pushed);
            const float powerStage = std::tanh(preampStage * powerStageDrive);
            const float shaped = std::tanh(powerStage * (1.15f + 0.55f * meat)
                + asymmetry * powerStage * powerStage);
            const float saturated = shaped * outputTrim;

            if (useCustomIr)
            {
                x[i] = saturated;
            }
            else
            {
                // Speaker bandwidth with a restrained modern-metal presence lift.
                s.cabHpState1 += cabHpCoeff * (saturated - s.cabHpState1);
                const float cabHighPassed1 = saturated - s.cabHpState1;
                s.cabHpState2 += cabHpCoeff * (cabHighPassed1 - s.cabHpState2);
                const float cabHighPassed = cabHighPassed1 - s.cabHpState2;
                s.cabLpState1 += cabLpCoeff * (cabHighPassed - s.cabLpState1);
                s.cabLpState2 += cabLpCoeff * (s.cabLpState1 - s.cabLpState2);
                const float cab = s.cabLpState2;
                s.cabMidState += cabMidCoeff * (cab - s.cabMidState);
                const float upperMid = cab - s.cabMidState;
                const float y = s.cabMidState * 0.78f + upperMid * (1.02f + 0.12f * meat);

                // Output safety: smooth saturation catches occasional overs.
                x[i] = 0.94f * std::tanh(y * 1.12f);
            }
        }
    }

    if (useCustomIr)
    {
        juce::dsp::AudioBlock<float> block(buffer);
        juce::dsp::ProcessContextReplacing<float> context(block);
        cabinetConvolution.process(context);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* x = buffer.getWritePointer(ch);
            for (int i = 0; i < n; ++i)
                x[i] = 0.94f * std::tanh(x[i] * 1.12f);
        }
    }

    for (int ch = numChannels; ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear(ch, 0, n);
}

void KottfarsAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void KottfarsAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new KottfarsAudioProcessor();
}
