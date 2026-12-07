#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <functional>
#include <memory>
#include <vector>

class ResonanzPlaySurface final : public juce::Component,
                                  private juce::Timer
{
public:
    ResonanzPlaySurface();
    ~ResonanzPlaySurface() override;

    // stringIndex: 0 = mi agudo ... 5 = mi grave; -1 = teclado de piano.
    std::function<void (int stringIndex, int midiNote, float velocity)> onPluck;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    class Fretboard;
    class PianoKeyboard;
    struct PendingStrumNote { int stringIndex = 0; int delayMs = 0; float velocity = 0.8f; };

    void selectPreset (int index);
    void submitChord();
    void applyChord (const juce::String& name, const std::array<int, 6>& newFrets);
    void pluck (int stringIndex, float velocity = 0.85f);
    void startStrum (bool down);
    void fireDueStrumNotes();
    void timerCallback() override;
    void updatePresetSelection();

    std::unique_ptr<Fretboard> fretboard;
    std::unique_ptr<PianoKeyboard> piano;
    juce::OwnedArray<juce::TextButton> presetButtons;
    juce::TextEditor chordInput;
    juce::TextButton playChordButton { "Tocar" };
    juce::TextButton strumDownButton { "↓ Palhetar" };
    juce::TextButton strumUpButton { "↑ Subir" };
    juce::ComboBox savedChordsBox;
    juce::Label statusLabel;
    juce::Label pianoLabel;
    std::array<int, 6> frets { 0, 0, 0, 0, 0, 0 };
    juce::String currentChord { "Solta" };
    std::vector<std::pair<juce::String, std::array<int, 6>>> customChords;
    std::vector<PendingStrumNote> pendingStrum;
    std::size_t nextStrumNote = 0;
    double strumStartedAtMs = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ResonanzPlaySurface)
};
