#include "PluginEditor.h"
#include <BinaryData.h>
namespace palette {
const juce::Colour background { 0xff17191b }, panel { 0xff25282b }, text { 0xfff0f1f2 };
const juce::Colour muted { 0xffa8adb3 }, accent { 0xffc45566 }, safe { 0xff80c8ad };
}
ResonanzStringsEditor::ResonanzStringsEditor(ResonanzStringsProcessor& p)
    : AudioProcessorEditor(&p), processor(p), keyboard(p.keyboard, juce::MidiKeyboardComponent::horizontalKeyboard) {
    // Render the embedded artwork as a real JUCE child component. This avoids
    // relying on a custom paint path and keeps the complete 16:9 artwork visible.
    const auto artwork = juce::ImageCache::getFromMemory(BinaryData::ResonanzStringsArtwork_png,
                                                          BinaryData::ResonanzStringsArtwork_pngSize);
    artworkView.setImage(artwork);
    artworkView.setImagePlacement(juce::RectanglePlacement::centred
                                  | juce::RectanglePlacement::onlyReduceInSize);
    artworkView.setColour(juce::ImageComponent::backgroundColourId, palette::background);
    addAndMakeVisible(artworkView);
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
    preset.setJustificationType(juce::Justification::centredLeft);
    preset.setSelectedId(p.getCurrentProgram() + 1, juce::dontSendNotification);
    presetLabel.setText("INSTRUMENTO / PRESET", juce::dontSendNotification);
    presetLabel.setJustificationType(juce::Justification::centredLeft);
    presetLabel.setColour(juce::Label::textColourId, palette::muted);
    presetLabel.setFont(juce::FontOptions(12.0f).withStyle("Bold"));
    addAndMakeVisible(presetLabel);
    preset.onChange = [this] {
        const int index = preset.getSelectedId() - 1;
        if (index >= 0 && index != processor.getCurrentProgram()) processor.setCurrentProgram(index);
    };
    addAndMakeVisible(preset);
    for (auto* b : { &previous, &next, &showInDaw }) {
        b->setColour(juce::TextButton::buttonColourId, palette::panel);
        b->setColour(juce::TextButton::textColourOffId, palette::text);
        addAndMakeVisible(*b);
    }
    previous.setTooltip("Preset anterior"); next.setTooltip("Proximo preset");
    previous.onClick = [this] { step(-1); }; next.onClick = [this] { step(1); };
    showInDaw.setTooltip("Instala os 8 presets no navegador de presets da DAW (Documentos/VST3 Presets)");
    showInDaw.onClick = [this] {
        juce::File folder;
        const int count = processor.exportDawPresets(folder);
        juce::AlertWindow::showMessageBoxAsync(count > 0 ? juce::MessageBoxIconType::InfoIcon : juce::MessageBoxIconType::WarningIcon,
            "Presets na DAW", count > 0 ? juce::String(count) + " presets instalados em:\n" + folder.getFullPathName()
                + "\n\nAbra o navegador de presets da DAW (ou reabra o plugin) para ve-los."
                : "Nao foi possivel gravar em:\n" + folder.getFullPathName());
        if (count > 0) folder.revealToUser();
    };
    level.setJustificationType(juce::Justification::centredRight);
    level.setColour(juce::Label::textColourId, palette::safe); addAndMakeVisible(level);
    setResizable(true, true); setResizeLimits(820, 820, 1200, 1100);
    setSize(1000, 900); startTimerHz(24);
}
ResonanzStringsEditor::~ResonanzStringsEditor() { stopTimer(); setLookAndFeel(nullptr); }
void ResonanzStringsEditor::paint(juce::Graphics& g) {
    g.fillAll(palette::background);
    g.setColour(palette::panel);
    g.drawHorizontalLine(482, 28.0f, static_cast<float>(getWidth() - 28));
    g.setColour(palette::muted);
    g.setFont(juce::FontOptions(12.0f));
    const auto& instrument = resonanz::instruments[static_cast<std::size_t>(processor.getCurrentProgram())];
    g.drawText(juce::String(instrument.family) + "  /  " + juce::String(instrument.name),
               30, getHeight() - 126, 300, 20, juce::Justification::centredLeft);
    g.setColour(palette::safe);
    g.drawText("OUTPUT SAFETY  /  -1 dBFS", getWidth() - 260, getHeight() - 126,
               230, 20, juce::Justification::centredRight);
}
void ResonanzStringsEditor::resized() {
    const int imageY = 18;
    const int imageHeight = 380;
    artworkView.setBounds(28, imageY, getWidth() - 56, imageHeight);

    const int rowY = imageY + imageHeight + 12;
    presetLabel.setBounds(28, rowY, 190, 30);
    previous.setBounds(getWidth() - 420, rowY, 32, 30);
    preset.setBounds(getWidth() - 384, rowY, 300, 30);
    next.setBounds(getWidth() - 80, rowY, 32, 30);
    showInDaw.setBounds(getWidth() - 420, rowY + 36, 372, 22);

    const int top = rowY + 92;
    const int keyboardY = getHeight() - 96;
    const int width = (getWidth() - 56) / 7;
    const int knobHeight = juce::jmax(90, keyboardY - top - 38);
    for (std::size_t i = 0; i < knobs.size(); ++i) {
        const int x = 28 + static_cast<int>(i) * width;
        labels[i].setBounds(x, top - 22, width, 24);
        knobs[i].setBounds(x + 3, top + 4, width - 6, knobHeight);
    }
    keyboard.setBounds(28, keyboardY, getWidth() - 56, 72);
    level.setBounds(30, getHeight() - 126, 220, 22);
}
void ResonanzStringsEditor::step(int delta) {
    const int count = processor.getNumPrograms();
    processor.setCurrentProgram((processor.getCurrentProgram() + delta + count) % count);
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
