#include "PluginEditor.h"
#include <BinaryData.h>
namespace palette {
const juce::Colour background { 0xff17191b }, panel { 0xff25282b }, text { 0xfff0f1f2 };
const juce::Colour muted { 0xffa8adb3 }, accent { 0xffc45566 }, safe { 0xff80c8ad };
}
ResonanzStringsEditor::ResonanzStringsEditor(ResonanzStringsProcessor& p)
    : AudioProcessorEditor(&p), processor(p), keyboard(p.keyboard, juce::MidiKeyboardComponent::horizontalKeyboard) {
    artwork = juce::ImageCache::getFromMemory(BinaryData::ResonanzStringsArtwork_png,
                                               BinaryData::ResonanzStringsArtwork_pngSize);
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
    setResizable(true, true); setResizeLimits(820, 700, 1120, 900);
    setSize(900, 760); startTimerHz(24);
}
ResonanzStringsEditor::~ResonanzStringsEditor() { stopTimer(); setLookAndFeel(nullptr); }
void ResonanzStringsEditor::paint(juce::Graphics& g) {
    g.fillAll(palette::background);

    // Main product artwork is embedded in the VST3 binary via JUCE BinaryData.
    const juce::Rectangle<int> banner(28, 18, getWidth() - 56, 292);
    g.setColour(palette::panel);
    g.fillRoundedRectangle(banner.toFloat(), 8.0f);
    if (artwork.isValid()) {
        const int sourceWidth = artwork.getWidth();
        const int sourceHeight = juce::jmin(artwork.getHeight(),
            juce::roundToInt(static_cast<float>(sourceWidth) * banner.getHeight() / banner.getWidth()));
        const int sourceY = juce::jmax(0, (artwork.getHeight() - sourceHeight) / 2);
        g.saveState();
        g.reduceClipRegion(banner);
        g.drawImage(artwork, banner.getX(), banner.getY(), banner.getWidth(), banner.getHeight(),
                    0, sourceY, sourceWidth, sourceHeight);
        g.restoreState();
    } else {
        g.setColour(palette::text);
        g.setFont(juce::FontOptions(30.0f));
        g.drawText("Resonanz Strings", banner, juce::Justification::centred);
    }

    g.setColour(palette::panel);
    g.drawHorizontalLine(392, 28.0f, static_cast<float>(getWidth() - 28));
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
    const int width = (getWidth() - 56) / 7;
    const int top = 448;
    const int knobHeight = juce::jmax(120, getHeight() - 560);
    for (std::size_t i = 0; i < knobs.size(); ++i) {
        const int x = 28 + static_cast<int>(i) * width;
        labels[i].setBounds(x, top - 22, width, 24);
        knobs[i].setBounds(x + 3, top + 8, width - 6, knobHeight);
    }
    keyboard.setBounds(28, getHeight() - 96, getWidth() - 56, 72);
    level.setBounds(30, 320, 220, 22);
    previous.setBounds(getWidth() - 420, 316, 32, 30);
    preset.setBounds(getWidth() - 384, 316, 300, 30);
    next.setBounds(getWidth() - 80, 316, 32, 30);
    showInDaw.setBounds(getWidth() - 420, 352, 372, 22);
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
