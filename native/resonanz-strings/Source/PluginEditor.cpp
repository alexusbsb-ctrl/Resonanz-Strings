#include "PluginEditor.h"
namespace palette {
const juce::Colour background { 0xff17191b }, panel { 0xff25282b }, text { 0xfff0f1f2 };
const juce::Colour muted { 0xffa8adb3 }, accent { 0xffc45566 }, safe { 0xff80c8ad };
}
ResonanzStringsEditor::ResonanzStringsEditor(ResonanzStringsProcessor& p)
    : AudioProcessorEditor(&p), processor(p), keyboard(p.keyboard, juce::MidiKeyboardComponent::horizontalKeyboard) {
    theme.setColour(juce::Slider::rotarySliderFillColourId, palette::accent);
    theme.setColour(juce::Slider::rotarySliderOutlineColourId, palette::panel);
    theme.setColour(juce::Slider::thumbColourId, palette::text);
    theme.setColour(juce::Slider::textBoxTextColourId, palette::text);
    theme.setColour(juce::Slider::textBoxBackgroundColourId, palette::background);
    theme.setColour(juce::Slider::textBoxOutlineColourId, palette::panel);
    theme.setColour(juce::Label::textColourId, palette::muted);
    setLookAndFeel(&theme);
    constexpr std::array<const char*, 7> ids { "pressure", "speed", "position", "body", "damping", "vibrato", "output" };
    constexpr std::array<const char*, 7> names { "PRESSURE", "BOW SPEED", "POSITION", "BODY", "DAMPING", "VIBRATO", "OUTPUT" };
    for (std::size_t i = 0; i < knobs.size(); ++i) {
        auto& knob = knobs[i];
        knob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        knob.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 76, 24);
        knob.setName(names[i]); knob.setTooltip(names[i]);
        knob.setNumDecimalPlacesToDisplay(i == 6 ? 1 : 2);
        if (i == 6) knob.setTextValueSuffix(" dB");
        addAndMakeVisible(knob);
        labels[i].setText(names[i], juce::dontSendNotification);
        labels[i].setJustificationType(juce::Justification::centred);
        addAndMakeVisible(labels[i]);
        attachments[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.parameters, ids[i], knob);
    }
    keyboard.setAvailableRange(48, 96); keyboard.setLowestVisibleKey(55);
    keyboard.setKeyWidth(23.0f); keyboard.setMidiChannel(1);
    // MidiKeyboardComponent nesta versão do JUCE não oferece setTooltip().
    keyboard.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId, palette::accent.withAlpha(0.65f));
    addAndMakeVisible(keyboard);
    for (int i = 0; i < p.getNumPrograms(); ++i) {
        if (i == 4) preset.addSeparator();
        preset.addItem(p.getProgramName(i), i + 1);
    }
    preset.setColour(juce::ComboBox::backgroundColourId, palette::panel);
    preset.setColour(juce::ComboBox::textColourId, palette::text);
    preset.setColour(juce::ComboBox::outlineColourId, palette::accent.withAlpha(0.5f));
    preset.setTooltip("Preset: 4 violinos + 4 cellos");
    preset.setTextWhenNothingSelected("Escolha um preset");
    preset.onChange = [this] {
        const int index = preset.getSelectedId() - 1;
        if (index >= 0 && index != processor.getCurrentProgram()) processor.setCurrentProgram(index);
    };
    addAndMakeVisible(preset);
    level.setJustificationType(juce::Justification::centredRight);
    level.setColour(juce::Label::textColourId, palette::safe); addAndMakeVisible(level);
    setResizable(true, true); setResizeLimits(700, 440, 1120, 680);
    setSize(840, 500); startTimerHz(24);
}
ResonanzStringsEditor::~ResonanzStringsEditor() { stopTimer(); setLookAndFeel(nullptr); }
void ResonanzStringsEditor::paint(juce::Graphics& g) {
    g.fillAll(palette::background);
    g.setColour(palette::accent); g.fillRect(28, 30, 3, 60);
    g.setColour(palette::text); g.setFont(juce::FontOptions(32.0f));
    g.drawText("Resonanz Strings", 44, 27, getWidth() - 72, 42, juce::Justification::centredLeft);
    g.setColour(palette::muted); g.setFont(juce::FontOptions(13.0f));
    const auto& instrument = resonanz::instruments[static_cast<std::size_t>(processor.getCurrentProgram())];
    g.drawText(juce::String(instrument.family) + "  /  " + juce::String(instrument.name), 46, 73, getWidth() - 420, 22, juce::Justification::centredLeft);
    g.setColour(palette::accent); g.setFont(juce::FontOptions(11.0f));
    g.drawText("PRESET / INSTRUMENT (8)", getWidth() - 330, 48, 298, 16, juce::Justification::centredLeft);
    g.setColour(palette::panel); g.drawHorizontalLine(118, 28.0f, static_cast<float>(getWidth() - 28));
    g.setColour(palette::muted); g.setFont(juce::FontOptions(12.0f));
    g.drawText("PLAY WITH MOUSE  /  MIDI CONTROLLER", 30, getHeight() - 132, 330, 24, juce::Justification::centredLeft);
    g.setColour(palette::safe);
    g.drawText("SAFETY  /  -1 dBFS", getWidth() - 245, getHeight() - 132, 215, 24, juce::Justification::centredRight);
}
void ResonanzStringsEditor::resized() {
    const int width = (getWidth() - 56) / 7;
    const int top = 150;
    const int height = std::max(130, getHeight() - 320);
    for (std::size_t i = 0; i < knobs.size(); ++i) {
        const int x = 28 + static_cast<int>(i) * width;
        labels[i].setBounds(x, top - 22, width, 24);
        knobs[i].setBounds(x + 3, top + 8, width - 6, height);
    }
    keyboard.setBounds(28, getHeight() - 101, getWidth() - 56, 76);
    level.setBounds(getWidth() - 230, 22, 198, 22);
    preset.setBounds(getWidth() - 330, 64, 298, 28);
}
void ResonanzStringsEditor::timerCallback() {
    const int program = processor.getCurrentProgram();
    if (program != shownProgram) {
        shownProgram = program;
        preset.setSelectedId(program + 1, juce::dontSendNotification);
        repaint();
    }
    peak = std::max(processor.outputPeak.load(std::memory_order_relaxed), peak * 0.85f);
    level.setText(peak > 0.00001f ? juce::String(juce::Decibels::gainToDecibels(peak), 1) + " dBFS" : "— dBFS", juce::dontSendNotification);
}
