#pragma once
#include <JuceHeader.h>
#include <array>

class KottfarsAudioProcessor : public juce::AudioProcessor
{
public:
    KottfarsAudioProcessor();
    ~KottfarsAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &layouts) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;

    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return juce::String::fromUTF8("K\xc3\xb6ttf\xc3\xa4rs 1.4.1"); }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;

    juce::AudioProcessorValueTreeState parameters;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    bool loadImpulseResponse(const juce::File &file);
    void resetImpulseResponse();
    void disableCabinet();

private:
    struct Biquad
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
        float a1 = 0.0f, a2 = 0.0f;
        float x1 = 0.0f, x2 = 0.0f;
        float y1 = 0.0f, y2 = 0.0f;

        void setCoefficients(const std::array<float, 5> &coefficients) noexcept
        {
            b0 = coefficients[0];
            b1 = coefficients[1];
            b2 = coefficients[2];
            a1 = coefficients[3];
            a2 = coefficients[4];
        }

        float process(float input) noexcept
        {
            const float output = b0 * input + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
            x2 = x1;
            x1 = input;
            y2 = y1;
            y1 = output;
            return output;
        }

        void reset() noexcept
        {
            x1 = x2 = y1 = y2 = 0.0f;
        }
    };

    struct DcBlockState
    {
        float previousInput = 0.0f;
        float previousOutput = 0.0f;
    };

    struct InterstageState
    {
        float lowPass = 0.0f;
        float highPassState = 0.0f;
    };

    struct ChannelState
    {
        Biquad preHighPass;
        Biquad preMidBoost;
        std::array<DcBlockState, 4> dcBlocks;
        // Modern metal: improved interstage with 6-band impedance simulation
        std::array<InterstageState, 6> interstage;
        Biquad toneScoop;
        Biquad toneThump;
        Biquad tonePresence;
        Biquad toneBite;

        // Modern metal: multi-stage saturation chain with even/odd harmonic balance
        struct DistortionStage
        {
            float drive;
            float mix;
        };
        std::array<DistortionStage, 3> distortionStages;
        // Enhanced cabinet simulation with frequency-shaping filters
        Biquad cabHighPass;
        Biquad cabLowPass;
        float envelope = 0.0f;
        float gateGain = 0.0f;
        bool gateOpen = false;
    };

    std::array<ChannelState, 2> channel;
    juce::dsp::Oversampling<float> oversampling{
        2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true};
    juce::dsp::Convolution cabinetConvolution;
    std::atomic<bool> resetConvolutionRequested{false};
    bool defaultIrLoaded{false};
    juce::SmoothedValue<float> meatSmoother;
    juce::SmoothedValue<float> biteSmoother;
    juce::SmoothedValue<float> outputGainSmoother;
    double sr = 44100.0;
    float interstageLowPassCoeff = 0.0f;
    float interstageHighPassCoeff = 0.0f;
    float dcBlockCoeff = 0.0f;
    float gateEnvelopeAttackCoeff = 0.0f;
    float gateEnvelopeReleaseCoeff = 0.0f;
    float gateAttackCoeff = 0.0f;
    float gateReleaseCoeff = 0.0f;
    float lastMeatTarget = -1.0f;
    float lastBiteTarget = -1.0f;
    float lastOutputDb = -1000.0f;
    bool lastBoostState = false;
    bool lastActivePickupState = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KottfarsAudioProcessor)
};
