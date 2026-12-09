#include "OutputSafety.h"
#include "StringEngine.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <stdexcept>

void require(bool ok, const char* name) {
    if(!ok) throw std::runtime_error(name);
}
void testNonFinite() {
    resonanz::OutputSafety safety; safety.prepare(48000);
    float frame[2]={std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity()};
    safety.process(frame,2);
    require(frame[0]==0 && frame[1]==0,"NaN and positive Infinity must become silence");
    frame[0]=-std::numeric_limits<float>::infinity(); frame[1]=std::numeric_limits<float>::denorm_min();
    safety.process(frame,2);
    require(frame[0]==0 && frame[1]==0,"Negative Infinity and denormals must become silence");
}
void testCeiling() {
    resonanz::OutputSafety safety; safety.prepare(44100);
    for(float input:{-1.0e30f,-2.0f,0.0f,2.0f,1.0e30f}) {
        float frame[2]={input,-input}; safety.process(frame,2);
        for(float sample:frame) require(std::isfinite(sample) && std::abs(sample)<=0.891250938f,"Output must not exceed -1 dBFS");
    }
}
void testStereoAndRecovery() {
    resonanz::OutputSafety safety; safety.prepare(48000);
    float frame[2]={10,1}; safety.process(frame,2);
    require(frame[1]>0 && frame[1]<0.1f,"Shared detector must attenuate the quiet stereo channel too");
    for(int i=0;i<48000;++i) { frame[0]=0.1f;frame[1]=0.05f;safety.process(frame,2); }
    require(std::abs(frame[0]-0.1f)<1e-5f && std::abs(frame[1]-0.05f)<1e-5f,"Limiter must recover without getting stuck");
}
double renderEnergy(resonanz::StringEngine& engine,int count,resonanz::OutputSafety& safety) {
    double energy=0;
    for(int i=0;i<count;++i) {
        auto frame=engine.tick(); safety.process(frame.data(),2);
        for(float x:frame) { require(std::isfinite(x)&&std::abs(x)<=resonanz::OutputSafety::ceiling,"Model output must stay finite and bounded"); energy+=x*x; }
    }
    return energy;
}
void testInstruments() {
    double violin=0,cello=0;
    for(int instrument=0;instrument<2;++instrument) {
        resonanz::StringEngine engine; engine.prepare(44100);
        resonanz::Controls controls; controls.instrument=instrument; engine.setControls(controls);
        resonanz::OutputSafety safety; safety.prepare(44100);
        engine.noteOn(1,instrument==0 ? 69:48,0.8f);
        const double energy=renderEnergy(engine,44100,safety);
        require(energy>0.01,"Both violin and cello must generate audible model output");
        if(instrument==0) violin=energy; else cello=energy;
        engine.noteOff(1,instrument==0 ? 69:48);
        renderEnergy(engine,44100,safety);
        require(renderEnergy(engine,4410,safety)<1e-8,"Released notes must decay to silence");
    }
    require(std::abs(violin-cello)>0.01,"Instrument profiles must produce different output");
}
void testSampleRatesAndPolyphony() {
    for(double sr:{22050.0,44100.0,48000.0,96000.0,192000.0}) {
        resonanz::StringEngine engine; engine.prepare(sr); resonanz::OutputSafety safety; safety.prepare(sr);
        for(int note=48;note<60;++note) engine.noteOn(1,note,0.7f);
        engine.pitchWheel(1,10000);
        require(renderEnergy(engine,static_cast<int>(sr/2),safety)>0.01,"Polyphony must produce audio at supported sample rates");
        engine.allNotesOff(1,true);
        renderEnergy(engine,static_cast<int>(sr),safety);
        require(renderEnergy(engine,1000,safety)<1e-8,"All Sound Off must silence voices");
    }
}
void testSustain() {
    resonanz::StringEngine engine; engine.prepare(44100); resonanz::OutputSafety safety; safety.prepare(44100);
    engine.noteOn(1,69,0.8f); engine.sustain(1,true); engine.noteOff(1,69);
    renderEnergy(engine,44100,safety);
    require(renderEnergy(engine,4410,safety)>0.01,"Sustain must retain a released key");
    engine.sustain(1,false); renderEnergy(engine,44100,safety);
    require(renderEnergy(engine,4410,safety)<1e-8,"Pedal release must let notes decay to silence");
}
int main() {
    try {
        testNonFinite(); testCeiling(); testStereoAndRecovery();
        testInstruments(); testSampleRatesAndPolyphony(); testSustain();
        std::cout<<"PASS: non-finite, denormals, -1 dBFS ceiling, stereo, recovery, violin/cello, sample rates, polyphony, release, sustain\n";
    } catch(const std::exception& e) { std::cerr<<"FAIL: "<<e.what()<<'\n'; return EXIT_FAILURE; }
}
