#include "PluginEditor.h"

ResonanzEditor::ResonanzEditor(ResonanzProcessor& p)
    : AudioProcessorEditor(p), proc(p), keyboard(p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    modeBox.addItemList({"1 Violino","1 Cello","1 Violino + 1 Cello","Varios Violinos"}, 1);
    addAndMakeVisible(modeBox);
    modeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.apvts, "mode", modeBox);
    addAndMakeVisible(celloOct); addAndMakeVisible(clip);
    octAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.apvts, "celloOct", celloOct);
    clipAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.apvts, "clip", clip);

    const char* ids[] = {"ensCount","ensDelay","ensDetune","spread","pressure","position","bright",
                         "vibRate","vibDepth","attack","release","gain","ceiling","reverbMix","reverbRoom"};
    for (auto* id : ids)
    {
        auto k = std::make_unique<Knob>();
        k->s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        k->s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 16);
        k->s.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffd4a24c));
        k->l.setText(p.apvts.getParameter(id)->getName(32), juce::dontSendNotification);
        k->l.setJustificationType(juce::Justification::centred);
        k->l.setFont(juce::FontOptions(12.f));
        addAndMakeVisible(k->s); addAndMakeVisible(k->l);
        k->a = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.apvts, id, k->s);
        knobs.push_back(std::move(k));
    }
    keyboard.setAvailableRange(28, 100);
    keyboard.setLowestVisibleKey(36);
    addAndMakeVisible(keyboard);
    setSize(1080, 500);
}

void ResonanzEditor::paint(juce::Graphics& g)
{
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff2b1a10), 0, 0, juce::Colour(0xff120a06), 0, (float) getHeight(), false));
    g.fillAll();
    g.setColour(juce::Colour(0xffd4a24c));
    g.setFont(juce::FontOptions(26.f, juce::Font::bold));
    g.drawText("Resonanz Violin", 20, 10, 400, 34, juce::Justification::centredLeft);
    g.setColour(juce::Colours::white.withAlpha(0.5f));
    g.setFont(juce::FontOptions(12.f));
    g.drawText("Physical Modeling Strings", 22, 40, 400, 16, juce::Justification::centredLeft);
}

void ResonanzEditor::resized()
{
    modeBox.setBounds(460, 18, 220, 26);
    celloOct.setBounds(690, 12, 190, 20);
    clip.setBounds(690, 34, 190, 20);
    const int cols = 8, w = 130, h = 105;
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        int c = (int) i % cols, r = (int) i / cols;
        int x = 20 + c * w + (r == 1 ? w / 2 : 0), y = 70 + r * h;
        knobs[i]->l.setBounds(x, y, w, 16);
        knobs[i]->s.setBounds(x + 10, y + 16, w - 20, h - 20);
    }
    keyboard.setBounds(10, getHeight() - 110, getWidth() - 20, 100);
}
