#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class MetalKnobLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider(juce::Graphics &, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider &) override;
};

class KottfarsAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit KottfarsAudioProcessorEditor(KottfarsAudioProcessor &);
    ~KottfarsAudioProcessorEditor() override;
    void paint(juce::Graphics &) override;
    void paintOverChildren(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void resized() override;

private:
    KottfarsAudioProcessor &processor;
    MetalKnobLookAndFeel metalLookAndFeel;
    juce::Slider meatSlider;
    juce::Slider biteSlider;
    juce::Slider gateSlider;
    juce::Slider outputSlider;

    juce::Label titleLabel;
    juce::Label subtitleLabel;
    juce::Label biteLabel;
    juce::Label gainLabel;
    juce::Label gainValueLabel;
    juce::Label gateLabel;
    juce::Label outputLabel;
    juce::Label sloganLabel;
    juce::Label irStatusLabel;
    juce::Label versionLabel;
    juce::TextButton loadIrButton{"LOAD IR"};
    juce::TextButton resetIrButton{"RESET IR"};
    juce::TextButton bypassCabButton{"CAB BYPASS"};
    juce::TextButton boostButton{"BOOST: ON"};
    juce::TextButton pickupButton{"PICKUP: ACTIVE"};
    juce::TextButton aboutButton{"?"};
    bool aboutOverlayVisible = false;
    std::unique_ptr<juce::FileChooser> fileChooser;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> meatAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gateAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outputAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> biteAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> boostAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> pickupAttachment;

    void openIrChooser();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KottfarsAudioProcessorEditor)
};
