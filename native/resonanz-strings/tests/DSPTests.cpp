#include "OutputSafety.h"
#include "ViolinModel.h"
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>
#include <string>
#include <memory>
#include <string>

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
void checkSample(float value) {
    require(std::isfinite(value), "Output must never contain NaN or infinity");
    require(std::fpclassify(value) != FP_SUBNORMAL, "Output must never contain denormals");
    require(std::abs(value) <= resonanz::OutputSafety::ceiling, "Safety ceiling must be -1 dBFS");
}
void nanProtection() {
    resonanz::OutputSafety safety; safety.prepare(48000);
    float l = std::numeric_limits<float>::quiet_NaN(), r = std::numeric_limits<float>::infinity();
    safety.process(l, r); require(l == 0 && r == 0, "NaN and infinity must become exact silence");
    l = -std::numeric_limits<float>::infinity(); r = std::numeric_limits<float>::signaling_NaN();
    safety.process(l, r); require(l == 0 && r == 0, "Negative infinity and signaling NaN must become silence");
}
void denormalProtection() {
    resonanz::OutputSafety safety; safety.prepare(48000);
    float l = std::numeric_limits<float>::denorm_min(), r = -std::numeric_limits<float>::denorm_min();
    safety.process(l, r); require(l == 0 && r == 0, "Positive/negative denormals must become exact zero");
    l = 1e-25f; r = -1e-25f;
    safety.process(l, r); require(l == 0 && r == 0, "Extremely small output must be scrubbed");
}
void limiterAndClipper() {
    resonanz::OutputSafety safety; safety.prepare(48000);
    for (float input : { 1000.0f, -1000.0f, std::numeric_limits<float>::max(), -std::numeric_limits<float>::max() }) {
        safety.reset(); float l = input, r = input * 0.5f; safety.process(l, r);
        checkSample(l); checkSample(r);
        require(std::abs(l) > 0.88f, "Limiter must control an overload, not simply mute it");
        require(std::abs(r - l * 0.5f) < 1e-5f, "Stereo limiter must use linked gain");
    }
    safety.reset(); float l = 0.2f, r = -0.1f; safety.process(l, r);
    require(l == 0.2f && r == -0.1f, "Below-ceiling audio must pass unchanged before any overload");
}
void physicalModelSoundAndPitch() {
    for (double rate : { 44100.0, 48000.0, 96000.0, 192000.0 }) {
        auto model = std::make_unique<resonanz::ViolinModel>(); model->prepare(rate); model->noteOn(69, 0.8);
        const int count = static_cast<int>(rate * 0.35);
        std::vector<double> signal; signal.reserve(static_cast<std::size_t>(count));
        resonanz::OutputSafety safety; safety.prepare(rate);
        double energy = 0;
        for (int i = 0; i < count; ++i) {
            const double sample = model->tick(); require(std::isfinite(sample), "Model must stay finite");
            float l = static_cast<float>(sample), r = l; safety.process(l, r); checkSample(l); checkSample(r);
            signal.push_back(sample);
            if (i > count / 2) energy += sample * sample;
        }
        require(energy / (count / 2) > 1e-7, "Bowed A4 must produce audible energy");
        // Periodicity check around A4, no vibrato, allowing fractional-delay/body-filter tuning error.
        resonanz::Parameters p; p.vibrato = 0;
        model->setParameters(p); model->prepare(rate); model->noteOn(69, 0.8);
        signal.clear();
        for (int i = 0; i < count; ++i) signal.push_back(model->tick());
        double best = -2; int bestLag = 0;
        for (int lag = static_cast<int>(rate / 470); lag <= static_cast<int>(rate / 410); ++lag) {
            double cross = 0, a = 0, b = 0;
            for (int i = count / 2; i < count - lag; ++i) {
                const auto x = signal[static_cast<std::size_t>(i)], y = signal[static_cast<std::size_t>(i + lag)];
                cross += x * y; a += x * x; b += y * y;
            }
            const double correlation = cross / std::sqrt(std::max(1e-30, a * b));
            if (correlation > best) { best = correlation; bestLag = lag; }
        }
        const double measured = rate / bestLag;
        std::cout << "A4 at " << rate << " Hz: " << measured << " Hz, correlation " << best << '\n';
        require(best > 0.65 && measured > 420 && measured < 460, "A4 model must oscillate near 440 Hz");
    }
}
void extremeControlsAndRelease() {
    auto model = std::make_unique<resonanz::ViolinModel>(); model->prepare(48000);
    resonanz::OutputSafety safety; safety.prepare(48000);
    for (int setting = 0; setting < 2; ++setting) {
        resonanz::Parameters p; p.pressure = setting; p.speed = setting; p.position = setting ? 0.30 : 0.06;
        p.damping = setting; p.body = setting; p.vibrato = setting; model->setParameters(p);
        for (int note : { 0, 55, 62, 69, 76, 83, 95, 127, 60, 67 }) model->noteOn(note, 1.0);
        for (int i = 0; i < 48000; ++i) {
            float l = static_cast<float>(model->tick() * 100), r = l;
            safety.process(l, r); checkSample(l); checkSample(r);
        }
        model->allNotesOff();
        double tail = 0;
        for (int i = 0; i < 144000; ++i) { const auto value = model->tick(); if (i > 140000) tail += std::abs(value); }
        require(tail == 0.0, "Released voices must eventually stop exactly");
    }
    resonanz::Parameters invalid;
    invalid.pressure = std::numeric_limits<double>::quiet_NaN();
    invalid.speed = std::numeric_limits<double>::infinity();
    model->setParameters(invalid); model->noteOn(69, 0.8);
    for (int i = 0; i < 4800; ++i) require(std::isfinite(model->tick()), "Invalid controls must not poison model state");
    model->allNotesOff(true); require(model->tick() == 0, "All sound off must immediately silence model");
}
void sustainAndRetrigger() {
    auto model = std::make_unique<resonanz::ViolinModel>(); model->prepare(48000);
    model->noteOn(69, 0.8); model->controller(64, 127); model->noteOff(69);
    double sustainedEnergy = 0;
    for (int i = 0; i < 144000; ++i) { const double x = model->tick(); if (i > 140000) sustainedEnergy += x * x; }
    require(sustainedEnergy > 1e-5, "CC64 must sustain a released note");
    model->controller(64, 0);
    double releasedEnergy = 0;
    for (int i = 0; i < 144000; ++i) { const double x = model->tick(); if (i > 140000) releasedEnergy += x * x; }
    require(releasedEnergy == 0, "Releasing CC64 must end the sustained note");
    model->prepare(48000); model->noteOn(69, 0.8); model->controller(64, 127); model->noteOff(69);
    model->noteOn(69, 0.8); model->controller(64, 0);
    double retriggeredEnergy = 0;
    for (int i = 0; i < 144000; ++i) { const double x = model->tick(); if (i > 140000) retriggeredEnergy += x * x; }
    require(retriggeredEnergy > 1e-5, "Releasing sustain must not stop a newly held retriggered note");
}
// Every preset must sound, stay bounded and stop; cellos must sit an octave lower with a heavier low end.
double lowBandRatio(int instrument, int note, double& pitch) {
    const double rate = 48000;
    auto model = std::make_unique<resonanz::ViolinModel>();
    resonanz::Parameters p; p.vibrato = 0; model->setParameters(p);
    model->prepare(rate); model->setInstrument(instrument); model->noteOn(note, 0.8);
    std::vector<double> signal;
    for (int i = 0; i < 48000; ++i) { const double x = model->tick(); require(std::isfinite(x) && std::abs(x) < 4.0, "Preset output must stay finite and bounded"); signal.push_back(x); }
    double low = 0, total = 0, lp = 0;
    const double a = 1.0 - std::exp(-2.0 * resonanz::pi * 300.0 / rate);
    for (std::size_t i = 24000; i < signal.size(); ++i) { lp += (signal[i] - lp) * a; low += lp * lp; total += signal[i] * signal[i]; }
    require(total / 24000 > 1e-7, "Every preset must produce audible energy");
    double best = -2; int bestLag = 1;
    for (int lag = 40; lag <= 1200; ++lag) {
        double cross = 0, e1 = 0, e2 = 0;
        for (std::size_t i = 24000; i + static_cast<std::size_t>(lag) < 40000; ++i) {
            cross += signal[i] * signal[i + lag]; e1 += signal[i] * signal[i]; e2 += signal[i + lag] * signal[i + lag];
        }
        const double c = cross / std::sqrt(std::max(1e-30, e1 * e2));
        if (c > best + 0.02) { best = c; bestLag = lag; }
    }
    pitch = rate / bestLag;
    model->allNotesOff();
    for (int i = 0; i < 400000; ++i) model->tick();
    require(model->tick() == 0.0, "Released preset voices must stop");
    return low / total;
}
void instrumentPresets() {
    require(resonanz::instrumentCount == 8, "Original violin + 3 violins + 4 cellos");
    double violinPitch = 0;
    const double violinLow = lowBandRatio(0, 57, violinPitch);
    for (int i = 0; i < resonanz::instrumentCount; ++i) {
        double pitch = 0; const double low = lowBandRatio(i, 57, pitch);
        const bool cello = std::string(resonanz::instruments[static_cast<std::size_t>(i)].family) == "CELLO";
        std::cout << resonanz::instruments[static_cast<std::size_t>(i)].name << ": A3 key -> " << pitch << " Hz, low-band " << low << '\n';
        if (cello) {
            require(pitch > 100 && pitch < 120, "Cello presets must play the A3 key as A2 (110 Hz)");
            require(low > violinLow * 1.3, "Cello presets must carry more low-frequency weight than the violin");
        } else require(pitch > 205 && pitch < 235, "Violin presets must play the A3 key at 220 Hz");
    }
}
int main() {
    try {
        nanProtection(); denormalProtection(); limiterAndClipper();
        physicalModelSoundAndPitch(); instrumentPresets(); extremeControlsAndRelease(); sustainAndRetrigger();
        std::cout << "PASS: NaN, denormals, limiter/clipper, pitch, sample rates, extreme controls and tails\n";
        return 0;
    } catch (const std::exception& e) { std::cerr << "FAIL: " << e.what() << '\n'; return 1; }
}
