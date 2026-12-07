#include "PlaySurface.h"
#include "../ChordParser.h"

namespace
{
constexpr std::array<int, 6> kOpenNotes { 64, 59, 55, 50, 45, 40 };
constexpr std::array<const char*, 6> kStringNames { "E", "B", "G", "D", "A", "E" };
const juce::Colour kPanel { 0xff191d24 };
const juce::Colour kBorder { 0xff2a303c };
const juce::Colour kAccent { 0xffe08a2e };
const juce::Colour kText { 0xfff1f3f7 };
const juce::Colour kMutedText { 0xff949eae };
struct PresetChord { const char* name; std::array<int, 6> frets; };
constexpr std::array<PresetChord, 8> kPresets {{
    { "Solta", { 0, 0, 0, 0, 0, 0 } }, { "Em", { 0, 0, 0, 2, 2, 0 } },
    { "G", { 3, 0, 0, 0, 2, 3 } }, { "C", { 0, 1, 0, 2, 3, -1 } },
    { "D", { 2, 3, 2, 0, -1, -1 } }, { "Am", { 0, 1, 2, 2, 0, -1 } },
    { "E", { 0, 0, 1, 2, 2, 0 } }, { "A", { 0, 2, 2, 2, 0, -1 } }
}};
}

class ResonanzPlaySurface::Fretboard final : public juce::Component
{
public:
    Fretboard()
    {
        setWantsKeyboardFocus (true);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    std::function<void (int, int, float)> onPluck;
    std::function<void (const std::array<int, 6>&)> onFretsChanged;
    std::array<int, 6> frets { 0, 0, 0, 0, 0, 0 };

    void paint (juce::Graphics& g) override
    {
        g.fillAll (kPanel);
        g.setColour (kAccent);
        g.setFont (juce::Font (juce::FontOptions{}.withHeight (12.0f).withStyle ("Bold")));
        g.drawText ("CORDAS TOCÁVEIS  •  ARRASTE PARA PALHETAR  •  CLIQUE NAS CASAS  •  TECLAS 1–6 / ESPAÇO",
                    12, 2, getWidth() - 24, 18, juce::Justification::centredLeft);

        const auto neck = getNeckBounds().toFloat();
        juce::ColourGradient wood (juce::Colour (0xff3a2316), neck.getX(), neck.getY(),
                                   juce::Colour (0xff26160d), neck.getX(), neck.getBottom(), false);
        wood.addColour (0.5, juce::Colour (0xff3a2316));
        g.setGradientFill (wood);
        g.fillRoundedRectangle (neck, 6.0f);
        g.setColour (juce::Colour (0xff0b0806));
        g.drawRoundedRectangle (neck, 6.0f, 1.0f);

        const float nutWidth = getNutWidth();
        const float fretWidth = (neck.getWidth() - nutWidth) / 12.0f;
        g.setColour (juce::Colour (0xffe9dfc6));
        g.fillRect (neck.getX() + nutWidth - 3.0f, neck.getY(), 5.0f, neck.getHeight());
        g.setColour (juce::Colour (0x99b9a98a));
        for (int fret = 1; fret <= 12; ++fret)
            g.fillRect (neck.getX() + nutWidth + fretWidth * static_cast<float> (fret) - 1.0f,
                        neck.getY(), 2.0f, neck.getHeight());

        g.setColour (juce::Colour (0xcce9dfc6));
        for (const int fret : { 3, 5, 7, 9 })
        {
            const float x = neck.getX() + nutWidth + (static_cast<float> (fret) - 0.5f) * fretWidth;
            g.fillEllipse (x - 5.0f, neck.getCentreY() - 5.0f, 10.0f, 10.0f);
        }
        const float x12 = neck.getX() + nutWidth + 11.5f * fretWidth;
        g.fillEllipse (x12 - 5.0f, neck.getY() + neck.getHeight() * 0.30f - 5.0f, 10.0f, 10.0f);
        g.fillEllipse (x12 - 5.0f, neck.getY() + neck.getHeight() * 0.70f - 5.0f, 10.0f, 10.0f);

        for (int string = 0; string < 6; ++string)
        {
            const float y = stringY (string);
            const float thickness = 1.0f + static_cast<float> (string) * 0.55f;
            g.setColour (string < 2 ? juce::Colour (0xffd7d4cf) : juce::Colour (0xffd6aa53));
            g.fillRect (neck.getX() + 28.0f, y - thickness * 0.5f, neck.getWidth() - 32.0f, thickness);
            g.setColour (kText);
            g.setFont (juce::Font (juce::FontOptions (11.0f)));
            const juce::String label = frets[static_cast<std::size_t> (string)] < 0 ? "×"
                : juce::String (kStringNames[static_cast<std::size_t> (string)]) + " " + juce::String (string + 1);
            g.drawText (label, static_cast<int> (neck.getX() + 3.0f), static_cast<int> (y - 8.0f), 24, 16, juce::Justification::centred);

            const int selectedFret = frets[static_cast<std::size_t> (string)];
            if (selectedFret > 0)
            {
                const float x = neck.getX() + nutWidth + (static_cast<float> (selectedFret) - 0.5f) * fretWidth;
                g.setColour (kAccent.withAlpha (0.25f));
                g.fillEllipse (x - 13.0f, y - 13.0f, 26.0f, 26.0f);
                g.setColour (kAccent);
                g.fillEllipse (x - 9.0f, y - 9.0f, 18.0f, 18.0f);
            }
        }
    }

    void mouseDown (const juce::MouseEvent& event) override
    {
        grabKeyboardFocus();
        dragging = false;
        lastStringPosition = stringPosition (event.position.y);
    }

    void mouseDrag (const juce::MouseEvent& event) override
    {
        if (! event.mods.isLeftButtonDown())
            return;
        const float current = stringPosition (event.position.y);
        const float low = std::min (lastStringPosition, current);
        const float high = std::max (lastStringPosition, current);
        const float velocity = std::clamp (0.60f + std::abs (current - lastStringPosition) * 0.22f, 0.60f, 1.0f);
        for (int string = 0; string < 6; ++string)
        {
            if (static_cast<float> (string) > low && static_cast<float> (string) <= high)
            {
                pluckString (string, velocity);
                dragging = true;
            }
        }
        lastStringPosition = current;
    }

    void mouseUp (const juce::MouseEvent& event) override
    {
        if (dragging)
            return;
        const auto neck = getNeckBounds();
        if (! neck.contains (event.getPosition()))
            return;
        const int string = stringAt (event.position.y);
        if (string < 0)
            return;
        const float localX = event.position.x - static_cast<float> (neck.getX());
        if (localX < getNutWidth())
        {
            pluckString (string, 0.85f);
            return;
        }
        const float fretWidth = (static_cast<float> (neck.getWidth()) - getNutWidth()) / 12.0f;
        const int clickedFret = std::clamp (static_cast<int> ((localX - getNutWidth()) / fretWidth) + 1, 1, 12);
        auto& selected = frets[static_cast<std::size_t> (string)];
        selected = selected == clickedFret ? 0 : clickedFret;
        if (onFretsChanged != nullptr)
            onFretsChanged (frets);
        pluckString (string, 0.85f);
        repaint();
    }

private:
    juce::Rectangle<int> getNeckBounds() const
    {
        auto area = getLocalBounds().reduced (8);
        area.removeFromTop (20);
        return area;
    }
    float getNutWidth() const { return 48.0f; }
    float stringY (int string) const
    {
        const auto neck = getNeckBounds().toFloat();
        return neck.getY() + (static_cast<float> (string) + 0.5f) * neck.getHeight() / 6.0f;
    }
    float stringPosition (float y) const
    {
        const auto neck = getNeckBounds().toFloat();
        return (y - neck.getY()) / neck.getHeight() * 6.0f - 0.5f;
    }
    int stringAt (float y) const
    {
        const auto neck = getNeckBounds().toFloat();
        return neck.getHeight() <= 0.0f ? -1
            : std::clamp (static_cast<int> ((y - neck.getY()) / neck.getHeight() * 6.0f), 0, 5);
    }
    void pluckString (int string, float velocity)
    {
        const int fret = frets[static_cast<std::size_t> (string)];
        if (fret >= 0 && onPluck != nullptr)
            onPluck (string, kOpenNotes[static_cast<std::size_t> (string)] + fret, velocity);
    }
    float lastStringPosition = 0.0f;
    bool dragging = false;
};

class ResonanzPlaySurface::PianoKeyboard final : public juce::Component
{
public:
    PianoKeyboard()
    {
        whiteIndices.fill (-1);
        for (int note = kFirstNote; note <= kLastNote; ++note)
        {
            if (! isBlack (note))
            {
                whiteIndices[static_cast<std::size_t> (note)] = static_cast<int> (whiteNotes.size());
                whiteNotes.push_back (note);
            }
            else
                blackNotes.push_back (note);
        }
        activeNotes.fill (false);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    std::function<void (int, float)> onNote;

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff0c0a08));
        const auto area = getLocalBounds().reduced (3);
        const float whiteWidth = static_cast<float> (area.getWidth()) / static_cast<float> (whiteNotes.size());
        for (std::size_t index = 0; index < whiteNotes.size(); ++index)
        {
            const int note = whiteNotes[index];
            juce::Rectangle<float> key (static_cast<float> (area.getX()) + static_cast<float> (index) * whiteWidth,
                static_cast<float> (area.getY()), whiteWidth, static_cast<float> (area.getHeight()));
            g.setColour (activeNotes[static_cast<std::size_t> (note)] ? kAccent.withAlpha (0.75f) : juce::Colour (0xfff3ead6));
            g.fillRect (key.reduced (0.5f, 0.0f));
            g.setColour (juce::Colour (0x66000000));
            g.drawRect (key, 1.0f);
            if (note % 12 == 0)
            {
                g.setColour (juce::Colour (0x88000000));
                g.setFont (juce::Font (juce::FontOptions (9.0f)));
                g.drawText ("C" + juce::String (note / 12 - 1), key.reduced (1.0f).toNearestInt(), juce::Justification::centredBottom);
            }
        }
        for (const int note : blackNotes)
        {
            const int previousWhite = whiteIndices[static_cast<std::size_t> (note - 1)];
            if (previousWhite < 0)
                continue;
            const float width = whiteWidth * 0.64f;
            const float x = static_cast<float> (area.getX()) + static_cast<float> (previousWhite + 1) * whiteWidth - width * 0.5f;
            juce::Rectangle<float> key (x, static_cast<float> (area.getY()), width, static_cast<float> (area.getHeight()) * 0.62f);
            g.setColour (activeNotes[static_cast<std::size_t> (note)] ? kAccent : juce::Colour (0xff1a120c));
            g.fillRoundedRectangle (key, 2.0f);
            g.setColour (juce::Colour (0xff000000));
            g.drawRoundedRectangle (key, 2.0f, 1.0f);
        }
    }

    void mouseDown (const juce::MouseEvent& event) override { mouseIsDown = true; pressAt (event.position); }
    void mouseDrag (const juce::MouseEvent& event) override { if (mouseIsDown) pressAt (event.position); }
    void mouseUp (const juce::MouseEvent&) override
    {
        mouseIsDown = false;
        lastNote = -1;
        activeNotes.fill (false);
        repaint();
    }
    void mouseExit (const juce::MouseEvent&) override
    {
        if (! mouseIsDown) { activeNotes.fill (false); repaint(); }
    }

private:
    static constexpr int kFirstNote = 40;
    static constexpr int kLastNote = 88;
    static bool isBlack (int note)
    {
        const int pitch = note % 12;
        return pitch == 1 || pitch == 3 || pitch == 6 || pitch == 8 || pitch == 10;
    }
    int noteAt (juce::Point<float> position) const
    {
        const auto area = getLocalBounds().reduced (3).toFloat();
        if (! area.contains (position))
            return -1;
        const float whiteWidth = area.getWidth() / static_cast<float> (whiteNotes.size());
        if (position.y <= area.getY() + area.getHeight() * 0.62f)
        {
            for (const int note : blackNotes)
            {
                const int previousWhite = whiteIndices[static_cast<std::size_t> (note - 1)];
                if (previousWhite < 0)
                    continue;
                const float width = whiteWidth * 0.64f;
                const float x = area.getX() + static_cast<float> (previousWhite + 1) * whiteWidth - width * 0.5f;
                if (juce::Rectangle<float> (x, area.getY(), width, area.getHeight() * 0.62f).contains (position))
                    return note;
            }
        }
        const int index = std::clamp (static_cast<int> ((position.x - area.getX()) / whiteWidth), 0, static_cast<int> (whiteNotes.size()) - 1);
        return whiteNotes[static_cast<std::size_t> (index)];
    }
    void pressAt (juce::Point<float> position)
    {
        const int note = noteAt (position);
        if (note < 0 || note == lastNote)
            return;
        lastNote = note;
        activeNotes[static_cast<std::size_t> (note)] = true;
        if (onNote != nullptr)
            onNote (note, 0.85f);
        repaint();
    }
    std::vector<int> whiteNotes;
    std::vector<int> blackNotes;
    std::array<int, 128> whiteIndices {};
    std::array<bool, 128> activeNotes {};
    int lastNote = -1;
    bool mouseIsDown = false;
};

ResonanzPlaySurface::ResonanzPlaySurface()
{
    fretboard = std::make_unique<Fretboard>();
    piano = std::make_unique<PianoKeyboard>();
    addAndMakeVisible (*fretboard);
    addAndMakeVisible (*piano);
    fretboard->onPluck = [this] (int string, int note, float velocity) { if (onPluck != nullptr) onPluck (string, note, velocity); };
    fretboard->onFretsChanged = [this] (const std::array<int, 6>& updated)
    {
        frets = updated;
        currentChord.clear();
        statusLabel.setColour (juce::Label::textColourId, kMutedText);
        statusLabel.setText ("Digitação livre", juce::dontSendNotification);
        updatePresetSelection();
    };
    piano->onNote = [this] (int note, float velocity) { if (onPluck != nullptr) onPluck (-1, note, velocity); };

    for (std::size_t index = 0; index < kPresets.size(); ++index)
    {
        auto* button = presetButtons.add (new juce::TextButton (kPresets[index].name));
        button->setClickingTogglesState (false);
        button->onClick = [this, index] { selectPreset (static_cast<int> (index)); };
        addAndMakeVisible (*button);
    }
    chordInput.setTextToShowWhenEmpty ("Digite: F#m7, Bb, G/B…", kMutedText);
    chordInput.setTooltip ("Digite um acorde e pressione Enter");
    chordInput.onReturnKey = [this] { submitChord(); };
    addAndMakeVisible (chordInput);
    playChordButton.onClick = [this] { submitChord(); };
    addAndMakeVisible (playChordButton);
    strumDownButton.onClick = [this] { startStrum (true); };
    addAndMakeVisible (strumDownButton);
    strumUpButton.onClick = [this] { startStrum (false); };
    addAndMakeVisible (strumUpButton);
    savedChordsBox.setTextWhenNothingSelected ("Salvos");
    savedChordsBox.setTooltip ("Acordes digitados nesta sessão");
    savedChordsBox.onChange = [this]
    {
        const int index = savedChordsBox.getSelectedId() - 1;
        if (index >= 0 && index < static_cast<int> (customChords.size()))
        {
            const auto& chord = customChords[static_cast<std::size_t> (index)];
            applyChord (chord.first, chord.second);
            startStrum (true);
        }
    };
    addAndMakeVisible (savedChordsBox);
    statusLabel.setColour (juce::Label::textColourId, kMutedText);
    statusLabel.setFont (juce::Font (juce::FontOptions (11.5f)));
    statusLabel.setText ("Acorde: Solta", juce::dontSendNotification);
    addAndMakeVisible (statusLabel);
    pianoLabel.setColour (juce::Label::textColourId, kMutedText);
    pianoLabel.setFont (juce::Font (juce::FontOptions (11.0f)));
    pianoLabel.setJustificationType (juce::Justification::centredRight);
    pianoLabel.setText ("TECLADO E2–E6  •  MOUSE OU MIDI DA DAW", juce::dontSendNotification);
    addAndMakeVisible (pianoLabel);
    setWantsKeyboardFocus (true);
}

ResonanzPlaySurface::~ResonanzPlaySurface() { stopTimer(); }

void ResonanzPlaySurface::paint (juce::Graphics& g)
{
    g.fillAll (kPanel);
    g.setColour (kBorder);
    g.drawRoundedRectangle (getLocalBounds().toFloat(), 8.0f, 1.0f);
}

void ResonanzPlaySurface::resized()
{
    auto area = getLocalBounds().reduced (8);
    auto row = area.removeFromTop (28);
    const std::array<int, 8> widths { 48, 36, 34, 34, 34, 38, 34, 34 };
    for (int index = 0; index < presetButtons.size(); ++index)
    {
        presetButtons[index]->setBounds (row.removeFromLeft (widths[static_cast<std::size_t> (index)]));
        row.removeFromLeft (4);
    }
    row.removeFromLeft (4);
    savedChordsBox.setBounds (row.removeFromLeft (68));
    row.removeFromLeft (6);
    chordInput.setBounds (row.removeFromLeft (120));
    row.removeFromLeft (6);
    playChordButton.setBounds (row.removeFromLeft (48));
    row.removeFromLeft (8);
    strumDownButton.setBounds (row.removeFromLeft (76));
    row.removeFromLeft (4);
    strumUpButton.setBounds (row.removeFromLeft (68));
    area.removeFromTop (6);
    fretboard->setBounds (area.removeFromTop (186));
    area.removeFromTop (4);
    auto labels = area.removeFromTop (16);
    statusLabel.setBounds (labels.removeFromLeft (labels.getWidth() / 2));
    pianoLabel.setBounds (labels);
    piano->setBounds (area);
}

bool ResonanzPlaySurface::keyPressed (const juce::KeyPress& key)
{
    const auto character = key.getTextCharacter();
    if (character >= '1' && character <= '6') { pluck (character - '1'); return true; }
    if (key == juce::KeyPress (juce::KeyPress::spaceKey)) { startStrum (true); return true; }
    return false;
}

void ResonanzPlaySurface::selectPreset (int index)
{
    if (index < 0 || index >= static_cast<int> (kPresets.size()))
        return;
    const auto& preset = kPresets[static_cast<std::size_t> (index)];
    savedChordsBox.setSelectedId (0, juce::dontSendNotification);
    applyChord (preset.name, preset.frets);
    startStrum (true);
}

void ResonanzPlaySurface::submitChord()
{
    const auto text = chordInput.getText().trim();
    const auto parsed = resonanz::parseChord (text.toStdString());
    if (! parsed.has_value())
    {
        statusLabel.setColour (juce::Label::textColourId, juce::Colour (0xffff6b62));
        statusLabel.setText ("Acorde não reconhecido", juce::dontSendNotification);
        chordInput.grabKeyboardFocus();
        return;
    }
    const auto found = std::find_if (customChords.begin(), customChords.end(), [&text] (const auto& item) { return item.first.equalsIgnoreCase (text); });
    if (found == customChords.end())
    {
        customChords.push_back ({ text, *parsed });
        savedChordsBox.addItem (text, static_cast<int> (customChords.size()));
    }
    bool isPreset = false;
    for (const auto& preset : kPresets)
        isPreset = isPreset || text.equalsIgnoreCase (preset.name);
    if (! isPreset)
    {
        const auto item = std::find_if (customChords.begin(), customChords.end(), [&text] (const auto& chord) { return chord.first.equalsIgnoreCase (text); });
        savedChordsBox.setSelectedId (static_cast<int> (item - customChords.begin()) + 1, juce::dontSendNotification);
    }
    else
        savedChordsBox.setSelectedId (0, juce::dontSendNotification);
    chordInput.clear();
    applyChord (text, *parsed);
    startStrum (true);
}

void ResonanzPlaySurface::applyChord (const juce::String& name, const std::array<int, 6>& newFrets)
{
    frets = newFrets;
    fretboard->frets = newFrets;
    fretboard->repaint();
    currentChord = name;
    statusLabel.setColour (juce::Label::textColourId, kMutedText);
    statusLabel.setText ("Acorde: " + name, juce::dontSendNotification);
    updatePresetSelection();
}

void ResonanzPlaySurface::updatePresetSelection()
{
    for (int index = 0; index < presetButtons.size(); ++index)
        presetButtons[index]->setToggleState (currentChord.equalsIgnoreCase (kPresets[static_cast<std::size_t> (index)].name), juce::dontSendNotification);
}

void ResonanzPlaySurface::pluck (int stringIndex, float velocity)
{
    if (stringIndex < 0 || stringIndex >= 6)
        return;
    const int fret = frets[static_cast<std::size_t> (stringIndex)];
    if (fret >= 0 && onPluck != nullptr)
        onPluck (stringIndex, kOpenNotes[static_cast<std::size_t> (stringIndex)] + fret, velocity);
}

void ResonanzPlaySurface::startStrum (bool down)
{
    stopTimer();
    pendingStrum.clear();
    nextStrumNote = 0;
    const std::array<int, 6> order = down ? std::array<int, 6> { 5, 4, 3, 2, 1, 0 }
                                          : std::array<int, 6> { 0, 1, 2, 3, 4, 5 };
    int playedIndex = 0;
    for (const int string : order)
    {
        if (frets[static_cast<std::size_t> (string)] < 0)
            continue;
        pendingStrum.push_back ({ string, playedIndex * 18, 0.75f + juce::Random::getSystemRandom().nextFloat() * 0.20f });
        ++playedIndex;
    }
    strumStartedAtMs = juce::Time::getMillisecondCounterHiRes();
    fireDueStrumNotes();
    if (nextStrumNote < pendingStrum.size())
        startTimer (4);
}

void ResonanzPlaySurface::fireDueStrumNotes()
{
    const int elapsed = static_cast<int> (juce::Time::getMillisecondCounterHiRes() - strumStartedAtMs);
    while (nextStrumNote < pendingStrum.size() && pendingStrum[nextStrumNote].delayMs <= elapsed)
    {
        const auto note = pendingStrum[nextStrumNote++];
        pluck (note.stringIndex, note.velocity);
    }
}

void ResonanzPlaySurface::timerCallback()
{
    fireDueStrumNotes();
    if (nextStrumNote >= pendingStrum.size())
        stopTimer();
}
