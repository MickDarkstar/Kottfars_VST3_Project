#include "PluginEditor.h"

#ifndef JucePlugin_VersionString
#define JucePlugin_VersionString "1.4.1"
#endif

void MetalKnobLookAndFeel::drawRotarySlider(juce::Graphics &g, int x, int y, int width, int height,
                                            float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle, juce::Slider &)
{
    const float centreX = (float)x + (float)width * 0.5f;
    const float centreY = (float)y + (float)height * 0.5f;
    const float radius = juce::jmin((float)width, (float)height) * 0.5f;
    const float ringRadius = radius - 5.0f;
    const float knobRadius = radius * 0.72f;
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    juce::Path track;
    track.addCentredArc(centreX, centreY, ringRadius, ringRadius, 0.0f,
                        rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(juce::Colour(0xff38383c));
    g.strokePath(track, juce::PathStrokeType(2.0f));

    juce::Path activeArc;
    activeArc.addCentredArc(centreX, centreY, ringRadius, ringRadius, 0.0f,
                            rotaryStartAngle, angle, true);
    g.setColour(juce::Colour(0x33ff3b1d));
    g.strokePath(activeArc, juce::PathStrokeType(9.0f));
    g.setColour(juce::Colour(0x88ff3b1d));
    g.strokePath(activeArc, juce::PathStrokeType(5.0f));
    g.setColour(juce::Colour(0xffff3b1d));
    g.strokePath(activeArc, juce::PathStrokeType(2.2f));

    g.setColour(juce::Colour(0x55000000));
    g.fillEllipse(centreX - knobRadius, centreY - knobRadius + 3.0f,
                  knobRadius * 2.0f, knobRadius * 2.0f);

    juce::ColourGradient metal(juce::Colour(0xff46484c), centreX, centreY - knobRadius,
                               juce::Colour(0xff191a1c), centreX, centreY + knobRadius, false);
    g.setGradientFill(metal);
    g.fillEllipse(centreX - knobRadius, centreY - knobRadius,
                  knobRadius * 2.0f, knobRadius * 2.0f);
    g.setColour(juce::Colour(0xff5a5c60));
    g.drawEllipse(centreX - knobRadius, centreY - knobRadius,
                  knobRadius * 2.0f, knobRadius * 2.0f, 1.2f);
    g.setColour(juce::Colour(0xff252629));
    g.drawEllipse(centreX - knobRadius + 5.0f, centreY - knobRadius + 5.0f,
                  knobRadius * 2.0f - 10.0f, knobRadius * 2.0f - 10.0f, 1.0f);

    const float indicatorInner = knobRadius * 0.40f;
    const float indicatorOuter = knobRadius * 0.78f;
    const juce::Point<float> indicatorStart(centreX + std::sin(angle) * indicatorInner,
                                            centreY - std::cos(angle) * indicatorInner);
    const juce::Point<float> indicatorEnd(centreX + std::sin(angle) * indicatorOuter,
                                          centreY - std::cos(angle) * indicatorOuter);
    g.setColour(juce::Colour(0xfff4f1ed));
    g.drawLine({indicatorStart, indicatorEnd}, 2.4f);
}

KottfarsAudioProcessorEditor::KottfarsAudioProcessorEditor(KottfarsAudioProcessor &p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(400, 550);
    setResizable(false, false);

    auto styleLabel = [](juce::Label &label, const juce::String &text, float fontSize,
                         juce::Colour colour, float tracking = 0.0f)
    {
        label.setText(text, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.setFont(juce::Font(juce::FontOptions(fontSize, juce::Font::bold))
                          .withExtraKerningFactor(tracking));
        label.setColour(juce::Label::textColourId, colour);
    };

    styleLabel(titleLabel, juce::String::fromUTF8("K\xc3\xb6ttf\xc3\xa4rs"),
               24.0f, juce::Colour(0xfff0efed), 0.12f);
    styleLabel(subtitleLabel, "MODERN METAL AMPLIFIER", 9.0f, juce::Colour(0xff99999d), 0.12f);
    styleLabel(gainLabel, juce::String::fromUTF8("K\xc3\xb6ttfaktor"),
               12.0f, juce::Colour(0xffd8d7d4), 0.08f);
    styleLabel(gainValueLabel, "62%", 14.0f, juce::Colour(0xffff6848), 0.04f);
    styleLabel(biteLabel, "BITE", 9.0f, juce::Colour(0xffa8a8aa), 0.12f);
    addAndMakeVisible(biteLabel);
    styleLabel(gateLabel, "GATE", 9.0f, juce::Colour(0xffa8a8aa), 0.12f);
    styleLabel(outputLabel, "OUTPUT", 9.0f, juce::Colour(0xffa8a8aa), 0.12f);
    styleLabel(sloganLabel, "One knob. Maximum meat.", 8.0f, juce::Colour(0xffb6a09a), 0.03f);
    styleLabel(irStatusLabel, "BUILT-IN CAB", 8.0f, juce::Colour(0xff929296), 0.06f);
    styleLabel(versionLabel, juce::String("VERSION ") + JucePlugin_VersionString,
               8.0f, juce::Colour(0xff77777b), 0.04f);
    irStatusLabel.setMinimumHorizontalScale(0.65f);

    for (auto *label : {&titleLabel, &subtitleLabel, &gainLabel, &gainValueLabel,
                        &gateLabel, &outputLabel, &sloganLabel, &irStatusLabel, &versionLabel})
        addAndMakeVisible(*label);

    meatSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    meatSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    meatSlider.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,
                                   juce::MathConstants<float>::pi * 2.75f, true);
    meatSlider.setLookAndFeel(&metalLookAndFeel);
    addAndMakeVisible(meatSlider);

    biteSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    biteSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    biteSlider.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,
                                   juce::MathConstants<float>::pi * 2.75f, true);
    biteSlider.setLookAndFeel(&metalLookAndFeel);
    addAndMakeVisible(biteSlider);

    gateSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    gateSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    gateSlider.setLookAndFeel(&metalLookAndFeel);
    addAndMakeVisible(gateSlider);

    outputSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    outputSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    outputSlider.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,
                                     juce::MathConstants<float>::pi * 2.75f, true);
    outputSlider.setLookAndFeel(&metalLookAndFeel);
    addAndMakeVisible(outputSlider);

    meatAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.parameters, "meat", meatSlider);
    biteAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.parameters, "bite", biteSlider);
    gateAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.parameters, "gate", gateSlider);
    outputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.parameters, "output", outputSlider);

    for (auto *toggle : {&boostButton, &pickupButton})
    {
        toggle->setClickingTogglesState(true);
        toggle->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff252629));
        toggle->setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff38221e));
        toggle->setColour(juce::TextButton::textColourOffId, juce::Colour(0xffa8a8aa));
        toggle->setColour(juce::TextButton::textColourOnId, juce::Colour(0xffff6848));
        toggle->setMouseCursor(juce::MouseCursor::PointingHandCursor);
        addAndMakeVisible(*toggle);
    }

    boostAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.parameters, "boost", boostButton);
    pickupAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.parameters, "activePickup", pickupButton);

    boostButton.onStateChange = [this]
    {
        boostButton.setButtonText(boostButton.getToggleState() ? "BOOST: ON" : "BOOST: OFF");
    };
    pickupButton.onStateChange = [this]
    {
        pickupButton.setButtonText(pickupButton.getToggleState() ? "PICKUP: ACTIVE" : "PICKUP: PASSIVE");
    };
    boostButton.onStateChange();
    pickupButton.onStateChange();

    meatSlider.onValueChange = [this]
    {
        gainValueLabel.setText(juce::String(juce::roundToInt(meatSlider.getValue() * 100.0)) + "%",
                               juce::dontSendNotification);
    };
    meatSlider.onValueChange();

    for (auto *button : {&loadIrButton, &resetIrButton, &bypassCabButton})
    {
        button->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff252629));
        button->setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff38393d));
        button->setColour(juce::TextButton::textColourOffId, juce::Colour(0xffe6e5e2));
        button->setColour(juce::TextButton::textColourOnId, juce::Colour(0xffff6848));
        button->setMouseCursor(juce::MouseCursor::PointingHandCursor);
        addAndMakeVisible(*button);
    }
    loadIrButton.onClick = [this]
    { openIrChooser(); };
    resetIrButton.onClick = [this]
    {
        processor.resetImpulseResponse();
        irStatusLabel.setText("MEGABITE", juce::dontSendNotification);
    };
    bypassCabButton.onClick = [this]
    {
        processor.disableCabinet();
        irStatusLabel.setText("CAB BYPASSED", juce::dontSendNotification);
    };
    aboutButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff252629));
    aboutButton.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff38393d));
    aboutButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffa8a8aa));
    aboutButton.setColour(juce::TextButton::textColourOnId, juce::Colour(0xffff6848));
    aboutButton.setMouseCursor(juce::MouseCursor::PointingHandCursor);
    aboutButton.onClick = [this]
    {
        aboutOverlayVisible = !aboutOverlayVisible;
        repaint();
    };
    addAndMakeVisible(aboutButton);
}

KottfarsAudioProcessorEditor::~KottfarsAudioProcessorEditor()
{
    meatSlider.setLookAndFeel(nullptr);
    biteSlider.setLookAndFeel(nullptr);
    gateSlider.setLookAndFeel(nullptr);
    outputSlider.setLookAndFeel(nullptr);
}

void KottfarsAudioProcessorEditor::openIrChooser()
{
    fileChooser = std::make_unique<juce::FileChooser>("Load Cabinet IR", juce::File{}, "*.wav");
    juce::Component::SafePointer<KottfarsAudioProcessorEditor> safeThis(this);
    fileChooser->launchAsync(
        juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
        [safeThis](const juce::FileChooser &chooser)
        {
            if (safeThis == nullptr)
                return;

            const auto selectedFile = chooser.getResult();
            safeThis->fileChooser.reset();
            if (!selectedFile.existsAsFile())
                return;

            if (safeThis->processor.loadImpulseResponse(selectedFile))
                safeThis->irStatusLabel.setText(selectedFile.getFileName(), juce::dontSendNotification);
            else
                safeThis->irStatusLabel.setText("WAV FILE REQUIRED", juce::dontSendNotification);
        });
}

void KottfarsAudioProcessorEditor::paint(juce::Graphics &g)
{
    g.fillAll(juce::Colour(0xff161618));
    g.setColour(juce::Colour(0xff343539));
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(7.5f), 9.0f, 1.0f);
    g.setColour(juce::Colour(0xff222326));
    g.drawLine(28.0f, 79.0f, 372.0f, 79.0f, 1.0f);
    g.drawLine(24.0f, 402.0f, 376.0f, 402.0f, 1.0f);
}

void KottfarsAudioProcessorEditor::resized()
{
    titleLabel.setBounds(24, 25, 352, 30);
    subtitleLabel.setBounds(24, 57, 352, 17);
    sloganLabel.setBounds(24, 74, 352, 14);
    meatSlider.setBounds(90, 91, 220, 220);
    gainLabel.setBounds(24, 316, 352, 18);
    gainValueLabel.setBounds(24, 337, 352, 22);
    boostButton.setBounds(28, 366, 166, 25);
    pickupButton.setBounds(206, 366, 166, 25);
    aboutButton.setBounds(354, 18, 26, 22);
    versionLabel.setBounds(20, 512, 120, 18);

    gateLabel.setBounds(20, 414, 104, 16);
    gateSlider.setBounds(20, 440, 104, 36);

    biteLabel.setBounds(126, 414, 66, 16);
    biteSlider.setBounds(126, 438, 66, 66);

    outputLabel.setBounds(192, 414, 66, 16);
    outputSlider.setBounds(192, 438, 66, 66);

    loadIrButton.setBounds(264, 428, 114, 28);
    resetIrButton.setBounds(264, 459, 114, 25);
    bypassCabButton.setBounds(264, 487, 114, 25);
    irStatusLabel.setBounds(260, 515, 122, 16);
}

void KottfarsAudioProcessorEditor::paintOverChildren(juce::Graphics &g)
{
    if (!aboutOverlayVisible)
        return;

    // Dim background
    g.fillAll(juce::Colour(0xcc0d0d0f));

    // Centered dark metal card
    const auto card = getLocalBounds().toFloat().reduced(42.0f, 135.0f);
    g.setColour(juce::Colour(0xff1b1c1f));
    g.fillRoundedRectangle(card, 10.0f);
    g.setColour(juce::Colour(0xffff3b1d));
    g.drawRoundedRectangle(card, 10.0f, 1.4f);

    g.setColour(juce::Colour(0xfff0efed));
    g.setFont(juce::Font(juce::FontOptions(22.0f, juce::Font::bold)).withExtraKerningFactor(0.10f));
    g.drawText(juce::String::fromUTF8("K\xc3\xb6ttf\xc3\xa4rs"),
               card.withTrimmedTop(24.0f).removeFromTop(28.0f), juce::Justification::centred);

    g.setColour(juce::Colour(0xffff6848));
    g.setFont(juce::Font(juce::FontOptions(13.0f, juce::Font::bold)).withExtraKerningFactor(0.08f));
    g.drawText("FEHRM AUDIO",
               card.withTrimmedTop(64.0f).removeFromTop(22.0f), juce::Justification::centred);

    g.setColour(juce::Colour(0xffd8d7d4));
    g.setFont(juce::Font(juce::FontOptions(12.0f, juce::Font::plain)));
    g.drawText("Created by BjazzZ",
               card.withTrimmedTop(90.0f).removeFromTop(20.0f), juce::Justification::centred);

    g.setColour(juce::Colour(0xff88888c));
    g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::plain)));
    g.drawText(juce::String("Version ") + JucePlugin_VersionString + "  |  VST3 / Standalone",
               card.withTrimmedTop(122.0f).removeFromTop(18.0f), juce::Justification::centred);

    g.setColour(juce::Colour(0xff66666a));
    g.setFont(juce::Font(juce::FontOptions(9.5f, juce::Font::plain)));
    g.drawText("Click anywhere to close",
               card.withTrimmedBottom(16.0f).removeFromBottom(16.0f), juce::Justification::centred);
}

void KottfarsAudioProcessorEditor::mouseDown(const juce::MouseEvent &)
{
    if (aboutOverlayVisible)
    {
        aboutOverlayVisible = false;
        repaint();
    }
}
