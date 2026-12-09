#include "PluginEditor.h"
namespace {
const auto background=juce::Colour::fromRGB(22,25,25);
const auto surface=juce::Colour::fromRGB(36,41,40);
const auto text=juce::Colour::fromRGB(234,239,233);
const auto accent=juce::Colour::fromRGB(173,203,113);
}
ResonanzEditor::ResonanzEditor(juce::AudioProcessor& processor)
    : AudioProcessorEditor(processor),controls(processor) {
    theme.setColour(juce::ResizableWindow::backgroundColourId,background);
    theme.setColour(juce::Slider::thumbColourId,accent);
    theme.setColour(juce::Slider::trackColourId,accent);
    theme.setColour(juce::Slider::backgroundColourId,surface);
    theme.setColour(juce::Label::textColourId,text);
    theme.setColour(juce::ComboBox::backgroundColourId,surface);
    theme.setColour(juce::ComboBox::textColourId,text);
    setLookAndFeel(&theme); addAndMakeVisible(controls);
    setSize(620,480);
}
ResonanzEditor::~ResonanzEditor() { setLookAndFeel(nullptr); }
void ResonanzEditor::paint(juce::Graphics& g) {
    g.fillAll(background); g.setColour(text);
    g.setFont(juce::FontOptions(29.0f));
    g.drawText("Resonanz Strings",24,16,getWidth()-48,40,juce::Justification::centredLeft);
    g.setColour(accent); g.setFont(juce::FontOptions(13.0f));
    g.drawText("VIOLINO / CELLO",24,58,getWidth()-48,24,juce::Justification::centredLeft);
    g.drawText("SAÍDA PROTEGIDA   ·   -1 dBFS",24,getHeight()-36,getWidth()-48,24,juce::Justification::centredLeft);
}
void ResonanzEditor::resized() { controls.setBounds(16,96,getWidth()-32,getHeight()-144); }
