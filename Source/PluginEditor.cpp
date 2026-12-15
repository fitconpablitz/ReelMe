#include "PluginEditor.h"
#include <cmath>

namespace
{
juce::Colour c (juce::uint32 argb) { return juce::Colour (argb); }
}

void ReelMeLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y,
                                            int width, int height,
                                            float sliderPos, float startAngle,
                                            float endAngle, juce::Slider&)
{
    const float p = juce::jlimit (0.0f, 1.0f, possession);
    const auto accent = c (0xffc6532c).interpolatedWith (c (0xffd91424), p);
    const auto track = c (0xff8a6b4a).interpolatedWith (c (0xff63343a), p);
    const auto dialOuter = c (0xff4a3524).interpolatedWith (c (0xff130a0c), p);
    const auto dialInner = c (0xff8a6b4a).interpolatedWith (c (0xff5c3438), p);
    const auto pointer = c (0xfff0dfbd).interpolatedWith (c (0xffb9ff3c), p);

    auto bounds = juce::Rectangle<float> ((float) x, (float) y,
                                          (float) width, (float) height)
                      .reduced (5.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = startAngle + sliderPos * (endAngle - startAngle);

    juce::Path trackPath, valuePath;
    trackPath.addCentredArc (centre.x, centre.y, radius, radius, 0.0f,
                             startAngle, endAngle, true);
    valuePath.addCentredArc (centre.x, centre.y, radius, radius, 0.0f,
                             startAngle, angle, true);
    g.setColour (track.withAlpha (0.55f));
    g.strokePath (trackPath, juce::PathStrokeType (5.0f,
                                                   juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
    g.setColour (accent);
    g.strokePath (valuePath, juce::PathStrokeType (5.0f,
                                                   juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));

    auto dial = juce::Rectangle<float> (radius * 1.55f, radius * 1.55f)
                    .withCentre (centre);
    g.setColour (dialOuter);
    g.fillEllipse (dial.expanded (2.0f));
    g.setGradientFill (juce::ColourGradient (dialInner, dial.getX(), dial.getY(),
                                             dialOuter, dial.getRight(),
                                             dial.getBottom(), false));
    g.fillEllipse (dial);
    g.setColour (track);
    g.drawEllipse (dial, 2.0f);

    juce::Path pointerPath;
    const float pointerLength = radius * 0.62f;
    pointerPath.startNewSubPath (centre.x + std::sin (angle) * pointerLength * 0.25f,
                                 centre.y - std::cos (angle) * pointerLength * 0.25f);
    pointerPath.lineTo (centre.x + std::sin (angle) * pointerLength,
                        centre.y - std::cos (angle) * pointerLength);
    g.setColour (pointer);
    g.strokePath (pointerPath, juce::PathStrokeType (4.0f,
                                                     juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));
}

HBNReelMeAudioProcessorEditor::HBNReelMeAudioProcessorEditor (
    HBNReelMeAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lookAndFeel);

    presetBox.addItemList (HBNReelMeAudioProcessor::presetNames(), 1);
    presetBox.setSelectedItemIndex (processor.getCurrentProgram(),
                                     juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        if (presetBox.getSelectedItemIndex() >= 0)
            processor.setCurrentProgram (presetBox.getSelectedItemIndex());
        updateControls();
    };
    addAndMakeVisible (presetBox);

    const auto formats = HBNReelMeAudioProcessor::formatNames();
    for (int i = 0; i < 5; ++i)
    {
        formatButtons[(size_t) i].setButtonText (formats[i]);
        formatButtons[(size_t) i].onClick = [this, i]
        {
            if (auto* param = processor.apvts.getParameter ("format"))
                param->setValueNotifyingHost (param->convertTo0to1 ((float) i));
            updateControls();
        };
        addAndMakeVisible (formatButtons[(size_t) i]);
    }

    const char* transportLabels[] = { "REW", "PLAY", "STOP", "FF", "REV",
                                      "RETURN LIVE" };
    const int transportValues[] = { 2, 0, 1, 3, 4, 0 };
    for (int i = 0; i < 6; ++i)
    {
        transportButtons[(size_t) i].setButtonText (transportLabels[i]);
        transportButtons[(size_t) i].onClick = [this, i, transportValues]
        {
            if (i == 5) processor.returnLiveRequested.store (true);
            if (auto* param = processor.apvts.getParameter ("transport"))
                param->setValueNotifyingHost (
                    param->convertTo0to1 ((float) transportValues[i]));
            updateControls();
        };
        addAndMakeVisible (transportButtons[(size_t) i]);
    }

    const char* tabs[] = { "Tape", "Motion", "Pitch", "Echo", "Damage" };
    for (int i = 0; i < 5; ++i)
    {
        tabButtons[(size_t) i].setButtonText (tabs[i]);
        tabButtons[(size_t) i].onClick = [this, i] { setTab (i); };
        addAndMakeVisible (tabButtons[(size_t) i]);
    }

    setupKnob (possessionKnob, "possession", "POSSESSION");
    setupKnob (speedKnob, "speed", "SPEED");
    for (auto& knob : tabKnobs)
    {
        knob.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knob.slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        addAndMakeVisible (knob.slider);
        addAndMakeVisible (knob.name);
        addAndMakeVisible (knob.value);
    }

    auto setupHorizontal = [this] (juce::Slider& slider, juce::Label& label,
                                   const juce::String& text,
                                   const juce::String& id,
                                   std::unique_ptr<juce::AudioProcessorValueTreeState::
                                                       SliderAttachment>& attachment)
    {
        slider.setSliderStyle (juce::Slider::LinearHorizontal);
        slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 62, 22);
        label.setText (text, juce::dontSendNotification);
        label.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        label.setJustificationType (juce::Justification::centredRight);
        addAndMakeVisible (slider);
        addAndMakeVisible (label);
        attachment = std::make_unique<
            juce::AudioProcessorValueTreeState::SliderAttachment> (
            processor.apvts, id, slider);
    };
    setupHorizontal (jumpSlider, jumpLabel, "JUMP BACK", "jumpBars",
                     jumpAttachment);
    setupHorizontal (mixSlider, mixLabel, "MIX", "mix", mixAttachment);
    setupHorizontal (outputSlider, outputLabel, "OUTPUT", "output",
                     outputAttachment);

    setTab (currentTab);
    setSize (1180, 700);
    startTimerHz (30);
    updateControls();
}

HBNReelMeAudioProcessorEditor::~HBNReelMeAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

float HBNReelMeAudioProcessorEditor::possession01() const
{
    // Factor de piel: la maquina se mantiene vintage hasta ~25% de
    // Possession y termina de poseerse hacia 75%, para que el punto
    // medio no pierda contraste.
    const float raw = juce::jlimit (0.0f, 1.0f,
                                    processor.apvts
                                            .getRawParameterValue ("possession")
                                            ->load()
                                        / 100.0f);
    const float t = juce::jlimit (0.0f, 1.0f, (raw - 0.25f) / 0.50f);
    return t * t * (3.0f - 2.0f * t);
}
juce::Colour HBNReelMeAudioProcessorEditor::mixColour (
    juce::Colour vintage, juce::Colour possessed) const
{
    return vintage.interpolatedWith (possessed, possession01());
}

void HBNReelMeAudioProcessorEditor::setupKnob (Knob& knob,
                                                 const juce::String& parameterId,
                                                 const juce::String& displayName)
{
    knob.parameterId = parameterId;
    knob.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    knob.slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    knob.name.setText (displayName, juce::dontSendNotification);
    knob.name.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    knob.name.setJustificationType (juce::Justification::centred);
    knob.value.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    knob.value.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (knob.slider);
    addAndMakeVisible (knob.name);
    addAndMakeVisible (knob.value);
    knob.attachment = std::make_unique<
        juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, parameterId, knob.slider);
}

void HBNReelMeAudioProcessorEditor::setTab (int tab)
{
    currentTab = juce::jlimit (0, 4, tab);
    struct Def { const char* id; const char* name; };
    static const Def defs[5][6] = {
        { { "drive", "DRIVE" }, { "bias", "BIAS" }, { "age", "AGE" },
          { "hfLoss", "HF LOSS" }, { "azimuth", "AZIMUTH" },
          { "headBump", "HEAD BUMP" } },
        { { "wow", "WOW" }, { "flutter", "FLUTTER" }, { "wobble", "WOBBLE" },
          { "inertia", "INERTIA" }, { "motorDrift", "MOTOR DRIFT" },
          { "stereoDrift", "STEREO DRIFT" } },
        { { "pitch", "PITCH" }, { "fine", "FINE" }, { "formant", "FORMANT" },
          { "pitchMix", "PITCH MIX" }, { "dive", "DIVE" },
          { "harmony", "HARMONY" } },
        { { "echoHeads", "HEADS" }, { "echoTime", "TIME" },
          { "echoFeedback", "FEEDBACK" }, { "echoMix", "ECHO MIX" },
          { "echoDegrade", "DEGRADE" }, { "pingPong", "PING-PONG" } },
        { { "hiss", "HISS" }, { "dropouts", "DROPOUTS" },
          { "crackle", "CRACKLE" }, { "print", "PRINT" },
          { "crosstalk", "CROSSTALK" }, { "tracking", "TRACKING" } }
    };
    for (int i = 0; i < 6; ++i)
    {
        auto& knob = tabKnobs[(size_t) i];
        knob.attachment.reset();
        knob.parameterId = defs[currentTab][i].id;
        knob.name.setText (defs[currentTab][i].name, juce::dontSendNotification);
        knob.name.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        knob.name.setJustificationType (juce::Justification::centred);
        knob.value.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        knob.value.setJustificationType (juce::Justification::centred);
        knob.attachment = std::make_unique<
            juce::AudioProcessorValueTreeState::SliderAttachment> (
            processor.apvts, knob.parameterId, knob.slider);
    }
    updateControls();
}

void HBNReelMeAudioProcessorEditor::updateControls()
{
    const float p = possession01();
    lookAndFeel.possession = p;
    const auto text = mixColour (c (0xff33251a), c (0xfff3e9d2));
    const auto muted = mixColour (c (0xff77563a), c (0xffb8a88f));
    const auto buttonBg = mixColour (c (0xffd8c5a2), c (0xff160d0f));
    const auto activeBg = mixColour (c (0xffc6532c), c (0xffd91424));
    const auto activeText = c (0xfffff7e8);

    auto styleButton = [&] (juce::TextButton& button, bool active)
    {
        button.setColour (juce::TextButton::buttonColourId,
                          active ? activeBg : buttonBg);
        button.setColour (juce::TextButton::buttonOnColourId, activeBg);
        button.setColour (juce::TextButton::textColourOffId,
                          active ? activeText : text);
        button.setColour (juce::TextButton::textColourOnId, activeText);
    };

    const int format = (int) std::round (
        processor.apvts.getRawParameterValue ("format")->load());
    for (int i = 0; i < 5; ++i)
        styleButton (formatButtons[(size_t) i], i == format);
    const int transport = (int) std::round (
        processor.apvts.getRawParameterValue ("transport")->load());
    const int transportForButton[] = { 2, 0, 1, 3, 4, -1 };
    for (int i = 0; i < 6; ++i)
        styleButton (transportButtons[(size_t) i],
                     transportForButton[i] == transport);
    for (int i = 0; i < 5; ++i)
        styleButton (tabButtons[(size_t) i], i == currentTab);

    auto styleKnob = [&] (Knob& knob)
    {
        knob.name.setColour (juce::Label::textColourId, muted);
        knob.value.setColour (juce::Label::textColourId, text);
        if (auto* param = processor.apvts.getParameter (knob.parameterId))
        {
            juce::String suffix;
            if (knob.parameterId == "speed") suffix = "x";
            else if (knob.parameterId == "pitch") suffix = " st";
            else if (knob.parameterId == "fine") suffix = " ct";
            else if (knob.parameterId == "echoTime") suffix = " ms";
            else if (knob.parameterId != "harmony"
                     && knob.parameterId != "echoHeads"
                     && knob.parameterId != "pingPong")
                suffix = "%";
            knob.value.setText (param->getCurrentValueAsText() + suffix,
                                juce::dontSendNotification);
        }
    };
    styleKnob (possessionKnob);
    styleKnob (speedKnob);
    for (auto& knob : tabKnobs) styleKnob (knob);

    for (auto* label : { &jumpLabel, &mixLabel, &outputLabel })
        label->setColour (juce::Label::textColourId, muted);
    for (auto* slider : { &jumpSlider, &mixSlider, &outputSlider })
    {
        slider->setColour (juce::Slider::textBoxTextColourId, text);
        slider->setColour (juce::Slider::textBoxBackgroundColourId, buttonBg);
        slider->setColour (juce::Slider::textBoxOutlineColourId,
                           mixColour (c (0xff8a6b4a), c (0xff63343a)));
        slider->setColour (juce::Slider::thumbColourId, activeBg);
        slider->setColour (juce::Slider::trackColourId, activeBg);
        slider->setColour (juce::Slider::backgroundColourId,
                           mixColour (c (0xffb7a37f), c (0xff2b171a)));
    }
    presetBox.setColour (juce::ComboBox::backgroundColourId, buttonBg);
    presetBox.setColour (juce::ComboBox::textColourId, text);
    presetBox.setColour (juce::ComboBox::outlineColourId,
                        mixColour (c (0xff8a6b4a), c (0xff63343a)));
}

void HBNReelMeAudioProcessorEditor::timerCallback()
{
    reelAngle += processor.currentSpeedUi.load() * 0.055f;
    updateControls();
    repaint();
}

void HBNReelMeAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (28, 16);
    auto header = area.removeFromTop (58);
    presetBox.setBounds (header.removeFromRight (260).reduced (0, 10));
    area.removeFromTop (8);

    auto formats = area.removeFromTop (38);
    const int formatWidth = formats.getWidth() / 5;
    for (auto& button : formatButtons)
        button.setBounds (formats.removeFromLeft (formatWidth).reduced (3, 0));
    area.removeFromTop (10);

    auto deck = area.removeFromTop (218);
    deckWindow = deck.removeFromLeft (720);
    deck.removeFromLeft (16);
    sidePanel = deck;
    auto side = sidePanel.reduced (14, 10);
    auto possessionArea = side.removeFromLeft (side.getWidth() / 2);
    auto speedArea = side;
    auto layoutKnob = [] (Knob& knob, juce::Rectangle<int> bounds,
                          int sliderSize)
    {
        knob.name.setBounds (bounds.removeFromTop (20));
        knob.value.setBounds (bounds.removeFromBottom (22));
        knob.slider.setBounds (
            juce::Rectangle<int> (sliderSize, sliderSize)
                .withCentre (bounds.getCentre()));
    };
    layoutKnob (possessionKnob, possessionArea, 132);
    layoutKnob (speedKnob, speedArea, 112);
    area.removeFromTop (10);

    bufferArea = area.removeFromTop (56);
    auto jumpArea = bufferArea.removeFromRight (330);
    jumpLabel.setBounds (jumpArea.removeFromLeft (92));
    jumpSlider.setBounds (jumpArea.reduced (4, 12));
    area.removeFromTop (10);

    auto transport = area.removeFromTop (48);
    const int transportWidth = transport.getWidth() / 6;
    for (auto& button : transportButtons)
        button.setBounds (transport.removeFromLeft (transportWidth).reduced (3, 0));
    area.removeFromTop (10);

    auto tabs = area.removeFromTop (36);
    const int tabWidth = tabs.getWidth() / 5;
    for (auto& button : tabButtons)
        button.setBounds (tabs.removeFromLeft (tabWidth).reduced (3, 0));
    area.removeFromTop (6);

    auto knobs = area.removeFromTop (126);
    const int knobWidth = knobs.getWidth() / 6;
    for (auto& knob : tabKnobs)
        layoutKnob (knob, knobs.removeFromLeft (knobWidth).reduced (4, 0), 82);

    footerArea = area;
    auto footer = footerArea;
    auto outputArea = footer.removeFromRight (330);
    outputLabel.setBounds (outputArea.removeFromLeft (70));
    outputSlider.setBounds (outputArea.reduced (4, 5));
    auto mixArea = footer.removeFromRight (300);
    mixLabel.setBounds (mixArea.removeFromLeft (45));
    mixSlider.setBounds (mixArea.reduced (4, 5));
}

void HBNReelMeAudioProcessorEditor::paint (juce::Graphics& g)
{
    const float p = possession01();
    const float rawPossession = juce::jlimit (
        0.0f, 1.0f,
        processor.apvts.getRawParameterValue ("possession")->load() / 100.0f);
    const auto bg = mixColour (c (0xffe3d3b4), c (0xff0b0708));
    const auto bg2 = mixColour (c (0xffb7a37f), c (0xff171111));
    const auto text = mixColour (c (0xff33251a), c (0xfff3e9d2));
    const auto muted = mixColour (c (0xff77563a), c (0xffb8a88f));
    const auto accent = mixColour (c (0xffc6532c), c (0xffff2a35));
    const auto toxic = mixColour (c (0xff7a9a3d), c (0xffb9ff3c));
    const auto panel = mixColour (c (0xffefe2c8), c (0xff160d0f));
    const auto border = mixColour (c (0xff8a6b4a), c (0xff63343a));

    g.setGradientFill (juce::ColourGradient (bg, 0, 0, bg2, 0,
                                             (float) getHeight(), false));
    g.fillAll();

    // Laterales de madera que desaparecen al poseerse.
    g.setColour (c (0xff6b3f24).withAlpha (1.0f - p));
    g.fillRect (0, 0, 20, getHeight());
    g.fillRect (getWidth() - 20, 0, 20, getHeight());
    g.setColour (c (0xff8a5632).withAlpha (1.0f - p));
    g.fillRect (20, 0, 5, getHeight());
    g.fillRect (getWidth() - 25, 0, 5, getHeight());

    g.setColour (text);
    g.setFont (juce::FontOptions (34.0f, juce::Font::bold));
    g.drawText ("HBN Reel Me", 28, 14, 420, 40,
                juce::Justification::centredLeft);
    g.setColour (rawPossession > 0.55f ? toxic : muted);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText (rawPossession > 0.55f ? "POSSESSED EDITION - DO NOT REWIND"
                          : "MAGNETIC TAPE SYSTEM - MODEL 1978",
                30, 52, 460, 18, juce::Justification::centredLeft);
    g.setColour (muted);
    g.drawText ("PRESET", getWidth() - 288, 14, 260, 16,
                juce::Justification::centredRight);

    // Ventana de cinta y carretes.
    g.setColour (mixColour (c (0xff2b1d14), c (0xff090707)));
    g.fillRoundedRectangle (deckWindow.toFloat(), 16.0f);
    g.setColour (border);
    g.drawRoundedRectangle (deckWindow.toFloat(), 16.0f, 2.0f);
    g.setColour (mixColour (c (0xffd9c49c), c (0xffff2a35))
                     .withAlpha (0.75f));
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText (rawPossession > 0.55f ? "DO NOT REWIND" : "STEREO TAPE TRANSPORT",
                deckWindow.withHeight (28), juce::Justification::centred);

    auto drawReel = [&] (juce::Point<float> centre, float radius, float angle)
    {
        g.setColour (c (0xff17100b));
        g.fillEllipse (juce::Rectangle<float> (radius * 2, radius * 2)
                           .withCentre (centre));
        g.setColour (mixColour (c (0xffe8d7b8), c (0xffe7d6b5)));
        for (int i = 0; i < 6; ++i)
        {
            const float a = angle + i * juce::MathConstants<float>::pi / 3.0f;
            juce::Path spoke;
            spoke.startNewSubPath (centre);
            spoke.lineTo (centre.x + std::sin (a) * radius * 0.88f,
                          centre.y - std::cos (a) * radius * 0.88f);
            g.strokePath (spoke, juce::PathStrokeType (radius * 0.14f,
                                                       juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));
        }
        g.setColour (accent);
        g.fillEllipse (juce::Rectangle<float> (radius * 0.42f, radius * 0.42f)
                           .withCentre (centre));
        g.setColour (mixColour (c (0xff9a7b55), c (0xff7d5145)));
        g.drawEllipse (juce::Rectangle<float> (radius * 2, radius * 2)
                           .withCentre (centre), 4.0f);
    };
    const float reelY = deckWindow.getY() + 104.0f;
    drawReel ({ deckWindow.getX() + 150.0f, reelY }, 68.0f, reelAngle);
    drawReel ({ deckWindow.getRight() - 150.0f, reelY }, 68.0f,
              -reelAngle * 0.72f);
    g.setColour (mixColour (c (0xff5d3520), c (0xff3a1c12)));
    g.fillRect (deckWindow.getX() + 70, deckWindow.getBottom() - 52,
                deckWindow.getWidth() - 140, 20);
    const int format = (int) std::round (
        processor.apvts.getRawParameterValue ("format")->load());
    g.setColour (c (0xfff0dfbd));
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText (HBNReelMeAudioProcessor::formatNames()[format].toUpperCase()
                    + (rawPossession > 0.55f ? "  -  SIDE 666" : "  -  SIDE A"),
                deckWindow.withTop (deckWindow.getBottom() - 30),
                juce::Justification::centred);

    // Panel lateral.
    g.setColour (panel.withAlpha (0.72f));
    g.fillRoundedRectangle (sidePanel.toFloat(), 16.0f);
    g.setColour (border);
    g.drawRoundedRectangle (sidePanel.toFloat(), 16.0f, 1.5f);
    g.setColour (muted);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ("REALITY " + juce::String ((int) std::round ((1.0f - rawPossession) * 100))
                    + "%",
                sidePanel.withHeight (24), juce::Justification::centred);

    // Buffer de 60 segundos.
    auto buffer = bufferArea;
    g.setColour (panel.withAlpha (0.55f));
    g.fillRoundedRectangle (buffer.toFloat(), 12.0f);
    g.setColour (border);
    g.drawRoundedRectangle (buffer.toFloat(), 12.0f, 1.0f);
    auto strip = juce::Rectangle<int> (buffer.getX() + 14, buffer.getY() + 26,
                                       buffer.getWidth() - 28, 18);
    g.setColour (mixColour (c (0xff7a5638), c (0xff38201d)));
    g.fillRoundedRectangle (strip.toFloat(), 6.0f);
    const float jumpBars = processor.apvts.getRawParameterValue ("jumpBars")
                               ->load();
    const float jumpFraction = juce::jlimit (0.02f, 0.80f,
                                             jumpBars * 2.0f / 60.0f);
    auto jumpZone = strip.removeFromRight (
        (int) (strip.getWidth() * jumpFraction));
    g.setColour (accent.withAlpha (0.38f));
    g.fillRect (jumpZone);
    const float lag = processor.lagSeconds.load();
    const float playheadX = strip.getRight()
                            - juce::jlimit (0.0f, 1.0f, lag / 60.0f)
                                  * strip.getWidth();
    g.setColour (toxic);
    g.fillRect (playheadX - 2.0f, (float) strip.getY(), 4.0f,
                (float) strip.getHeight());
    g.setColour (muted);
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.drawText ("TAPE MEMORY 60s", buffer.getX() + 14, buffer.getY() + 4,
                220, 16, juce::Justification::centredLeft);
    g.setColour (text);
    g.drawText ("LIVE", jumpZone.getX(), buffer.getY() + 4,
                jumpZone.getWidth(), 16, juce::Justification::centredRight);

    // Estado inferior.
    const int transport = (int) std::round (
        processor.apvts.getRawParameterValue ("transport")->load());
    g.setColour (muted);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ("STATE " + HBNReelMeAudioProcessor::transportNames()[transport]
                    .toUpperCase()
                    + "   LAG " + juce::String (lag, 1) + "s"
                    + "   SPEED " + juce::String (processor.currentSpeedUi.load(), 2)
                    + "x   JUMPS " + juce::String (processor.jumpCount.load()),
                footerArea.withWidth (500), juce::Justification::centredLeft);
}
