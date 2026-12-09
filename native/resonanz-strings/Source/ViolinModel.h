#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "Instruments.h"

namespace resonanz {
constexpr double pi = 3.14159265358979323846;
struct Parameters {
    double pressure = 0.55, speed = 0.45, position = 0.16;
    double body = 0.7, damping = 0.35, vibrato = 0.18;
};
inline double clean(double x) noexcept {
    return std::isfinite(x) && std::abs(x) >= 1.0e-20 ? x : 0.0;
}
class Delay {
public:
    void clear() noexcept { samples.fill(0.0); cursor = 0; }
    double read(double length) const noexcept {
        length = std::clamp(length, 2.0, static_cast<double>(size - 2));
        double index = static_cast<double>(cursor) - length;
        if (index < 0.0) index += static_cast<double>(size);
        const auto i = static_cast<std::size_t>(index);
        const double fraction = index - static_cast<double>(i);
        return samples[i] * (1.0 - fraction) + samples[(i + 1) % size] * fraction;
    }
    void write(double value) noexcept {
        samples[cursor] = std::clamp(clean(value), -4.0, 4.0);
        cursor = (cursor + 1) % size;
    }
private:
    static constexpr std::size_t size = 8192;
    std::array<double, size> samples {};
    std::size_t cursor = 0;
};
// A modal approximation of the radiating violin body (not a measured instrument IR).
class BodyMode {
public:
    void prepare(double sr, double frequency, double bandwidth) noexcept {
        const double r = std::exp(-pi * bandwidth / sr);
        a1 = 2.0 * r * std::cos(2.0 * pi * frequency / sr);
        a2 = -r * r; gain = 1.0 - r; z1 = z2 = 0.0;
    }
    double tick(double input) noexcept {
        const double out = clean(input * gain + a1 * z1 + a2 * z2);
        z2 = z1; z1 = out;
        return out;
    }
    void clear() noexcept { z1 = z2 = 0.0; }
private:
    double a1 = 0, a2 = 0, gain = 0, z1 = 0, z2 = 0;
};
class Voice {
public:
    int note = -1;
    std::uint64_t age = 0;
    bool held = false;
    void prepare(double rate, const InstrumentProfile& instrument = instruments[0]) noexcept {
        sr = rate; profile = &instrument;
        for (std::size_t i = 0; i < modes.size(); ++i)
            modes[i].prepare(sr, std::min(instrument.modeFrequencies[i], sr * 0.45), instrument.modeBandwidths[i]);
        reset();
    }
    void reset() noexcept {
        bridge.clear(); nut.clear();
        for (auto& mode : modes) mode.clear();
        envelope = bridgeLow = dcInput = dcOutput = phase = 0.0;
        held = false; note = -1;
    }
    void start(int midiNote, double velocity, std::uint64_t stamp) noexcept {
        reset(); note = midiNote; age = stamp; held = true;
        amplitude = std::clamp(velocity, 0.0, 1.0);
        frequency = 440.0 * std::pow(2.0, (static_cast<double>(note + profile->transpose) - 69.0) / 12.0);
        random = 0x9e3779b9u ^ static_cast<std::uint32_t>(midiNote + 1);
    }
    void release() noexcept { held = false; }
    bool active() const noexcept { return note >= 0; }
    double tick(const Parameters& p, double bend, double expression, double modulation) noexcept {
        if (!active()) return 0.0;
        const double target = held ? 1.0 : 0.0;
        const double time = held ? profile->attack : profile->release;
        envelope += (target - envelope) * (1.0 - std::exp(-1.0 / (time * sr)));
        if (!held && envelope < 1.0e-6) { reset(); return 0.0; }
        phase += 2.0 * pi * profile->vibratoRate / sr;
        if (phase >= 2.0 * pi) phase -= 2.0 * pi;
        const double vibratoCents = (p.vibrato + modulation * 0.35) * profile->vibratoDepth * envelope * std::sin(phase);
        const double pitch = std::clamp(frequency * std::pow(2.0, bend / 12.0 + vibratoCents / 1200.0), 20.0, sr * 0.12);
        const double period = sr / pitch;
        const double position = std::clamp(p.position, 0.06, 0.30);
        const double fromNut = -nut.read(period * (1.0 - position) - 0.5);
        const double bridgeSample = bridge.read(period * position - 0.5);
        const double smoothing = std::clamp(0.12 + p.damping * 0.35 + profile->brightness, 0.02, 0.85);
        bridgeLow = clean((1.0 - smoothing) * bridgeSample + smoothing * bridgeLow);
        const double loss = std::min(0.9996, 0.9985 - p.damping * 0.004 + profile->lossOffset);
        const double fromBridge = -bridgeLow * loss;
        random ^= random << 13; random ^= random >> 17; random ^= random << 5;
        const double noise = (static_cast<double>(random) / 4294967295.0 - 0.5) * 0.0002;
        const double bowVelocity = (0.035 + 0.18 * p.speed) * amplitude * envelope * expression * profile->bowGain;
        const double relative = bowVelocity + noise * envelope - (fromNut + fromBridge);
        // Stick/slip bow table: bounded nonlinear friction at the bow junction.
        const double slope = 12.0 - 10.0 * p.pressure;
        const double friction = std::min(1.0, std::pow(std::abs(relative * slope) + 0.75, -4.0));
        const double force = relative * friction;
        bridge.write((fromNut + force) * loss);
        nut.write((fromBridge + force) * loss);
        const double dry = bridgeSample * profile->dryGain;
        double resonant = 0.0;
        const auto& weights = profile->modeWeights;
        for (std::size_t i = 0; i < modes.size(); ++i) resonant += weights[i] * modes[i].tick(dry);
        const double radiated = dry * (1.0 - 0.45 * p.body) + resonant * p.body;
        const double out = clean(radiated - dcInput + 0.995 * dcOutput);
        dcInput = radiated; dcOutput = out;
        return out * profile->outputGain;
    }
private:
    Delay bridge, nut;
    std::array<BodyMode, 6> modes;
    const InstrumentProfile* profile = &instruments[0];
    double sr = 48000, frequency = 440, amplitude = 0;
    double envelope = 0, bridgeLow = 0, dcInput = 0, dcOutput = 0, phase = 0;
    std::uint32_t random = 1;
};
class ViolinModel {
public:
    void prepare(double rate) noexcept {
        sampleRate = std::isfinite(rate) && rate >= 8000.0 && rate <= 384000.0 ? rate : 48000.0;
        for (auto& voice : voices) voice.prepare(sampleRate, instruments[static_cast<std::size_t>(instrument)]);
        current = target; bend = 0; expression = 1; modulation = 0; sustain = false; counter = 0;
        released.fill(false);
    }
    // Switching instrument retunes the body and silences sounding voices.
    void setInstrument(int index) noexcept {
        index = std::clamp(index, 0, instrumentCount - 1);
        if (index == instrument) return;
        instrument = index; sustain = false; released.fill(false);
        for (auto& voice : voices) voice.prepare(sampleRate, instruments[static_cast<std::size_t>(instrument)]);
    }
    int getInstrument() const noexcept { return instrument; }
    void setParameters(Parameters p) noexcept {
        auto bound = [](double x, double lo, double hi, double fallback) {
            return std::isfinite(x) ? std::clamp(x, lo, hi) : fallback;
        };
        target.pressure = bound(p.pressure, 0, 1, 0.55);
        target.speed = bound(p.speed, 0, 1, 0.45);
        target.position = bound(p.position, 0.06, 0.30, 0.16);
        target.body = bound(p.body, 0, 1, 0.7);
        target.damping = bound(p.damping, 0, 1, 0.35);
        target.vibrato = bound(p.vibrato, 0, 1, 0.18);
    }
    void noteOn(int note, double velocity) noexcept {
        if (note < 0 || note > 127) return;
        if (!std::isfinite(velocity) || velocity <= 0) { noteOff(note); return; }
        clearReleased(note);
        Voice* selected = nullptr;
        for (auto& voice : voices) if (!voice.active()) { selected = &voice; break; }
        if (selected == nullptr) selected = &*std::min_element(voices.begin(), voices.end(), [](const auto& a, const auto& b) { return a.age < b.age; });
        selected->start(note, velocity, ++counter);
    }
    void noteOff(int note) noexcept {
        for (auto& voice : voices) if (voice.note == note) {
            voice.held = false;
            if (sustain) voice.held = true;
        }
        if (note >= 0 && note < 128) released[static_cast<std::size_t>(note)] = true;
    }
    void clearReleased(int note) noexcept { if (note >= 0 && note < 128) released[static_cast<std::size_t>(note)] = false; }
    void controller(int number, int value) noexcept {
        const double unit = std::clamp(value, 0, 127) / 127.0;
        if (number == 1) modulation = unit;
        if (number == 11) expression = unit;
        if (number == 64) {
            const bool next = value >= 64;
            if (sustain && !next) for (auto& voice : voices)
                if (voice.note >= 0 && released[static_cast<std::size_t>(voice.note)]) voice.release();
            sustain = next;
        }
        if (number == 120 || number == 123) allNotesOff(number == 120);
        if (number == 121) { controller(64, 0); expression = 1; modulation = 0; bend = 0; }
    }
    void pitchWheel(int value) noexcept { bend = (std::clamp(value, 0, 16383) - 8192) / 8192.0 * 2.0; }
    void allNotesOff(bool immediate = false) noexcept {
        sustain = false; released.fill(false);
        for (auto& voice : voices) { if (immediate) voice.reset(); else voice.release(); }
    }
    double tick() noexcept {
        const double amount = 1.0 - std::exp(-1.0 / (0.020 * sampleRate));
        auto smooth = [amount](double& a, double b) { a += (b - a) * amount; };
        smooth(current.pressure, target.pressure); smooth(current.speed, target.speed);
        smooth(current.position, target.position); smooth(current.body, target.body);
        smooth(current.damping, target.damping); smooth(current.vibrato, target.vibrato);
        double sum = 0;
        for (auto& voice : voices) sum += voice.tick(current, bend, expression, modulation);
        return clean(sum);
    }
private:
    std::array<Voice, 8> voices;
    std::array<bool, 128> released {};
    Parameters current, target;
    double sampleRate = 48000, bend = 0, expression = 1, modulation = 0;
    bool sustain = false;
    int instrument = 0;
    std::uint64_t counter = 0;
};
}
