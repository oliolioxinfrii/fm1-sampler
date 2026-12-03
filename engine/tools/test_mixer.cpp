#include "SamplerApp.h"
#include "SamplerUI.h"
#include "MixerAnalysis.h"
#include "Wav.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <thread>
#include <chrono>
#include <vector>
int main(){
    using namespace mixer;
    // Measured 1 kHz left-only sine; no normalization of silent right.
    std::vector<float> pcm(2*N);
    for(int i=0;i<N;++i)pcm[2*i]=.5f*std::sin(2*Pi*1000*i/44100);
    History history;for(int i=0;i<N;i+=256)history.push(pcm.data()+2*i,256);
    std::vector<float> copy(2*N);assert(history.read(copy.data())&&copy==pcm);
    FFT fft;float p[Bins];fft.analyze(copy.data(),0,44100,p);int bin=int(std::max_element(p,p+Bins)-p);
    assert(std::abs(20*std::pow(1000.,double(bin)/(Bins-1))-1000)<50);assert(p[bin]>.12f&&p[bin]<.27f);
    fft.analyze(copy.data(),1,44100,p);assert(*std::max_element(p,p+Bins)==0);
    float lev[8]={.8f,.5f,0,0,0,0,0,0};assert(optical(0,lev)==0&&optical(4,lev)==0);assert((optical(1,lev)&0xffffff)==(hue[0]&0xffffff));assert(optical(1,lev)==optical(5,lev));assert(optical(3,lev)!=optical(1,lev));
    assert((optical(3,lev)>>24)==unsigned(std::lround(255*.88*.8)));
    float dense[8]={1,1,1,1,1,1,1,1};
    assert(adaptiveOptical(7,dense)==optical(7,dense));
    assert(adaptiveOptical(31,dense)!=optical(31,dense));
    assert((adaptiveOptical(31,dense)>>24)==(optical(31,dense)>>24));
    assert(adaptiveOptical(0,dense)==0);
    PeakAverage avg;for(int i=0;i<10;++i)avg.push(.5f);assert(std::abs(avg.value()-.5f)<1e-6f);
    avg.push(1.5f);assert(std::abs(avg.value()-.6f)<1e-6f);
    for(int i=0;i<10;++i)avg.push(0);assert(avg.value()<1e-6f);
    auto root=std::filesystem::temp_directory_path()/("fm1-mixer-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));std::filesystem::create_directories(root);
    auto file=(root/"tone.wav").string();assert(writeWav16(file,pcm,44100));
    {
        Session s(44100);s.setDataDir(root.string());SamplerApp app(s,[](const uint8_t*,size_t){});SamplerUI ui(app,false);
        s.loadSamplePath(file,false,0);s.loadSamplePath(file,false,1);
        uint32_t now=10;float out[512]{};
        auto run=[&](int blocks){for(int j=0;j<blocks;++j){s.process(out,nullptr,256);now+=6;app.tick(now);}};
        for(int i=0;i<300&&(s.trackLabel(0).empty()||s.trackLabel(1).empty());++i){run(1);std::this_thread::sleep_for(std::chrono::milliseconds(2));}
        assert(!s.trackLabel(0).empty()&&!s.trackLabel(1).empty());
        app.gotoPage(SamplerApp::P_EFILTER);app.setMixerOpen(true);app.selectTrack(1);auto k=app.mixerKnobs();assert(k[0].name=="LEVEL"&&k[1].name=="PAN"&&k[2].name=="DELAY SEND"&&k[3].name=="ROOM SEND");
        k[1].set(0.f);assert(app.mixerKnobs()[1].value=="L100");k[1].set(.5f);assert(app.mixerKnobs()[1].value=="C");k[1].set(1.f);assert(app.mixerKnobs()[1].value=="R100");k[1].set(.5f);
        k[0].set(.6f);k[2].set(.3f);k[3].set(.2f);assert(std::abs(app.state(1).vol-.6f)<1e-6&&std::abs(app.state(1).echoDelay-.3f)<1e-6&&std::abs(app.state(1).echoRoom-.2f)<1e-6);
        app.setMixerState(1,1);assert(!app.mixerAudible(1)&&app.state(1).vol==.6f);app.setMixerState(1,2);assert(app.mixerAudible(1)&&!app.mixerAudible(0));app.setMixerState(1,0);
        app.setMixerOpen(false);assert(app.track()==0&&app.page()==SamplerApp::P_EFILTER);
        app.setMixerOpen(true);s.setMode(0,2);s.setMode(1,2);s.noteOn(0,60,100);s.noteOn(1,60,100);run(50);
        assert(s.status().mixerPeak[0][0]>1e-4);assert(s.status().mixerPeak[0][1]<1e-4);
        app.setMixerState(0,1);run(120);assert(s.status().mixerPeak[0][0]<.01f);assert(s.mixerSamples(0,copy.data()));for(float v:copy)assert(std::abs(v)<1e-5);
        app.setMixerState(0,0);app.setMixerState(1,2);run(120);assert(s.status().mixerPeak[0][0]<.01f);
        ui.setSize(960,450,0,0);ui.frame(now);bool heading=false;for(auto& op:ui.ops())if(op.type==UiOp::TEXT&&op.text=="MIXER / STEREO SPECTRUM")heading=true;assert(heading);
        // Match the physical PRESETS (left) / ALGORITHM (right) arrangement.
        bool stateLeft=false,masterRight=false;
        for(const auto& op:ui.ops())if(op.type==UiOp::TEXT){
            if(op.text=="CHANNEL STATE")stateLeft=std::abs(op.f[0]-687)<.01f;
            if(op.text=="MASTER")masterRight=std::abs(op.f[0]-816)<.01f;
        }
        assert(stateLeft&&masterRight);
        const int selected=app.track(),oldState=app.mixerState(selected);
        const float oldMaster=app.mixerMaster();
        ui.touch(0,745,395,now);ui.touch(2,745,395,now);
        assert(app.mixerState(selected)==(oldState+1)%3&&std::abs(app.mixerMaster()-oldMaster)<.001f);
        ui.frame(now);ui.touch(0,846,395,now);ui.touch(2,846,395,now);
        assert(std::abs(app.mixerMaster()-.25f)<.015f&&app.mixerState(selected)==(oldState+1)%3);
        app.setMixerMaster(oldMaster);
        // PRESETS wraps in both directions and preserves combined detents.
        auto presets=[&](int delta){uint8_t m[]={0xb0,22,uint8_t(64+delta)};app.onMidi(m,3);};
        app.setMixerState(selected,0);
        presets(1);assert(app.mixerState(selected)==1);
        presets(1);assert(app.mixerState(selected)==2);
        presets(1);assert(app.mixerState(selected)==0);
        presets(-1);assert(app.mixerState(selected)==2);
        presets(-2);assert(app.mixerState(selected)==0);
        presets(4);assert(app.mixerState(selected)==1);
        app.setMixerState(selected,oldState);
        ui.frame(now);
        for(const auto& op:ui.ops())if(op.type==UiOp::TEXT)
            assert(op.text!="PRESETS KNOB"&&op.text!="ALGORITHM KNOB");
        app.setMixerOpen(false);
        auto hold=[&](int b){uint8_t down[]={0x91,uint8_t(b),100},up[]={0x81,uint8_t(b),0};app.onMidi(down,3);run(135);app.onMidi(up,3);run(1);};
        app.setEditor(false);app.gotoPage(SamplerApp::P_ENV);app.setMixerOpen(true);
        hold(SamplerApp::HOME);assert(!app.mixerOpen()&&app.editor()&&!app.fieldMode());
        app.gotoPage(SamplerApp::P_EFILTER);app.setMixerOpen(true);hold(SamplerApp::REC);
        assert(!app.mixerOpen()&&!app.editor()&&app.page()==SamplerApp::P_ENV);
        app.setMixerOpen(true);hold(SamplerApp::HOME);assert(app.editor()&&app.page()==SamplerApp::P_EFILTER);
        hold(SamplerApp::GLO);assert(app.mixerOpen());const bool light=app.lightTheme();const int octave=app.scale().octave;
        uint8_t sd[]={0x91,uint8_t(SamplerApp::SAVE),100},su[]={0x81,uint8_t(SamplerApp::SAVE),0};
        app.onMidi(sd,3);run(80);assert(app.lightTheme()==light);
        run(30);assert(app.mixerOpen()&&app.lightTheme()!=light&&app.scale().octave==octave);
        run(135);assert(app.lightTheme()!=light);
        app.onMidi(su,3);run(1);assert(app.lightTheme()!=light&&app.mixerOpen());
        hold(SamplerApp::SAVE);assert(app.mixerOpen()&&app.lightTheme()==light);
        app.onMidi(sd,3);run(10);app.onMidi(su,3);assert(app.mixerOpen()&&app.lightTheme()==light);
        hold(SamplerApp::OCT_DOWN);assert(app.lightTheme()==light&&app.scale().octave==octave);
        // Semantic gestures on the actual surface protocol.
        uint8_t hello[]={0xf0,0x7d,'D','A','W',1,0x44,2,0xf7};
        app.onSysex(hello,sizeof hello);
        auto octGesture=[&](int dir,int kind){uint8_t m[]={0xf0,0x7d,'D','A','W',1,0x47,uint8_t(dir),uint8_t(kind),0xf7};app.onSysex(m,sizeof m);};
        octGesture(0,1);assert(app.lightTheme()==light&&app.scale().octave==octave);
        octGesture(1,1);assert(app.lightTheme()==light&&app.scale().octave==octave);
        octGesture(0,0);assert(app.scale().octave==octave);
        hold(SamplerApp::GLO);assert(!app.mixerOpen()&&app.editor()&&app.page()==SamplerApp::P_EFILTER);
        app.setScale(3,0,0,0);
        octGesture(1,0);assert(app.scale().octave==1&&app.lightTheme()==light);
        octGesture(0,0);assert(app.scale().octave==0&&app.lightTheme()==light);
        octGesture(1,1);assert(app.scale().octave==1&&app.lightTheme()==light);
        app.onMidi(sd,3);run(10);assert(app.page()==SamplerApp::P_EFILTER);app.onMidi(su,3);assert(app.page()==SamplerApp::P_SAVE);
    }
    std::filesystem::remove_all(root);std::puts("mixer OK");
}
