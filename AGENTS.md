# Native plugin maintenance

- Keep the project as a Windows x64 JUCE VST3 with its existing IDs and pinned JUCE version, so host sessions and GitHub packaging remain compatible.
- Own MidiKeyboardState in the processor and merge indirect events before DSP MIDI dispatch, so editor notes render through the same engine while external MIDI updates the piano even when reopening the editor.
- Use JUCE MidiKeyboardComponent for PC/mouse interaction and release its tracked notes on editor destruction, so input handling follows JUCE focus behavior without a global MIDI panic.
- Keep keyboard mappings in KeyboardMapping.h and regression tests in Tests/KeyboardTests.cpp, so the input contract is tested separately from synthesis safety.
