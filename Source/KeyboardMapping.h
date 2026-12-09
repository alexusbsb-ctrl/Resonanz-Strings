#pragma once
#include <string_view>

namespace resonanz {
// Chromatic notes C4..F5 (MIDI 60..77), using the PC home row.
inline constexpr std::string_view keyboardKeys = "awsedftgyhujkolp;\'";
inline constexpr int keyboardBaseOctave = 5;
inline constexpr int keyboardMidiChannel = 1;
inline constexpr int keyboardLowestNote = 12;
inline constexpr int keyboardHighestNote = 108;
inline constexpr int keyboardInitialNote = 48;
inline constexpr float keyboardVelocity = 0.8f;
}
