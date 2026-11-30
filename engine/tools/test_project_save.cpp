#include "SamplerApp.h"
#include "Wav.h"
#include <iterator>
#include <vector>
#include <cassert>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <thread>
#include <cstdio>
namespace fs=std::filesystem;
int main(){
    const auto root=fs::temp_directory_path()/("fm1-project-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directory(root);
    const auto wav=(root/"sample_gong.wav").string();
    assert(writeWav16(wav,std::vector<float>(4800,.1f),48000));
    {
        Session s; s.setDataDir(root.string());
        SamplerApp app(s,[](const uint8_t*,size_t){});
        float out[512]{},in[512]{};uint32_t now=0;
        auto step=[&]{s.process(out,in,256);app.tick(now+=33);std::this_thread::sleep_for(std::chrono::milliseconds(1));};
        auto finish=[&](int expected){for(int i=0;i<5000&&s.fileSaveState()==1;++i)step();assert(s.fileSaveState()==expected);step();app.tick(now+=2000);};
        auto count=[&]{int n=0;for(const auto& x:fs::directory_iterator(root))if(x.is_directory()&&x.path().filename().string().rfind("project_",0)==0)++n;return n;};
        assert(app.activeProject().empty());
        app.setGenerativeDeck(true);app.selectTrack(2);
        assert(app.manageFile(0,wav,"").empty());
        for(int i=0;i<5000&&app.genSourceState()==1;++i)step();
        assert(app.manageFile(3,"","gongs").empty());finish(2);
        const auto first=app.activeProject();assert(!first.empty()&&count()==1);
        assert(app.loadProject(first));assert(app.generativeDeck()&&app.track()==2);
        app.selectTrack(4);assert(app.manageFile(5,first,"").empty());finish(2);
        assert(app.activeProject()==first&&count()==1);
        app.selectTrack(0);assert(app.loadProject(first)&&app.track()==4&&app.generativeDeck());
        assert(!app.manageFile(3,"","gongs").empty()&&count()==1);
        assert(app.manageFile(3,"","gongs copy").empty());finish(2);
        const auto second=app.activeProject();assert(second!=first&&count()==2);
        assert(!app.manageFile(1,second,"gongs").empty());
        assert(app.manageFile(1,second,"bells").empty()&&app.activeProject()==second);
        assert(!app.manageFile(5,(root/"not-a-project").string(),"").empty());
        // Saving a copy of a loaded project must release dependencies on
        // the old project's private sample copies, without touching USER WAVs.
        for(int i=0;i<5000;++i){
            bool loading=false;for(int t=0;t<Session::kTracks;++t)loading|=s.generatorLoadState(t)==1;
            if(!loading)break;step();
        }
        assert(app.manageFile(2,first,"").empty()&&count()==1);
        assert(fs::exists(wav)&&app.loadProject(second));
        // Test the directory writer separately from the app manifest.
        // Stage from an embedded source in the destination itself, then
        // force a failed copy. The previous complete snapshot must survive.
        const auto target=(root/"project_999").string();
        assert(s.saveProject(target,"writer","old",{{wav,"t0/source.wav"}}));finish(2);
        const auto embedded=fs::path(target)/"t0"/"source.wav";
        const auto bytes=fs::file_size(embedded);
        assert(s.saveProject(target,"writer","updated",{{embedded.string(),"t0/source.wav"}},true));finish(2);
        assert(fs::file_size(embedded)==bytes);
        assert(s.saveProject(target,"broken","bad",{{(root/"missing.wav").string(),"t0/missing.wav"}},true));finish(3);
        std::string manifest;std::ifstream(target+"/state.txt")>>manifest;
        assert(manifest=="updated"&&fs::file_size(embedded)==bytes&&fs::exists(target+"/loops.bin"));
        assert(count()==2);
    }
    fs::remove_all(root);puts("project identity, overwrite, duplicate protection, source copy and failed-write preservation OK");
}
