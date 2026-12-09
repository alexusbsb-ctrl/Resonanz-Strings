#pragma once
#include "Bowed.h"
#include <array>
#include <memory>
#include <cstdint>

namespace resonanz {
struct Controls {
    int instrument = 0; // 0 violin, 1 cello
    float pressure = 0.55f, position = 0.15f, vibrato = 0.15f;
    float attack = 0.04f, release = 0.35f;
};
class StringEngine {
public:
    static constexpr int polyphony = 8;
    // STK stays at its immutable default 44100 Hz. Per-voice resampling avoids
    // changing STK's process-global sample rate when hosts run multiple instances.
    StringEngine();
    ~StringEngine();
    void prepare(double rate);
    void setControls(const Controls& value);
    void noteOn(int channel, int note, float velocity);
    void noteOff(int channel, int note);
    void sustain(int channel, bool down);
    void pitchWheel(int channel, int value);
    void allNotesOff(int channel, bool immediate);
    void reset();
    std::array<float, 2> tick();
private:
    class Body : public stk::Bowed {
    public:
        Body() : stk::Bowed(8.0) {}
        void profile(int instrument);
    };
    struct Voice {
        std::unique_ptr<Body> model;
        int note = -1, channel = 1, instrument = 0;
        bool held = false, releasing = false;
        std::uint64_t age = 0;
        double phase = 0, previous = 0, next = 0, remaining = 0;
        float pan = 0.5f;
    };
    void releaseVoice(Voice& voice);
    double frequency(int note, int channel) const;
    std::array<Voice, polyphony> voices;
    std::array<bool, 16> pedal{};
    std::array<double, 16> bends{};
    Controls controls;
    double sampleRate = 44100, step = 1;
    std::uint64_t counter = 0;
    std::array<double, 2> dcInput{}, dcOutput{};
    double dcPole = 0.997;
};
}
