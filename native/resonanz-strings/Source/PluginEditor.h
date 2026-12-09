#pragma once
#include "PluginProcessor.h"

class ResonanzStringsEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit ResonanzStringsEditor(ResonanzStringsProcessor&);
    ~ResonanzStringsEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    ResonanzStringsProcessor& processor;
    juce::LookAndFeel_V4 theme;
    juce::ImageComponent artworkView;
    juce::Label presetLabel;
    juce::MidiKeyboardComponent keyboard;
    std::array<juce::Slider, 7> knobs;
    std::array<juce::Label, 7> labels;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 7> attachments;
    juce::ComboBox preset;
    juce::TextButton previous { "<" }, next { ">" }, showInDaw { "MOSTRAR PRESETS NA DAW" };
    void step(int delta);
    juce::Label level;
    int shownProgram = -1;
    float peak = 0.0f;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ResonanzStringsEditor)
};
