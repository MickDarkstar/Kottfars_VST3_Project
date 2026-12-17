#pragma once
#include <JuceHeader.h>

class KottfarsAudioProcessor : public juce::AudioProcessor
{
public:
    KottfarsAudioProcessor();
    ~KottfarsAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return juce::String::fromUTF8("K\xc3\xb6ttf\xc3\xa4rs"); }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    bool loadImpulseResponse(const juce::File& file);
    void resetImpulseResponse();

private:
    struct ChannelState
    {
        float inputHpState1 = 0.0f;
        float inputHpState2 = 0.0f;
        float lowMidState = 0.0f;
        float cabHpState1 = 0.0f;
        float cabHpState2 = 0.0f;
        float cabLpState1 = 0.0f;
        float cabLpState2 = 0.0f;
        float cabMidState = 0.0f;
        float envelope = 0.0f;
        float previous = 0.0f;
        bool gateOpen = false;
    };
    ChannelState channel[2];
    juce::dsp::Convolution cabinetConvolution;
    std::atomic<bool> customIrEnabled{ false };
    std::atomic<bool> resetConvolutionRequested{ false };
    double sr = 44100.0;
    float inputHpCoeff = 0.0f, lowMidCoeff = 0.0f;
    float cabHpCoeff = 0.0f, cabLpCoeff = 0.0f, cabMidCoeff = 0.0f;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KottfarsAudioProcessor)
};
