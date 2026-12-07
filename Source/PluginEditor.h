#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "UI/PlaySurface.h"

class ResonanzLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    ResonanzLookAndFeel();

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider& slider) override;
};

class ResonanzGuitarAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                                 private juce::Timer
{
public:
    explicit ResonanzGuitarAudioProcessorEditor (ResonanzGuitarAudioProcessor&);
    ~ResonanzGuitarAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    struct KnobControl
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void initKnob (KnobControl& k, const juce::String& paramId, const juce::String& title, const juce::String& suffix = "");
    void initCombo (juce::ComboBox& box, juce::Label& label,
                    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>& att,
                    const juce::String& paramId, const juce::String& title, const juce::StringArray& items);

    ResonanzGuitarAudioProcessor& processorRef;
    ResonanzLookAndFeel lookAndFeel;
    ResonanzPlaySurface playSurface;

    // Secao 1: Physical Modeling & Tone
    KnobControl pickPosKnob, pickupPosKnob, brightnessKnob, dampingKnob, sustainKnob;
    KnobControl stiffnessKnob, palmMuteKnob, driveKnob, toneKnob;

    // Secao 2: Strumming & Arpeggio
    juce::ComboBox playModeBox, strumDirBox, arpPatternBox, arpRateBox;
    juce::Label playModeLabel, strumDirLabel, arpPatternLabel, arpRateLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> playModeAtt, strumDirAtt, arpPatternAtt, arpRateAtt;

    KnobControl strumSpeedKnob, strumHumanizeKnob, arpOctavesKnob, arpGateKnob;

    // Secao 3: Output & Safety Limiter
    KnobControl outputGainKnob, limiterCeilingKnob;
    juce::ComboBox limiterModeBox;
    juce::Label limiterModeLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> limiterModeAtt;

    // Telemetria em tempo real do SafetyOutputStage
    float smoothedPeak = 0.0f;
    float smoothedGrDb = 0.0f;
    uint64_t sanitizedCount = 0;
    int activeVoices = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ResonanzGuitarAudioProcessorEditor)
};
