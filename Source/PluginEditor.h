#pragma once
#include "PluginProcessor.h"
#include <array>
#include <memory>

struct ReelMeLookAndFeel : public juce::LookAndFeel_V4
{
    float possession = 0.35f;
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;
};

class HBNReelMeAudioProcessorEditor : public juce::AudioProcessorEditor,
                                        private juce::Timer
{
public:
    explicit HBNReelMeAudioProcessorEditor (HBNReelMeAudioProcessor&);
    ~HBNReelMeAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label name;
        juce::Label value;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>
            attachment;
        juce::String parameterId;
    };

    void timerCallback() override;
    void setupKnob (Knob& knob, const juce::String& parameterId,
                    const juce::String& displayName);
    void setTab (int tab);
    void updateControls();
    void savePreset();
    void loadPreset();
    float possession01() const;
    juce::Colour mixColour (juce::Colour vintage, juce::Colour possessed) const;

    HBNReelMeAudioProcessor& processor;
    ReelMeLookAndFeel lookAndFeel;

    juce::ComboBox presetBox;
    std::array<juce::TextButton, 8> formatButtons;
    std::array<juce::TextButton, 8> transportButtons;
    juce::TextButton savePresetButton { "SAVE" }, loadPresetButton { "LOAD" };
    std::array<juce::TextButton, 5> tabButtons;
    std::array<Knob, 6> tabKnobs;
    Knob possessionKnob;
    Knob speedKnob;
    Knob mixKnob;

    juce::ComboBox nominalBox, rateBox, divisionBox, delayModeBox;
    juce::ToggleButton echoSyncButton { "SYNC" }, feedbackSyncButton { "FB SYNC" };
    juce::Label nominalLabel, rateLabel, divisionLabel, delayModeLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>
        nominalAttachment, rateAttachment, divisionAttachment, delayModeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>
        echoSyncAttachment, feedbackSyncAttachment;
    int nominalFormatShown = -1;

    juce::Slider jumpSlider, limiterSlider, outputSlider;
    juce::Label jumpLabel, limiterLabel, outputLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>
        jumpAttachment, limiterAttachment, outputAttachment;

    int currentTab = 1; // Motion
    float uiScale = 1.0f;
    std::unique_ptr<juce::FileChooser> fileChooser;
    float reelAngle = 0.0f;
    juce::Rectangle<int> deckWindow, sidePanel, bufferArea, footerArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HBNReelMeAudioProcessorEditor)
};
