#include "PluginEditor.h"

namespace
{
const juce::Colour kBgColor       { 0xff111317 };
const juce::Colour kPanelColor    { 0xff191d24 };
const juce::Colour kBorderColor   { 0xff2a303c };
const juce::Colour kAccentColor   { 0xffe08a2e }; // Cobre / ambar de cordas de guitarra
const juce::Colour kSafeGreen     { 0xff34c77b };
const juce::Colour kTextPrimary   { 0xfff1f3f7 };
const juce::Colour kTextSecondary { 0xff949eae };
}

ResonanzLookAndFeel::ResonanzLookAndFeel()
{
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff202630));
    setColour (juce::ComboBox::outlineColourId, kBorderColor);
    setColour (juce::ComboBox::textColourId, kTextPrimary);
    setColour (juce::ComboBox::arrowColourId, kAccentColor);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1c212a));
    setColour (juce::PopupMenu::textColourId, kTextPrimary);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, kAccentColor.withAlpha (0.28f));
    setColour (juce::Slider::textBoxTextColourId, kTextPrimary);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff14181f));
    setColour (juce::Slider::textBoxOutlineColourId, kBorderColor);
}

void ResonanzLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPosProportional, float rotaryStartAngle,
                                            float rotaryEndAngle, juce::Slider&)
{
    const auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                                static_cast<float> (width), static_cast<float> (height)).reduced (6.0f);
    const float radius = std::min (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    // Arco de fundo
    juce::Path bgArc;
    bgArc.addCentredArc (cx, cy, radius - 2.0f, radius - 2.0f, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (kBorderColor);
    g.strokePath (bgArc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Arco de valor ativo
    juce::Path valArc;
    valArc.addCentredArc (cx, cy, radius - 2.0f, radius - 2.0f, 0.0f, rotaryStartAngle, angle, true);
    g.setColour (kAccentColor);
    g.strokePath (valArc, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Corpo do knob
    const float knobR = radius * 0.72f;
    g.setColour (juce::Colour (0xff232833));
    g.fillEllipse (cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f);
    g.setColour (juce::Colour (0xff373f4f));
    g.drawEllipse (cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f, 1.0f);

    // Ponteiro
    juce::Path pointer;
    const float pLen = knobR * 0.65f;
    pointer.addRoundedRectangle (-1.4f, -knobR + 3.0f, 2.8f, pLen, 1.2f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (cx, cy));
    g.setColour (kTextPrimary);
    g.fillPath (pointer);
}

ResonanzGuitarAudioProcessorEditor::ResonanzGuitarAudioProcessorEditor (ResonanzGuitarAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setLookAndFeel (&lookAndFeel);
    addAndMakeVisible (playSurface);
    playSurface.onPluck = [this] (int stringIndex, int midiNote, float velocity)
    {
        processorRef.queueUiNote (stringIndex, midiNote, velocity);
    };

    // Secao 1: Physical Modeling & Amp
    initKnob (pickPosKnob,    "pickPos",    "Pick Pos");
    initKnob (pickupPosKnob,  "pickupPos",  "Pickup");
    initKnob (brightnessKnob, "brightness", "Bright");
    initKnob (sustainKnob,    "sustain",    "Sustain");
    initKnob (dampingKnob,    "damping",    "Damping");
    initKnob (stiffnessKnob,  "stiffness",  "Stiff");
    initKnob (palmMuteKnob,   "palmMute",   "Palm Mute");
    initKnob (driveKnob,      "drive",      "Drive");
    initKnob (toneKnob,       "tone",       "Tone");

    // Secao 2: Strumming & Arpeggio
    initCombo (playModeBox, playModeLabel, playModeAtt, "playMode", "Play Mode", { "Poly", "Strum", "Arpeggio" });
    initCombo (strumDirBox, strumDirLabel, strumDirAtt, "strumDir", "Strum Dir", { "Down", "Up", "Alternate" });
    initKnob  (strumSpeedKnob,    "strumSpeed",    "Strum ms", " ms");
    initKnob  (strumHumanizeKnob, "strumHumanize", "Humanize");

    initCombo (arpPatternBox, arpPatternLabel, arpPatternAtt, "arpPattern", "Arp Pattern", { "Up", "Down", "Up-Down", "Random" });
    initCombo (arpRateBox, arpRateLabel, arpRateAtt, "arpRate", "Arp Sync", { "1/4", "1/8", "1/8T", "1/16", "1/32" });
    initKnob  (arpOctavesKnob, "arpOctaves", "Octaves");
    initKnob  (arpGateKnob,    "arpGate",    "Arp Gate");

    // Secao 3: Safety Output Stage
    initKnob  (outputGainKnob,     "outputGain",     "Output", " dB");
    initKnob  (limiterCeilingKnob, "limiterCeiling", "Ceiling", " dB");
    initCombo (limiterModeBox, limiterModeLabel, limiterModeAtt, "limiterMode", "Safety Mode",
               { "Limiter + Soft Clip", "Soft Clip Only", "Brickwall Limiter" });

    setSize (880, 936);
    startTimerHz (30);
}

ResonanzGuitarAudioProcessorEditor::~ResonanzGuitarAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void ResonanzGuitarAudioProcessorEditor::initKnob (KnobControl& k, const juce::String& paramId, const juce::String& title, const juce::String& suffix)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 18);
    if (suffix.isNotEmpty())
        k.slider.setTextValueSuffix (suffix);
    addAndMakeVisible (k.slider);

    k.label.setText (title, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setColour (juce::Label::textColourId, kTextSecondary);
    k.label.setFont (juce::Font (juce::FontOptions (12.0f)));
    addAndMakeVisible (k.label);

    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processorRef.getAPVTS(), paramId, k.slider);
}

void ResonanzGuitarAudioProcessorEditor::initCombo (juce::ComboBox& box, juce::Label& label,
                                                    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>& att,
                                                    const juce::String& paramId, const juce::String& title,
                                                    const juce::StringArray& items)
{
    box.addItemList (items, 1);
    addAndMakeVisible (box);

    label.setText (title, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centredLeft);
    label.setColour (juce::Label::textColourId, kTextSecondary);
    label.setFont (juce::Font (juce::FontOptions (12.0f)));
    addAndMakeVisible (label);

    att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        processorRef.getAPVTS(), paramId, box);
}

void ResonanzGuitarAudioProcessorEditor::timerCallback()
{
    const float peak = processorRef.getOutputPeakLinear();
    const float grDb = processorRef.getLimiterGainReductionDb();
    smoothedPeak = (peak > smoothedPeak) ? peak : smoothedPeak * 0.86f;
    smoothedGrDb = (grDb > smoothedGrDb) ? grDb : smoothedGrDb * 0.85f;
    sanitizedCount = processorRef.getSanitizedFaultCount();
    activeVoices = processorRef.getActiveVoiceCount();
    repaint();
}

void ResonanzGuitarAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (kBgColor);

    // Cabecalho
    auto header = getLocalBounds().removeFromTop (58);
    g.setColour (juce::Colour (0xff151921));
    g.fillRect (header);
    g.setColour (kBorderColor);
    g.drawHorizontalLine (header.getBottom() - 1, 0.0f, static_cast<float> (getWidth()));

    g.setColour (kTextPrimary);
    g.setFont (juce::Font (juce::FontOptions{}.withHeight (22.0f).withStyle ("Bold")));
    g.drawText ("RESONANZ GUITAR", 20, 10, 260, 24, juce::Justification::centredLeft);

    g.setColour (kAccentColor);
    g.setFont (juce::Font (juce::FontOptions (12.0f)));
    g.drawText ("PHYSICAL MODELING ELECTRIC GUITAR  |  VST3", 20, 34, 340, 16, juce::Justification::centredLeft);

    // Badge de seguranca NaN / Denormal no cabecalho
    const auto badgeRect = juce::Rectangle<int> (getWidth() - 330, 15, 310, 28);
    g.setColour (juce::Colour (0xff192622));
    g.fillRoundedRectangle (badgeRect.toFloat(), 6.0f);
    g.setColour (kSafeGreen.withAlpha (0.55f));
    g.drawRoundedRectangle (badgeRect.toFloat(), 6.0f, 1.0f);

    g.setColour (kSafeGreen);
    g.fillEllipse (static_cast<float> (badgeRect.getX() + 10), static_cast<float> (badgeRect.getCentreY() - 4), 8.0f, 8.0f);
    g.setFont (juce::Font (juce::FontOptions (11.5f)));
    g.drawText ("NaN/DENORMAL GUARD ON  |  VOICES: " + juce::String (activeVoices)
                + "  |  FAULTS: " + juce::String (static_cast<juce::int64> (sanitizedCount)),
                badgeRect.withTrimmedLeft (24), juce::Justification::centredLeft);

    // Os controles originais ficam abaixo da nova area de cordas e teclado.
    g.saveState();
    g.addTransform (juce::AffineTransform::translation (0.0f, 396.0f));

    // Paineis de secoes
    auto drawPanel = [&g] (juce::Rectangle<int> area, const juce::String& heading)
    {
        g.setColour (kPanelColor);
        g.fillRoundedRectangle (area.toFloat(), 8.0f);
        g.setColour (kBorderColor);
        g.drawRoundedRectangle (area.toFloat(), 8.0f, 1.0f);

        g.setColour (kAccentColor);
        g.setFont (juce::Font (juce::FontOptions{}.withHeight (12.5f).withStyle ("Bold")));
        g.drawText (heading, area.getX() + 14, area.getY() + 10, area.getWidth() - 28, 18, juce::Justification::centredLeft);
    };

    drawPanel ({ 16, 72, 848, 178 }, "PHYSICAL MODELING & ELECTRIC TONE");
    drawPanel ({ 16, 264, 540, 260 }, "STRUMMING & ARPEGGIO ENGINE");
    drawPanel ({ 570, 264, 294, 260 }, "SAFETY LIMITER / CLIPPER");

    // Medidores de Output Peak e Limiter Gain Reduction no painel 3
    const int meterX = 588;
    const int meterW = 258;

    // Output Peak bar
    g.setColour (kTextSecondary);
    g.setFont (juce::Font (juce::FontOptions (11.5f)));
    g.drawText ("OUTPUT PEAK", meterX, 450, 120, 14, juce::Justification::centredLeft);
    const auto peakBar = juce::Rectangle<float> (static_cast<float> (meterX), 466.0f, static_cast<float> (meterW), 10.0f);
    g.setColour (juce::Colour (0xff0e1116));
    g.fillRoundedRectangle (peakBar, 4.0f);
    const float peakNorm = std::clamp (smoothedPeak, 0.0f, 1.0f);
    g.setColour (peakNorm > 0.90f ? kAccentColor : kSafeGreen);
    g.fillRoundedRectangle (peakBar.withWidth (peakBar.getWidth() * peakNorm), 4.0f);

    // Gain Reduction bar
    g.setColour (kTextSecondary);
    g.drawText ("LIMITER GR: -" + juce::String (smoothedGrDb, 1) + " dB", meterX, 484, 180, 14, juce::Justification::centredLeft);
    const auto grBar = juce::Rectangle<float> (static_cast<float> (meterX), 500.0f, static_cast<float> (meterW), 10.0f);
    g.setColour (juce::Colour (0xff0e1116));
    g.fillRoundedRectangle (grBar, 4.0f);
    const float grNorm = std::clamp (smoothedGrDb / 12.0f, 0.0f, 1.0f);
    g.setColour (juce::Colour (0xffe05d3a));
    g.fillRoundedRectangle (grBar.withWidth (grBar.getWidth() * grNorm), 4.0f);
    g.restoreState();
}

void ResonanzGuitarAudioProcessorEditor::resized()
{
    constexpr int controlsOffset = 396;
    playSurface.setBounds (16, 72, 848, 382);

    auto placeKnob = [controlsOffset] (KnobControl& k, int x, int y, int w, int h)
    {
        k.label.setBounds (x, y + controlsOffset, w, 16);
        k.slider.setBounds (x, y + controlsOffset + 18, w, h - 18);
    };

    // Linha superior: 9 knobs do Physical Model & Tone
    KnobControl* topKnobs[9] = {
        &pickPosKnob, &pickupPosKnob, &brightnessKnob, &sustainKnob, &dampingKnob,
        &stiffnessKnob, &palmMuteKnob, &driveKnob, &toneKnob
    };

    const int topStartX = 28;
    const int knobW = 88;
    const int knobH = 112;
    const int gapX = 4;
    for (int i = 0; i < 9; ++i)
        placeKnob (*topKnobs[i], topStartX + i * (knobW + gapX), 110, knobW, knobH);

    // Painel 2: Strumming & Arpeggio
    playModeLabel.setBounds (32, 298 + controlsOffset, 120, 16);
    playModeBox.setBounds (32, 316 + controlsOffset, 152, 26);

    strumDirLabel.setBounds (200, 298 + controlsOffset, 120, 16);
    strumDirBox.setBounds (200, 316 + controlsOffset, 152, 26);

    arpPatternLabel.setBounds (32, 356 + controlsOffset, 120, 16);
    arpPatternBox.setBounds (32, 374 + controlsOffset, 152, 26);

    arpRateLabel.setBounds (200, 356 + controlsOffset, 120, 16);
    arpRateBox.setBounds (200, 374 + controlsOffset, 152, 26);

    placeKnob (strumSpeedKnob,    370, 296, 84, 102);
    placeKnob (strumHumanizeKnob, 460, 296, 84, 102);
    placeKnob (arpOctavesKnob,    370, 408, 84, 102);
    placeKnob (arpGateKnob,       460, 408, 84, 102);

    // Painel 3: Output & Safety Limiter
    limiterModeLabel.setBounds (588, 298 + controlsOffset, 200, 16);
    limiterModeBox.setBounds (588, 316 + controlsOffset, 258, 26);

    placeKnob (outputGainKnob,     598, 348, 110, 96);
    placeKnob (limiterCeilingKnob, 726, 348, 110, 96);
}
