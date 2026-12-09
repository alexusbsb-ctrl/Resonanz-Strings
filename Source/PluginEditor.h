#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
class ResonanzEditor final : public juce::AudioProcessorEditor {
public:
    explicit ResonanzEditor(juce::AudioProcessor&);
    ~ResonanzEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    juce::LookAndFeel_V4 theme;
    juce::GenericAudioProcessorEditor controls;
};
