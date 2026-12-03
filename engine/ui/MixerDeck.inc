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
    if(!mixerHeld_&&(!mixerMeterAt_||now_-mixerMeterAt_>=100)){
        mixerMeterAt_=now_?now_:1;
        mixerMeters_[0].push(st_.mixerOver);
        for(int ch=0;ch<2;++ch)mixerMeters_[ch+1].push(st_.mixerPeak[9][ch]);
        if(st_.mixerOver>1.f){mixerPeakSeen_=true;mixerPeakAt_=now_;}
        if(!mixerMeterReadAt_||now_-mixerMeterReadAt_>=250){
            mixerMeterReadAt_=now_?now_:1;
            for(int i=0;i<3;++i)mixerMeterRead_[i]=mixerMeters_[i].value();
            mixerOverShown_=mixerPeakSeen_&&now_-mixerPeakAt_<2000;
        }
    }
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
    text(28,69,10,WELL_TEXT,"STEREO / 20 HZ - 20 KHZ",0,true);text(931,69,9,WELL_DIM,"HANN / 8192 / ADAPTIVE OPTICAL",2);button({380,60,82,18},app_.lightTheme()?"DARK":"LIGHT",false,[this]{app_.setLight(!app_.lightTheme());},9);text(690,69,9,WELL_DIM,"PERSIST "+std::to_string(mixerPersistence_)+" MS",2);tap({560,59,137,18},[this]{mixerPersistence_=mixerPersistence_==0?140:mixerPersistence_==140?280:mixerPersistence_==280?560:mixerPersistence_==560?900:0;});
    clip({x0,cy-hh,x1-x0,2*hh});
    float levels[8];for(int i=0;i<8;++i)levels[i]=app_.mixerAudible(i)?app_.state(i).vol:0;
    uint32_t table[256];for(unsigned i=0;i<256;++i)table[i]=mixer::adaptiveOptical(i,levels);
    // Piecewise-linear spectrum envelopes rather than rectangular sample
    // columns. Split at every pairwise crossing so adjacent polygons share
    // exact boundaries and the overlap mask remains correct across a segment.
    auto heightAt=[&](int i,int ch,float x){float j=x*(mixer::Bins-1);int a=int(j),b=std::min(mixer::Bins-1,a+1);float f=j-a;return hh*std::lerp(mixer::height(mixerPower_[i][ch][a]),mixer::height(mixerPower_[i][ch][b]),f);};
    auto band=[&](float xl,float xr,float loL,float loR,float hiL,float hiR,int ch,uint32_t col){
        if(xr<=xl||!col||(hiL<=loL&&hiR<=loR))return;
        const float sign=ch?1.f:-1.f;
        float a=cy+sign*loL,b=cy+sign*loR,c=cy+sign*hiR,d=cy+sign*hiL;
        tri(xl,a,xr,b,xr,c,col);tri(xl,a,xr,c,xl,d,col);
    };
    constexpr int segments=mixer::Bins-1;
    for(int ch=0;ch<2;++ch)for(int j=0;j<segments;++j){
        const float xL=float(j)/segments,xR=float(j+1)/segments;
        const float xl=x0+(x1-x0)*xL,xr=x0+(x1-x0)*xR;
        if(mixerReturnsTrace_)band(xl,xr,0,0,heightAt(8,ch,xL),heightAt(8,ch,xR),ch,withAlpha(WELL_TEXT,55));
    }
    for(int ch=0;ch<2;++ch)for(int j=0;j<segments;++j){
        const float xL=float(j)/segments,xR=float(j+1)/segments;
        float l[8]{},r[8]{};std::array<float,30> cuts{};int n=2;cuts[0]=0;cuts[1]=1;
        for(int i=0;i<8;++i)if(levels[i]>0){l[i]=heightAt(i,ch,xL);r[i]=heightAt(i,ch,xR);}
        for(int i=0;i<8;++i)for(int k=i+1;k<8;++k){
            float a=l[i]-l[k],b=r[i]-r[k];
            if((a<0&&b>0)||(a>0&&b<0))cuts[n++]=a/(a-b);
        }
        std::sort(cuts.begin(),cuts.begin()+n);
        for(int q=0;q<n-1;++q){
            const float u=cuts[q],v=cuts[q+1];if(v-u<1e-6f)continue;
            const float mid=(u+v)*.5f;
            float xl=x0+(x1-x0)*std::lerp(xL,xR,u),xr=x0+(x1-x0)*std::lerp(xL,xR,v);
            std::array<std::pair<float,int>,8> order;unsigned mask=0;
            for(int i=0;i<8;++i){float h=std::lerp(l[i],r[i],mid);order[i]={h,i};if(h>0)mask|=1u<<i;}
            std::sort(order.begin(),order.end());float loL=0,loR=0;
            for(auto [h,i]:order){if(h<=0)continue;
                float hiL=std::max(loL,std::lerp(l[i],r[i],u)),hiR=std::max(loR,std::lerp(l[i],r[i],v));
                band(xl,xr,loL,loR,hiL,hiR,ch,table[mask]);loL=hiL;loR=hiR;mask&=~(1u<<i);
            }
        }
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
    text(420,440,9,mixerOverShown_?AMBER:DIM,mixerOverShown_?"PEAK OVER":"PEAK OK",2,true);
    text(660,440,10,DIM,"PRE-SAT AVG "+db(mixerMeterRead_[0])+" dBFS",2);
    text(940,440,10,DIM,"MASTER AVG L "+db(mixerMeterRead_[1])+" / R "+db(mixerMeterRead_[2])+" dBFS",2);
    if(mixerMenu_){bevel({20,54,350,158},SURFACE);for(int i=0;i<8;++i){Rect b{26+(i%2)*171.f,60+(i/2)*37.f,165,33};button(b,std::to_string(i+1)+" / "+readState(i),i==t,[this,i]{app_.selectTrack(i);mixerMenu_=false;},11,true,mixer::face[i]);}}
}
