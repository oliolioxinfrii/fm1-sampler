// SamplerUI: the phone interface of the sampler + looper as draw ops with its own touch handling, laid out for a 400-unit high landscape screen.
// It shows and edits exactly what the FM-1 shows (SamplerApp::knobs), so both always agree.
#pragma once
#include "../app/SamplerApp.h"
#include "Theme.h"
#include "UiOp.h"
#include "../dsp/MixerAnalysis.h"
#include <functional>
#include <string>
#include <vector>

class SamplerUI {
public:
    explicit SamplerUI(SamplerApp& app, bool loadTheme = true);
    // Reduced FM-1 emblem, at twice the hardware plot resolution.
    const std::vector<UiOp>& surfaceGraphic(uint32_t nowMs);
    void setSize(float w, float h, float topInset, float bottomInset) { W_ = w; H_ = h; top_ = topInset; bottom_ = bottomInset; }
    // Coordinates use the same units as the native UI, not design pixels.
    void setLeftCutout(float l,float t,float r,float b) { leftCutout_={l,t,r-l,b-t}; }
    void setLink(bool midi, bool usbAudio) { linkMidi_ = midi; linkAudio_ = usbAudio; }
    void frame(uint32_t nowMs);
    void openProject(bool on) { projectOpen_ = on; }
    void setEditor(bool on) { app_.setEditor(on); }   // false: the cassette deck, true: sample / page editor
    const std::vector<UiOp>& ops() const { return ops_; }
    void touch(int action /*0 down 1 move 2 up*/, float x, float y, uint32_t nowMs);
    void gesture(int action,float x1,float y1,float x2,float y2,uint32_t nowMs);

private:
    struct Rect { float x, y, w, h; bool has(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; } };
    struct Hit { Rect r; std::function<void(float, float)> down, move; std::function<void()> up; };
    void rrect(Rect r, float rad, uint32_t c);
    void stroke(Rect r, float rad, uint32_t c, float w = 1);
    void bevel(Rect r, uint32_t fill, bool inset = false);
    void scope(Rect r, bool grid = true);
    void strip(Rect r, uint32_t color, const std::string& label, float size = 11);
    void text(float x, float cy, float size, uint32_t c, const std::string& s, int align = 0, bool bold = false);
    void line(float x1, float y1, float x2, float y2, uint32_t c, float w = 1);
    void circle(float cx, float cy, float r, uint32_t c);
    void tri(float x1, float y1, float x2, float y2, float x3, float y3, uint32_t c);
    void clip(Rect r);
    void endClip();
    void hit(Rect r, std::function<void(float, float)> down, std::function<void(float, float)> move = nullptr, std::function<void()> up = nullptr);
    void tap(Rect r, std::function<void()> f);
    std::string fit(const std::string& s, float width, float size) const;
    void button(Rect r, const std::string& label, bool on, std::function<void()> f, float size = 11, bool accent = false, uint32_t color = 0);

    void topBar(Rect r);
    void deck(Rect r);
    void deckMenus(Rect r);
    void icon(int kind, float cx, float cy, uint32_t c);
    void setLight(bool on);
    void cassette(Rect r);
    void sampleView(Rect r);
    void echoPosition(Rect w, float inset);
    bool studyGraphic(Rect w, SamplerApp::Page pg, bool compact);
    void studyPhone(Rect w, SamplerApp::Page pg);
    void studyDeck();
    void mixerDeck();
    std::unique_ptr<mixer::FFT> mixerFft_;
    std::array<float,2*mixer::N> mixerSamples_{};
    float mixerPower_[mixer::Channels][2][mixer::Bins]{};
    uint32_t mixerAt_=0;
    int mixerPersistence_=560;
    std::array<mixer::PeakAverage,3> mixerMeters_{};
    float mixerMeterRead_[3]{};
    uint32_t mixerMeterAt_=0,mixerMeterReadAt_=0,mixerPeakAt_=0;
    bool mixerPeakSeen_=false,mixerOverShown_=false;
    bool mixerHeld_=false,mixerMenu_=false,mixerWasOpen_=false,mixerMasterTrace_=false,mixerReturnsTrace_=true;
    void generativeDeck();
    void generativeHub(Rect r);
    void generativePhrase(Rect r);
    void generativeSelector();
    int genSelector_=-1;
    uint32_t genMapVersion_=0;int genMapKind_=-1,genMapTrack_=-1;
    std::array<float,73*33> genMapValues_{};
    void studyTimeline(Rect r);
    void studyScopeEnergy(int track,float& mid,float& side);
    void scaleStudy(float scale,float ox,float oy,size_t first,float anchor,float stretch);
    void pageView(Rect r);   // the schematic of the active page in the place of the sample
    void knob(float cx, float cy, SamplerApp::Page page, int idx, bool unused = false);
    void timeline(Rect r);
    void key(Rect r, const std::string& label, int icon, bool on, std::function<void()> f, bool hot);
    float loopPos() const;
    void reel(float cx, float cy, float r, float ang);
    void trackList(Rect r);
    void sampleArea(Rect r);
    struct WaveView {std::weak_ptr<const SampleBuf> source;float lo=0,span=1;};
    std::array<WaveView,2*SamplerApp::kTracks> waveViews_{};
    WaveView& waveView();
    Rect waveRect_{},fieldRect_{},leftCutout_{};
    int waveTrack_=-1,gestureKind_=0,gestureTrack_=-1;
    bool gestureGen_=false;
    float gestureDist_=1,gestureAngle_=0,gestureMid_=0,gestureAnchor_=0,gestureSpan_=1,gestureRouteAngle_=0;
    float wavePanX_=0,wavePanLo_=0;
    std::weak_ptr<const SampleBuf> waveCacheSource_;
    float waveCacheLo_=-1,waveCacheSpan_=-1;
    int waveCacheBins_=0;
    std::vector<std::array<float,2>> waveCache_;
    void waveform(Rect r,bool editable);
    void waveTools(Rect r,bool editable);
    void waveZoom(float factor,float center=.5f);
    void waveFit();
    void waveSet(float lo,float span);
    float waveMinimum()const;
    void pagePanel(Rect r);
    void propertyTab(Rect r, const std::string& label, bool on, uint32_t col, float font);
    void librarySheet();
    void projectSheet();
    void saveNotice();

    SamplerApp& app_;
    float W_ = 860, H_ = 400, top_ = 0, bottom_ = 0;
    std::vector<UiOp> ops_;
    std::vector<Hit> hits_;
    Hit active_{};
    bool haveActive_ = false;
    uint32_t now_ = 0;
    int scopeEnergyTrack_ = -1;
    uint32_t scopeEnergyAt_ = 0;
    float scopeEnergyMid_ = 0.f, scopeEnergySide_ = 0.f;
    int lfoSweepTrack_ = -1;
    float lfoSweepRate_ = -1.f;
    uint32_t lfoSweepOrigin_ = 0;
    int lfoSweepShape_ = -1;
    float lfoHold_[7] = {};
    bool lfoHoldKnown_[7] = {};
    Session::Status st_{};
    bool linkMidi_ = false, linkAudio_ = false, sheetOpen_ = false, projectOpen_ = false;
    float sheetScroll_ = 0, sheetLastY_ = 0, sheetMoved_ = 0;
    Rect sheetList_{0, 0, 0, 0};
    uint32_t clearArmed_ = 0;
    float dragY_ = 0, dragV_ = 0;
    float tapeLast_ = 0;
    bool tapeGrabbed_ = false, tapeTracking_ = false;
    static constexpr int kHist = 118;   // the mixer picture: the last four seconds of the active channel (its level, the sidechain source, the gain it is pulled down to)
    float hOwn_[kHist] = {}, hSrc_[kHist] = {}, hGain_[kHist] = {}; int hPos_ = 0, hTrack_ = -1; uint32_t hAt_ = 0;
};
