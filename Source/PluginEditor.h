#pragma once
#include "PluginProcessor.h"

class ResonanzEditor : public juce::AudioProcessorEditor
{
public:
    explicit ResonanzEditor(ResonanzProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    ResonanzProcessor& proc;
    juce::MidiKeyboardComponent keyboard;
    juce::ComboBox modeBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAtt;
    juce::ToggleButton celloOct { "Cello oitava abaixo" }, clip { "Soft Clipper" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> octAtt, clipAtt;
    struct Knob { juce::Slider s; juce::Label l; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> a; };
    std::vector<std::unique_ptr<Knob>> knobs;
};
