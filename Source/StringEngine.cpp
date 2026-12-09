#include "StringEngine.h"
#include <algorithm>
#include <cmath>
#include <mutex>

namespace resonanz {
namespace {
std::mutex& stkLifecycleMutex() { static std::mutex mutex; return mutex; }
constexpr double pi = 3.14159265358979323846;
}
StringEngine::StringEngine() {
    // STK's sine table and sample-rate alert registry are shared: serialize only
    // construction/destruction, never the audio callback.
    std::lock_guard<std::mutex> lock(stkLifecycleMutex());
    for (auto& voice : voices) voice.model = std::make_unique<Body>();
}
StringEngine::~StringEngine() {
    std::lock_guard<std::mutex> lock(stkLifecycleMutex());
    for (auto& voice : voices) voice.model.reset();
}
void StringEngine::Body::profile(int instrument) {
    // Original STK violin body is retained; cello uses a lower, broader body.
    if (instrument == 0) {
        const double b[6][5] = {
            {1,1.5667,0.3133,-0.5509,-0.3925}, {1,-1.9537,0.9542,-1.6357,0.8697},
            {1,-1.6683,0.8852,-1.7674,0.8735}, {1,-1.8585,0.9653,-1.8498,0.9516},
            {1,-1.9299,0.9621,-1.9354,0.9590}, {1,-1.9800,0.9888,-1.9867,0.9923}};
        for (int i=0; i<6; ++i) bodyFilters_[i].setCoefficients(b[i][0],b[i][1],b[i][2],b[i][3],b[i][4]);
        stringFilter_.setPole(0.65);
    } else {
        const double frequencies[6] = {110, 190, 310, 520, 950, 1800};
        for (int i=0; i<6; ++i) {
            const double w = 2*pi*frequencies[i]/44100.0;
            const double alpha = std::sin(w)/(2*1.7), a = std::pow(10.0, 5.0/40.0);
            const double a0 = 1+alpha/a;
            bodyFilters_[i].setCoefficients((1+alpha*a)/a0,-2*std::cos(w)/a0,
                (1-alpha*a)/a0,-2*std::cos(w)/a0,(1-alpha/a)/a0);
        }
        stringFilter_.setPole(0.78);
    }
}
void StringEngine::prepare(double rate) {
    sampleRate = std::isfinite(rate) && rate >= 8000 ? rate : 44100;
    step = 44100.0 / sampleRate;
    dcPole = std::exp(-2*pi*10/sampleRate);
    reset();
}
void StringEngine::reset() {
    for (auto& v : voices) { v.model->clear(); v.note=-1; v.held=false; v.releasing=false; v.phase=0; v.previous=0; v.next=0; }
    pedal.fill(false); bends.fill(0); dcInput.fill(0); dcOutput.fill(0); counter=0;
}
void StringEngine::setControls(const Controls& value) {
    controls = value;
    controls.instrument = std::clamp(value.instrument,0,1);
    controls.pressure = std::clamp(value.pressure,0.05f,0.95f);
    controls.position = std::clamp(value.position,0.05f,0.45f);
    controls.vibrato = std::clamp(value.vibrato,0.0f,1.0f);
    controls.attack = std::clamp(value.attack,0.005f,2.0f);
    controls.release = std::clamp(value.release,0.02f,3.0f);
    for (auto& v : voices) if (v.note >= 0) {
        v.model->controlChange(2,controls.pressure*128);
        v.model->controlChange(4,controls.position*128);
        v.model->setVibrato(controls.vibrato*0.012);
    }
}
double StringEngine::frequency(int note, int channel) const {
    return 440*std::pow(2.0,(note-69+bends[static_cast<std::size_t>(channel-1)])/12.0);
}
void StringEngine::noteOn(int channel, int note, float velocity) {
    if (channel<1 || channel>16 || note<12 || note>108 || !std::isfinite(velocity)) return;
    if (velocity<=0) { noteOff(channel,note); return; }
    auto* chosen = &voices[0];
    for (auto& v : voices) {
        if (v.note<0) { chosen=&v; break; }
        if (v.age<chosen->age) chosen=&v;
    }
    auto& v=*chosen;
    v.model->clear(); v.model->profile(controls.instrument);
    v.model->controlChange(2,controls.pressure*128);
    v.model->controlChange(4,controls.position*128);
    v.model->setVibrato(controls.vibrato*0.012);
    v.model->setFrequency(frequency(note,channel));
    v.model->startBowing(std::clamp(velocity,0.01f,1.0f),1.0/(controls.attack*44100));
    v.note=note; v.channel=channel; v.instrument=controls.instrument;
    v.held=true; v.releasing=false; v.age=++counter; v.phase=0;
    v.previous=0; v.next=0; v.pan=0.35f+0.3f*static_cast<float>(note%7)/6;
}
void StringEngine::releaseVoice(Voice& v) {
    if (v.releasing) return;
    v.model->stopBowing(1.0/(controls.release*44100));
    v.releasing=true; v.remaining=(controls.release+0.3)*sampleRate;
}
void StringEngine::noteOff(int channel, int note) {
    if(channel<1 || channel>16) return;
    for(auto& v:voices) if(v.note==note && v.channel==channel && v.held) {
        v.held=false;
        if(!pedal[static_cast<std::size_t>(channel-1)]) releaseVoice(v);
    }
}
void StringEngine::sustain(int channel, bool down) {
    if(channel<1 || channel>16) return;
    pedal[static_cast<std::size_t>(channel-1)]=down;
    if(!down) for(auto& v:voices) if(v.note>=0 && v.channel==channel && !v.held) releaseVoice(v);
}
void StringEngine::pitchWheel(int channel, int value) {
    if(channel<1 || channel>16) return;
    bends[static_cast<std::size_t>(channel-1)]=2.0*(std::clamp(value,0,16383)-8192)/8192;
    for(auto& v:voices) if(v.note>=0 && v.channel==channel) v.model->setFrequency(frequency(v.note,channel));
}
void StringEngine::allNotesOff(int channel, bool immediate) {
    if(channel<1 || channel>16) return;
    pedal[static_cast<std::size_t>(channel-1)]=false;
    for(auto& v:voices) if(v.note>=0 && v.channel==channel) {
        v.held=false;
        if(immediate) { v.model->clear(); v.note=-1; } else releaseVoice(v);
    }
}
std::array<float,2> StringEngine::tick() {
    std::array<double,2> mix{};
    for(auto& v:voices) if(v.note>=0) {
        v.phase+=step;
        while(v.phase>=1) {
            v.previous=v.next; v.next=v.model->tick(); v.phase-=1;
            if(!std::isfinite(v.next) || std::abs(v.next)>100) {
                v.model->clear(); v.note=-1; v.previous=0; v.next=0; break;
            }
        }
        const double sample=(v.previous+(v.next-v.previous)*v.phase)*2.5;
        mix[0]+=sample*std::sqrt(1-v.pan); mix[1]+=sample*std::sqrt(v.pan);
        if(v.releasing && --v.remaining<=0) { v.model->clear(); v.note=-1; }
    }
    std::array<float,2> result{};
    for(std::size_t c=0;c<2;++c) {
        const double y=mix[c]-dcInput[c]+dcPole*dcOutput[c];
        dcInput[c]=mix[c]; dcOutput[c]=std::abs(y)<1e-20 ? 0:y;
        result[c]=static_cast<float>(dcOutput[c]);
    }
    return result;
}
}
