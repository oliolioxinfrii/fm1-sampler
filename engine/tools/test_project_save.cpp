#include "SamplerApp.h"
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
    {
        Session s; s.setDataDir(root.string());
        SamplerApp app(s,[](const uint8_t*,size_t){});
        float out[512]{},in[512]{};uint32_t now=0;
        auto step=[&]{s.process(out,in,256);app.tick(now+=33);std::this_thread::sleep_for(std::chrono::milliseconds(1));};
        auto finish=[&](int expected){for(int i=0;i<5000&&s.fileSaveState()==1;++i)step();assert(s.fileSaveState()==expected);step();app.tick(now+=2000);};
        auto count=[&]{int n=0;for(const auto& x:fs::directory_iterator(root))if(x.is_directory()&&x.path().filename().string().rfind("project_",0)==0)++n;return n;};
        assert(app.activeProject().empty());
        app.setGenerativeDeck(true);app.selectTrack(2);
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
        // Stage from an embedded source in the destination itself, then
        // force a failed copy. The previous snapshot must remain readable.
        const auto embedded=fs::path(first)/"t0"/"source.wav";
        fs::create_directories(embedded.parent_path());std::ofstream(embedded)<<"source bytes";
        std::ifstream old(first+"/state.txt");std::string manifest((std::istreambuf_iterator<char>(old)),{});
        assert(s.saveProject(first,"gongs",manifest,{{embedded.string(),"t0/source.wav"}},true));finish(2);
        assert(fs::file_size(embedded)==12);
        assert(s.saveProject(first,"broken","bad",{{(root/"missing.wav").string(),"t0/missing.wav"}},true));finish(3);
        assert(fs::file_size(embedded)==12&&app.loadProject(first));
        assert(count()==2);
    }
    fs::remove_all(root);puts("project identity, overwrite, duplicate protection, source copy and failed-write preservation OK");
}
