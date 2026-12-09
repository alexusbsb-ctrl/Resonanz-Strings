#include "PluginEditor.h"
#include "KeyboardMapping.h"
namespace {
const auto background=juce::Colour::fromRGB(22,25,25);
const auto surface=juce::Colour::fromRGB(36,41,40);
const auto text=juce::Colour::fromRGB(234,239,233);
const auto accent=juce::Colour::fromRGB(173,203,113);
}
ResonanzEditor::ResonanzEditor(ResonanzProcessor& processor)
    : AudioProcessorEditor(processor),controls(processor),
      keyboard(processor.keyboardState,juce::MidiKeyboardComponent::horizontalKeyboard) {
    theme.setColour(juce::ResizableWindow::backgroundColourId,background);
    theme.setColour(juce::Slider::thumbColourId,accent);
    theme.setColour(juce::Slider::trackColourId,accent);
    theme.setColour(juce::Slider::backgroundColourId,surface);
    theme.setColour(juce::Label::textColourId,text);
    theme.setColour(juce::ComboBox::backgroundColourId,surface);
    theme.setColour(juce::ComboBox::textColourId,text);
    theme.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId,accent.withAlpha(0.65f));
    theme.setColour(juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId,accent.withAlpha(0.3f));
    setLookAndFeel(&theme);
    addAndMakeVisible(controls);
    addAndMakeVisible(keyboard);
    setWantsKeyboardFocus(true);
    keyboard.setWantsKeyboardFocus(true);
    keyboard.setMouseClickGrabsKeyboardFocus(true);
    keyboard.setMidiChannel(resonanz::keyboardMidiChannel);
    keyboard.setMidiChannelsToDisplay(0xffff);
    keyboard.setAvailableRange(resonanz::keyboardLowestNote,resonanz::keyboardHighestNote);
    keyboard.setLowestVisibleKey(resonanz::keyboardInitialNote);
    keyboard.setKeyWidth(22.0f);
    keyboard.setOctaveForMiddleC(4);
    keyboard.setVelocity(resonanz::keyboardVelocity,true);
    keyboard.clearKeyMappings();
    keyboard.setKeyPressBaseOctave(resonanz::keyboardBaseOctave);
    for(std::size_t i=0;i<resonanz::keyboardKeys.size();++i)
        keyboard.setKeyPressForNote(juce::KeyPress(static_cast<int>(resonanz::keyboardKeys[i]),juce::ModifierKeys{},0),static_cast<int>(i));
    setSize(620,600);
}
ResonanzEditor::~ResonanzEditor() {
    // Release only keys held by this editor, without stopping the external controller.
    keyboard.focusLost(juce::Component::focusChangedDirectly);
    setLookAndFeel(nullptr);
}
void ResonanzEditor::paint(juce::Graphics& g) {
    g.fillAll(background); g.setColour(text);
    g.setFont(juce::FontOptions(29.0f));
    g.drawText("Resonanz Strings",24,16,getWidth()-48,40,juce::Justification::centredLeft);
    g.setColour(accent); g.setFont(juce::FontOptions(13.0f));
    g.drawText("VIOLINO / CELLO",24,58,getWidth()-48,24,juce::Justification::centredLeft);
    g.drawText("SAÍDA PROTEGIDA   ·   -1 dBFS",24,getHeight()-36,getWidth()-48,24,juce::Justification::centredLeft);
}
void ResonanzEditor::resized() {
    controls.setBounds(16,96,getWidth()-32,getHeight()-264);
    keyboard.setBounds(16,getHeight()-148,getWidth()-32,100);
}
