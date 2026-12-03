// Native equivalent of the Revision XIV / Mixer III observation well.
void SamplerUI::mixerDeck(){
    const int t=app_.track();const auto color=mixer::face[t];const auto k=app_.mixerKnobs();
    auto readState=[&](int i){return app_.mixerState(i)==1?"MUTE":app_.mixerState(i)==2?"SOLO":"LIVE";};
    bevel({20,13,32,38},color);text(36,32,22,contrastInk(color),std::to_string(t+1),1,true);tap({20,13,32,38},[this]{mixerMenu_=!mixerMenu_;});
    bevel({55,13,255,38},RAISED);auto source=app_.generativeDeck()?app_.genSource():app_.sampleLabel(t);text(64,32,18,TEXT,fit(source.empty()?"Empty":source,177,18),0,true);text(301,32,10,DIM,"TRACK "+std::to_string(t+1),2);
    bevel({319,13,403,38},SURFACE);rrect({328,28,7,7},0,GREEN);text(341,32,11,TEXT,"MIXER / STEREO SPECTRUM",0,true);
    button({524,18,91,28},"RETURNS",mixerReturnsTrace_,[this]{mixerReturnsTrace_=!mixerReturnsTrace_;},10);
    button({620,18,96,28},"MASTER TRACE",mixerMasterTrace_,[this]{mixerMasterTrace_=!mixerMasterTrace_;},10);
    const bool play=app_.generativeDeck()?app_.genRunning():st_.playing;
    button({731,13,68,38},play?"STOP":"PLAY",play,[this]{app_.transportPlay();},10,true,GREEN);
    button({803,13,60,38},"HOLD",mixerHeld_,[this]{mixerHeld_=!mixerHeld_;},10);
    button({867,13,73,38},"GLO / EXIT",false,[this]{app_.setMixerOpen(false);},10);
    bevel({20,57,920,287},WELL,true);
    if(!mixerHeld_&&(!mixerAt_||now_-mixerAt_>=100)){
        float coef=mixerAt_&&mixerPersistence_>0?1-std::exp(-float(now_-mixerAt_)/mixerPersistence_):1;mixerAt_=now_?now_:1;
        if(!mixerFft_)mixerFft_=std::make_unique<mixer::FFT>();
        float p[mixer::Bins];
        for(int i=0;i<mixer::Channels;++i){if(i<8&&(!app_.mixerAudible(i)||app_.state(i).vol==0)){for(auto& a:mixerPower_[i])std::fill(a,a+mixer::Bins,0.f);continue;}
            if(!app_.session().mixerSamples(i,mixerSamples_.data()))continue;
            for(int ch=0;ch<2;++ch){mixerFft_->analyze(mixerSamples_.data(),ch,app_.session().sampleRate(),p);for(int j=0;j<mixer::Bins;++j)mixerPower_[i][ch][j]+=(p[j]-mixerPower_[i][ch][j])*coef;}
        }
    }
    constexpr float x0=60,x1=926,cy=202,hh=120;
    for(float hz:{20.f,50.f,100.f,200.f,500.f,1000.f,2000.f,5000.f,10000.f,20000.f}){float x=x0+(x1-x0)*std::log10(hz/20)/3;line(x,cy-hh,x,cy+hh,GRID,.7f);text(x,332,9,WELL_DIM,hz>=1000?num("%.0fk",hz/1000):num("%.0f",hz),1);}
    for(int db:{-60,-40,-20,0})for(int side:{-1,1}){float y=cy+side*hh*(db+80)/80;line(x0,y,x1,y,GRID,.7f);text(x0-7,y,9,WELL_DIM,std::to_string(db),2);}
    text(29,91,10,WELL_TEXT,"L",0,true);text(29,313,10,WELL_TEXT,"R",0,true);text(25,cy,8,WELL_DIM,"dBFS");
    text(28,69,10,WELL_TEXT,"STEREO / 20 HZ - 20 KHZ",0,true);text(931,69,9,WELL_DIM,"HANN / 8192 / ADAPTIVE OPTICAL",2);text(690,69,9,WELL_DIM,"PERSIST "+std::to_string(mixerPersistence_)+" MS",2);tap({560,59,137,18},[this]{mixerPersistence_=mixerPersistence_==0?140:mixerPersistence_==140?280:mixerPersistence_==280?560:mixerPersistence_==560?900:0;});
    clip({x0,cy-hh,x1-x0,2*hh});
    float levels[8];for(int i=0;i<8;++i)levels[i]=app_.mixerAudible(i)?app_.state(i).vol:0;
    uint32_t table[8][256];for(int a=0;a<8;++a)for(unsigned i=0;i<256;++i)table[a][i]=mixer::adaptiveOptical(i,levels,a);
    // Sample coverage along the logarithmic axis. Each vertical interval has
    // one exact set of covering tracks, so blend once, never in draw order.
    constexpr int cols=512;const float dx=(x1-x0)/cols;
    auto heightAt=[&](int i,int ch,float x){float j=x*(mixer::Bins-1);int a=int(j),b=std::min(mixer::Bins-1,a+1);float f=j-a;return hh*mixer::height(mixerPower_[i][ch][a]*(1-f)+mixerPower_[i][ch][b]*f);};
    // The neutral shared wet return sits behind the chromatic dry spectra.
    if(mixerReturnsTrace_)for(int ch=0;ch<2;++ch)for(int j=0;j<cols;++j){
        float v=heightAt(8,ch,(j+.5f)/cols);if(v>0)rrect({x0+j*dx,ch?cy:cy-v,dx,v},0,withAlpha(WELL_TEXT,55));
    }
    for(int ch=0;ch<2;++ch)for(int j=0;j<cols;++j){
        float x=(j+.5f)/cols,base=0;std::array<std::pair<float,int>,8> h;unsigned mask=0;
        for(int i=0;i<8;++i){float v=levels[i]>0?heightAt(i,ch,x):0;h[i]={v,i};if(v>0)mask|=1u<<i;}
        std::sort(h.begin(),h.end());
        const int dominant=h.back().second;
        for(auto [v,i]:h){if(v>base&&mask){rrect({x0+j*dx,ch?cy+base:cy-v,dx,v-base},0,table[dominant][mask]);base=v;}mask&=~(1u<<i);}
    }
    // Actual post-saturation master trace, independent of the wet overlay.
    for(int ch=0;ch<2;++ch)for(int i=9;i<10;++i){if(!mixerMasterTrace_)continue;float prev=heightAt(i,ch,0);for(int j=1;j<mixer::Bins;++j){float x=float(j)/(mixer::Bins-1),h=heightAt(i,ch,x);if(prev>0||h>0)line(x0+(x1-x0)*float(j-1)/(mixer::Bins-1),cy+(ch?prev:-prev),x0+(x1-x0)*x,cy+(ch?h:-h),withAlpha(WELL_TEXT,i==8?110:210),i==8?.8f:1.f);prev=h;}}
    endClip();line(x0,cy,x1,cy,WELL_DIM,.7f);
    auto bar=[&](Rect b,float v,uint32_t c,std::function<void(float)> f){bevel(b,TRACK,true);if(v>0)rrect({b.x+2,b.y+2,(b.w-4)*v,b.h-4},0,c);auto set=[b,f](float px,float){f(clamp01((px-b.x-2)/(b.w-4)));};hit(b,set,set);};
    for(int i=0;i<4;++i){float x=20+i*164.f;text(x,367,10,TEXT,"K"+std::to_string(i+1)+" / "+k[i].name,0,true);text(x+156,367,11,DIM,k[i].value,2);bar({x,382,156,32},k[i].norm,color,[this,t,i](float v){if(app_.track()==t)app_.mixerKnobs()[i].set(v);});}
    bevel({680,355,260,76},SURFACE);text(687,366,10,DIM,"ALGORITHM");text(804,366,10,TEXT,num("%.0f%%",100*app_.mixerMaster()),2,true);text(816,366,10,DIM,"PRESETS");text(932,366,10,TEXT,readState(t),2,true);
    bar({687,382,117,26},clamp01(app_.mixerMaster()),ACCENT,[this](float v){app_.setMixerMaster(v);});button({816,382,116,26},readState(t),app_.mixerState(t)!=0,[this,t]{app_.setMixerState(t,(app_.mixerState(t)+1)%3);},10,true,color);
    text(687,420,9,DIM,"MASTER");text(816,420,9,DIM,"CHANNEL STATE");
    text(20,440,9,DIM,"SELECT / TRACK "+std::to_string(t+1));
    auto db=[](float p){return p<=1e-6f?std::string("-INF"):num("%.1f",20*std::log10(p));};
    const bool over=st_.mixerOver>1.f;
    text(660,440,10,over?TRACE_AMBER:DIM,"PRE-SAT "+db(st_.mixerOver)+" dBFS",2,true);
    text(940,440,10,DIM,"MASTER L "+db(st_.mixerPeak[9][0])+" / R "+db(st_.mixerPeak[9][1])+" dBFS",2);
    if(mixerMenu_){bevel({20,54,350,158},SURFACE);for(int i=0;i<8;++i){Rect b{26+(i%2)*171.f,60+(i/2)*37.f,165,33};button(b,std::to_string(i+1)+" / "+readState(i),i==t,[this,i]{app_.selectTrack(i);mixerMenu_=false;},11,true,mixer::face[i]);}}
}
