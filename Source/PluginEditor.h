#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
class ResonanzEditor final : public juce::AudioProcessorEditor {
public:
    explicit ResonanzEditor(ResonanzProcessor&);
    ~ResonanzEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    juce::LookAndFeel_V4 theme;
    juce::GenericAudioProcessorEditor controls;
    juce::MidiKeyboardComponent keyboard;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ResonanzEditor)
};
