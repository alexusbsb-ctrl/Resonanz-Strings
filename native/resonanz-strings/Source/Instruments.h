#pragma once
#include <array>

namespace resonanz {
// Acoustic character of one instrument: modal body, articulation and string loss.
// Mode values approximate published body-resonance studies; they are not measured IRs.
struct InstrumentProfile {
    const char* name;
    const char* family;              // "VIOLIN" or "CELLO"
    std::array<double, 6> modeFrequencies;
    std::array<double, 6> modeBandwidths;
    std::array<double, 6> modeWeights;
    int transpose;                   // semitones applied to incoming MIDI notes
    double attack, release;          // seconds
    double vibratoRate, vibratoDepth; // Hz, cents at full vibrato
    double lossOffset;               // added to string loop loss (negative = more damping)
    double brightness;               // added to bridge low-pass smoothing (positive = darker)
    double bowGain, dryGain, outputGain;
    // Default knob positions recalled with the preset.
    double pressure, speed, position, body, damping, vibrato, outputDb;
};

inline constexpr int instrumentCount = 8;

inline constexpr std::array<InstrumentProfile, instrumentCount> instruments {{
    // 0 - original voice, values identical to the first release.
    { "Solo Violin", "VIOLIN",
      { 275, 460, 550, 1100, 1800, 2700 }, { 35, 45, 65, 110, 180, 250 }, { 0.55, 0.85, 0.55, 0.40, 0.25, 0.15 },
      0, 0.030, 0.120, 5.3, 28.0, 0.0, 0.0, 1.0, 1.8, 0.7,
      0.55, 0.45, 0.16, 0.70, 0.35, 0.18, -6.0 },
    // Stradivari "Messiah" 1716: sweet, silvery, even and refined, little edge.
    { "Stradivari Messiah 1716", "VIOLIN",
      { 280, 470, 545, 1050, 2400, 3300 }, { 30, 40, 55, 95, 260, 320 }, { 0.50, 0.80, 0.60, 0.45, 0.40, 0.20 },
      0, 0.040, 0.160, 5.5, 24.0, 0.0004, 0.04, 1.0, 1.7, 0.98,
      0.48, 0.42, 0.13, 0.75, 0.28, 0.20, -6.0 },
    // Guarneri del Gesu "Il Cannone" 1743 (Paganini): dark, powerful, big low end.
    { "Guarneri Il Cannone 1743", "VIOLIN",
      { 265, 430, 520, 980, 1650, 2500 }, { 38, 50, 70, 120, 200, 280 }, { 0.80, 1.00, 0.65, 0.40, 0.22, 0.10 },
      0, 0.025, 0.140, 5.0, 30.0, 0.0002, 0.10, 1.12, 1.9, 0.55,
      0.68, 0.52, 0.17, 0.82, 0.38, 0.22, -6.0 },
    // Stradivari "Lady Blunt" 1721: pristine, brilliant and projecting.
    { "Stradivari Lady Blunt 1721", "VIOLIN",
      { 290, 480, 565, 1150, 2100, 3000 }, { 32, 42, 58, 100, 220, 300 }, { 0.45, 0.75, 0.55, 0.50, 0.45, 0.30 },
      0, 0.028, 0.120, 5.8, 22.0, 0.0006, -0.05, 1.0, 1.8, 0.92,
      0.52, 0.48, 0.20, 0.68, 0.30, 0.16, -6.0 },
    // Cellos: body modes roughly 2.5x lower than a violin, slower bow attack,
    // longer ring-out, wider slower vibrato and played one octave below the key.
    // Stradivari "Davidov" 1712 (du Pré, Yo-Yo Ma): warm, rich, singing.
    { "Stradivari Davidov 1712", "CELLO",
      { 98, 145, 205, 410, 880, 1500 }, { 18, 22, 30, 60, 120, 200 }, { 1.10, 1.00, 0.75, 0.45, 0.25, 0.12 },
      -12, 0.070, 0.350, 4.8, 32.0, 0.0006, 0.10, 1.15, 2.0, 0.34,
      0.60, 0.42, 0.15, 0.85, 0.30, 0.20, -5.0 },
    // Montagnana "Sleeping Beauty" 1739: huge, dark, deep bass, the heaviest voice.
    { "Montagnana Sleeping Beauty 1739", "CELLO",
      { 88, 132, 190, 370, 760, 1300 }, { 16, 20, 28, 55, 110, 180 }, { 1.35, 1.15, 0.80, 0.40, 0.18, 0.08 },
      -12, 0.085, 0.420, 4.5, 34.0, 0.0008, 0.16, 1.22, 2.1, 0.48,
      0.70, 0.40, 0.14, 0.90, 0.34, 0.20, -5.0 },
    // Goffriller "Casals" 1733: earthy, woody, intense, rough-edged attack.
    { "Goffriller Casals 1733", "CELLO",
      { 102, 150, 215, 430, 950, 1700 }, { 20, 24, 34, 65, 130, 220 }, { 1.05, 0.95, 0.80, 0.55, 0.30, 0.14 },
      -12, 0.055, 0.320, 5.0, 30.0, 0.0004, 0.08, 1.18, 2.0, 0.24,
      0.72, 0.48, 0.17, 0.82, 0.36, 0.18, -5.0 },
    // Stradivari "Duport" 1711 (Rostropovich): focused, noble, powerful projection.
    { "Stradivari Duport 1711", "CELLO",
      { 95, 140, 200, 400, 900, 1600 }, { 17, 21, 30, 58, 115, 190 }, { 1.20, 1.05, 0.75, 0.50, 0.28, 0.14 },
      -12, 0.060, 0.380, 4.9, 30.0, 0.0006, 0.12, 1.18, 2.0, 0.38,
      0.64, 0.46, 0.15, 0.86, 0.32, 0.19, -5.0 },
}};
}
