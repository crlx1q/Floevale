#pragma once
#include "winbase.hpp"
#include "ui-font.hpp"

namespace porosha {
enum Action {
    NoAction=0, HidePanel=1, CloseApp, PauseWeather, ClearWeather, RestoreDefaults, ChooseDisplay, MinimizePanel,
    ChooseLanguage, CancelReset, ConfirmReset,
    TabWeather=20,TabLayers,TabSystem,TabTerrain,
    ModeSnow=30,ModeRain,ModeLeaf,ModeFlower,
    SlideDensity=40, SlideAlpha, SlideRadius, SlideWind, SlideSpeed, SlideMelt, SlideDrift, SlideShift, SlideLeft, SlideTop, SlideWidth,
    ToggleGround=60, ToggleWindows, ToggleSweep, ToggleDepth, ToggleBehind, ToggleBar, ToggleFull, ToggleEco, ToggleMen, ToggleShelf, EnableTerrain,
    SelectHoliday=80,SelectQuality=90,SelectFps=100,SelectLanguage=110,SelectDisplay=200,OpenPanel=290, RetryLayer=291,
    HideFooter=301
};
constexpr int DesignW=584,DesignH=652;
struct Target {
    int action=0;
    Box b;
    int Config::*field=nullptr;
    int first=0,last=0,step=1,x0=0,x1=0;
    explicit operator bool()const{return action!=0;}
    bool slider()const{return field && x0<x1;}
};
struct Label {
    Box area;
    wstring value;
    int size=15,weight=400;
    U32 rgb=0xffffff;
    UINT align=DT_LEFT;
    bool wrap=false;
};
struct Panel {
    Dib dib;
    Canvas ink;
    float scale=1;
    int language=English, page=0,hot=0,focus=0,pressed=0,actualPage=0,activeHz=30,wallState=0;
    bool primaryVisible=true;
    bool keyboard=false,paused=false,fullscreenPause=false,eco=false,noIcon=false,fault=false,unwritable=false,corrupt=false,pending=false;
    bool imported=false,importInvalid=false,confirm=false,languageOpen=false,embeddedFonts=false;
    wstring display;
    vector<Label> labels;
    vector<Target> targets;
    static constexpr U32 bg=0x111111,surface=0x1a1a1a,border=0x333333,txt=0xf5f5f5,sub=0xb5b5b5,muted=0x888888;
    static constexpr U32 track=0x474747,active=0xf0f0f0,dark=0x151515,hoverFill=0x272727;
    const wchar_t* words(T k)const{return tr(language,k);}
    int px(float x)const{return iround(x*scale);}
    float scaleInv()const{return 1.f/scale;}
    Box scaled(Box b)const{return {px(float(b.x)),px(float(b.y)),px(float(b.right()))-px(float(b.x)),px(float(b.bottom()))-px(float(b.y))};}
    void label(Box b,const wstring& s,int size=15,U32 rgb=txt,int weight=400,UINT align=DT_LEFT,bool wrap=false){
        labels.push_back({scaled(b),s,size,weight,rgb,align,wrap});
    }
    void label(Box b,T key,int size=15,U32 rgb=txt,int weight=400,UINT align=DT_LEFT,bool wrap=false){
        label(b,words(key),size,rgb,weight,align,wrap);
    }
    void disc(float x,float y,float r,U32 rgb,int a=255){ink.circle(x*scale,y*scale,r*scale,rgb,a);}
    void oval(float x,float y,float rx,float ry,U32 rgb,int a=255){ink.oval(x*scale,y*scale,rx*scale,ry*scale,rgb,a);}
    void stroke(float x,float y,float x2,float y2,float size,U32 rgb,int a=255){ink.line(x*scale,y*scale,x2*scale,y2*scale,size*scale,rgb,a);}
    void rr(Box area,float radius,U32 rgb,int alpha=255){
        Box b=scaled(area);
        float r=min(radius*scale,min(b.w,b.h)*.5f);
        if(b.w<=0||b.h<=0)return;
        if(r<1){ink.fill(b.x,b.y,b.w,b.h,color(rgb,alpha));return;}
        for(int y=b.y;y<b.bottom();++y){
            float d=max(0.f,max((b.y+r)-(y+.5f),(y+.5f)-(b.bottom()-r)));
            float offset=r-std::sqrt(max(0.f,r*r-d*d));
            int dx=int(offset);
            ink.fill(b.x+dx+1,y,b.w-2*dx-2,1,color(rgb,alpha));
            int a=iround(alpha*(1-(offset-dx)));
            ink.point(b.x+dx,y,color(rgb,a));ink.point(b.right()-dx-1,y,color(rgb,a));
        }
    }
    void card(Box b,float r,U32 fill,U32 line=border){
        rr(b,r,line);rr({b.x+1,b.y+1,b.w-2,b.h-2},r-1,fill);
    }
    void hit(int id,Box b){targets.push_back({id,b,nullptr,0,0,1,0,0});}
    Target target(int x,int y) const {
        for(auto &t:targets)if(t.b.has(x,y))return t;
        return {};
    }
    Target byId(int id) const{
        for(auto &t:targets)if(t.action==id)return t;
        return {};
    }
    int nextTarget(bool reverse) const{
        if(targets.empty())return 0;
        for(size_t i=0;i<targets.size();i++)if(targets[i].action==focus)
            return targets[(i+(reverse?targets.size()-1:1))%targets.size()].action;
        return (reverse?targets.back():targets.front()).action;
    }
    bool over(int id)const{return hot==id||(keyboard&&focus==id);}
    U32 edge(int id)const{return keyboard&&focus==id?0xbcbcbc:over(id)?0x505050:border;}
    U32 buttonFill(int id,bool isActive=false)const{
        if(isActive)return pressed==id?0xc9c9c9:over(id)?0xffffff:active;
        return pressed==id?0x393939:over(id)?hoverFill:surface;
    }
    void title(T k,int y){
        label({26,y,532,22},k,14,txt,650);
    }
    void rule(int x,int y,int w){rr({x,y,w,1},0,0x303030);}
    void mark(float x,float y,float s,U32 col){
        // A sloping horizon drawn with three continuous snow strokes.
        for(int i=0;i<3;++i){
            float o=i*4.8f*s;
            int n=19;
            for(int j=0;j<n;j++){
                float a=j/float(n),b=(j+1)/float(n);
                auto p=[&](float u){return y+o+(-3.8f*std::sin(pi*u)+2.8f*(u-.5f))*s;};
                stroke(x+(a-.5f)*(21-i*1.5f)*s,p(a),x+(b-.5f)*(21-i*1.5f)*s,p(b),(1.9f-i*.22f)*s,col);
            }
        }
        stroke(x+6.5f*s,y-6.5f*s,x+6.5f*s,y-13*s,1.15f*s,col);
        stroke(x+3.2f*s,y-9.75f*s,x+9.8f*s,y-9.75f*s,1.15f*s,col);
    }
    void skyline(int mode){
        constexpr U32 sceneBg=0x121b2a;
        static constexpr U32 sky[]={0x2b5275,0x33516c,0x75465a,0x694873};
        static constexpr U32 low[]={0x66968e,0x658da2,0xdd895c,0xd994ac};
        static constexpr U32 hill[]={0x264f63,0x29415b,0x54344b,0x54385a};
        int ww=ink.w,hh=px(122.f);
        for(int y=0;y<hh;++y){
            U32 col=tint(sky[mode],low[mode],int(y*245/hh));
            ink.fill(0,y,ww,1,color(col));
        }
        for(int i=0;i<54;i++){
            U32 v=scramble(U32(i*213+413));float x=225+float(v%350),y=10+float((v>>14)%64);
            if(mode==Rain)stroke(x,y,x-2,y+5,.9f,0xcde1ee,98);
            else disc(x,y,.50f+float((v>>22)%6)*.10f,0xe8f7ff,130);
        }
        disc(425,44,34,0xffecbc,22);disc(425,44,27,0xffe5c0,36);disc(425,44,20,0xffefc7,246);
        if(mode!=Leaves)disc(417,37,18.5f,tint(sky[mode],low[mode],77));
        for(int pass=0;pass<3;++pass){
            for(int i=0;i<ww;++i){
                float x=i/scale;
                float y=72.f+pass*16.f+7*std::sin(x*.026f+pass*1.8f)+4*std::sin(x*.065f+pass*1.77f);
                y+=float(scramble(U32(i/3+pass*19))%5)*.34f;
                if(pass==0)y-=27*max(0.f,1-std::abs(x-342)/49);
                U32 col=pass==0?tint(hill[mode],0xc9dce5,54):pass==1?hill[mode]:tint(hill[mode],sceneBg,109);
                ink.fill(i,px(y),1,hh-px(y),color(col));
                if(mode==Snow&&pass==0&&y<64.f)ink.fill(i,px(y),1,px(2+(64.f-y)*.27f),color(0xb5d7dc,187));
            }
        }
        for(int i=0;i<39;++i){
            float x=255+i*8.9f;U32 k=scramble(U32(i*7+8));
            float h=7.f+float(k%33),y=108+7*std::sin(x*.035f);
            for(int j=0;j<4;++j){
                float g=h*(.11f+.029f*j),v=y-h+h*(j*.20f+.16f);
                stroke(x-g,v+g,x,v-g,2.3f,0x162e40);stroke(x+g,v+g,x,v-g,2.3f,0x162e40);
                if(mode==Snow)stroke(x-g,v+g-1,x,v-g-1,.9f,0xbbd4d5,190);
            }
            stroke(x,y-h,x,y,1.5f,0x162e40);
        }
        // Cabin, lit windows and chimney smoke.
        rr({449,83,48,24},2,0x633e3b);
        rr({478,74,5,14},1,0x59403d);
        for(int i=0;i<12;++i)stroke(448+i*1.4f,89-i*1.06f,498-i*1.4f,89-i*1.06f,2,0x322b3c);
        stroke(445,88,470,71,3,0xe8e3dc);stroke(470,71,500,88,3,0xe8e3dc);
        for(int x:{456,470,484}){rr({x,92,6,8},1,0xffde91);disc(x+3,96,6,0xffca75,36);}
        for(int j=0;j<4;++j)disc(480+j*1.25f,71-j*3.6f,1.8f+j*.3f,0xe2f3ff,104-j*19);
        for(int ix=0;ix<ww;++ix){
            int y0=px(109+4*std::sin((ix/scale)*.025f));
            ink.fill(ix,y0,1,hh-y0,color(sceneBg));
            ink.fill(ix,0,1,hh,color(sceneBg,bound(270-int(ix*scaleInv()*.76f),0,244)));
        }

        // The cabin, mountain silhouettes, palette and placement above are the
        // original banner. Blend only the bottom edge into the neutral panel.
        for(int y=px(111);y<hh;y++)ink.fill(0,y,ww,1,color(bg,bound(iround(255.f*(y-px(111))/max(1,hh-1-px(111))),0,255)));
        mark(34,35,1.02f,0xf5f5f5);
        label({57,15,271,44},AppName,32,0xffffff,700);
        wstring status;
        if(fault)status=words(T::OverlayError);
        else if(paused)status=words(T::Paused);
        else if(fullscreenPause)status=words(T::ScreenPaused);
        else status=wstring(modeTitle(language,mode))+L"  ·  "+to_wstring(activeHz)+L" "+words(T::Fps)+(eco?wstring(L"  ·  ")+words(T::Battery):L"");
        disc(27,74,2.8f,(paused||fullscreenPause||fault)?0xb4b4b4:0xffffff);
        label({38,60,268,28},status,13,0xe6e6e6,500);
        hit(MinimizePanel,{499,12,32,31});hit(HidePanel,{540,12,32,31});
        for(int id:{MinimizePanel,HidePanel}){
            Box b=byId(id).b;
            const U32 color=pressed==id?0x333333:over(id)?0x303030:0x131313;
            rr(b,10,color,over(id)?242:172);
            if(id==MinimizePanel)stroke(509,30,521,30,1.65f,0xffffff);
            else{stroke(551,23,561,33,1.65f,0xffffff);stroke(561,23,551,33,1.65f,0xffffff);}
        }
        if(!confirm&&(hot==MinimizePanel||hot==HidePanel)){
            Box hint{366,47,204,28};
            rr(hint,7,0x141414,240);
            label({hint.x+6,hint.y,hint.w-12,hint.h},hot==MinimizePanel?T::Minimize:T::CloseButton,12,0xffffff,550,DT_CENTER);
        }
    }
    void tabs(){
        constexpr T names[]={T::Weather,T::Effects,T::System,T::Terrain};
        card({24,130,536,41},12,0x181818);
        for(int i=0;i<4;++i){
            Box b={28+132*i,134,132,33};b.w-=4;
            int id=TabWeather+i;
            hit(id,b);
            if(actualPage==i||over(id))rr(b,8,actualPage==i?0x373737:0x242424);
            label({b.x+4,b.y,b.w-8,b.h},names[i],14,actualPage==i?txt:sub,actualPage==i?650:500,DT_CENTER);
        }
    }
    void modeIcon(float x,float y,int mode,U32 fg,U32 fill){
        if(mode==Snow){
            for(int i=0;i<6;++i){
                float a=i*pi/3-pi/2,dx=std::cos(a),dy=std::sin(a);
                stroke(x,y,x+dx*11,y+dy*11,1.6f,fg);
                float bx=x+dx*6.1f,by=y+dy*6.1f;
                for(float sign:{-1.f,1.f})stroke(bx,by,bx-dy*sign*2.6f+dx*2.5f,by+dx*sign*2.6f+dy*2.5f,1.5f,fg);
            }
        }else if(mode==Rain){
            disc(x-6.6f,y-3,4.7f,fg);disc(x+.3f,y-6,6.1f,fg);disc(x+6.8f,y-3,4.6f,fg);
            stroke(x-7.4f,y-.4f,x+7.4f,y-.4f,6.3f,fg);
            for(int i=-1;i<=1;++i)stroke(x+5.4f*i+1,y+6.5f,x+5.4f*i-1,y+10.5f,1.65f,fg);
        }else if(mode==Leaves){
            for(int i=0;i<22;++i){
                float f=i/21.f,px=x-8.4f+18.f*f,py=y+7.8f-16.f*f;
                float w=std::sin(pi*f)*(5.7f-.8f*f);
                stroke(px-w*.7f,py-w*.72f,px+w*.7f,py+w*.72f,1.05f,fg);
            }
            stroke(x-9,y+10,x+5.5f,y-5.4f,1.35f,fill);
            stroke(x-9,y+10,x-7.1f,y+7.8f,1.5f,fg);
        }else{
            for(int i=0;i<5;++i){
                float a=i*2*pi/5-pi*.5f;
                disc(x+std::cos(a)*6.4f,y+std::sin(a)*6.4f,4.1f,fg);
            }
            disc(x,y,4.3f,fg);disc(x,y,2.4f,fill);disc(x,y,1.f,fg);
        }
    }
    void modeCards(const Config &cfg){
        for(int mode=0;mode<4;++mode){
            bool on=cfg.mode==mode;
            int id=ModeSnow+mode;
            Box b{24+136*mode,211,128,75};hit(id,b);
            U32 bg_=buttonFill(id,on),fg=on?dark:txt;
            card(b,12,bg_,on?bg_:edge(id));
            modeIcon(b.x+b.w*.5f,b.y+24,mode,fg,bg_);
            if(on)disc(b.right()-10,b.y+10,2.2f,dark);
            label({b.x+6,b.y+42,b.w-12,24},modeTitle(language,mode),14,fg,on?700:550,DT_CENTER);
        }
    }
    void slider(const Config &cfg,int id,int y,T name,int Config::*field,int lo,int hi,int step=1,bool enabled=true,int h=42){
        int v=cfg.*field;
        Box area{28,y,528,h};
        constexpr int x0=244,x1=470;
        if(enabled)targets.push_back({id,area,field,lo,hi,step,x0,x1});
        label({39,y,187,h},name,14,enabled?txt:muted,500);
        const U32 fore=enabled?0xeeeeee:0x888888;
        float pos=x0+(x1-x0)*float(bound(v,lo,hi)-lo)/(hi-lo),center=y+h*.5f;
        stroke(float(x0),center,float(x1),center,3,enabled?track:0x363636);
        if(id==SlideWind){
            float zero=(x0+x1)*.5f;
            stroke(zero,center-4.5f,zero,center+4.5f,1.25f,0x777777);stroke(zero,center,pos,center,3,fore);
        }else stroke(float(x0),center,pos,center,3,fore);
        if(over(id)&&enabled)disc(pos,center,10.5f,0xffffff,32);
        disc(pos,center,6.8f,fore);
        if(pressed!=id)disc(pos,center,3.4f,enabled?0x303030:0x333333);
        wstring val=to_wstring(v)+L"%";
        if(id==SlideWind)val=v==0?words(T::Calm):(v>0?L"+":L"")+to_wstring(v);
        if(id==SlideMelt&&!v)val=words(T::Off);
        if(id==SlideDrift)val=to_wstring(v)+L" "+words(T::Pixels);
        if(!enabled)val=L"—";
        label({485,y,60,h},val,13,fore,650,DT_RIGHT);
    }
    void toggle(const Config &cfg,int id,Box b,T name,int Config::*field,bool enabled=true){
        bool on=cfg.*field;
        if(enabled)targets.push_back({id,b,field,0,1,1,0,0});
        if(over(id)&&enabled)rr(b,8,0x262626);
        int cx=b.right()-26,cy=b.y+b.h/2;
        U32 track_=!enabled?0x303030:on?0xf0f0f0:0x494949;
        rr({cx-16,cy-9,32,18},9,track_);
        disc(cx+(on&&enabled?7:-7),cy,6.3f,!enabled?0x626262:on?0x222222:0xe0e0e0);
        label({b.x+10,b.y+1,b.w-55,b.h-2},name,13,enabled?txt:muted,500,DT_LEFT,true);
    }
    void choice(int first,int selected,int y,T name,std::initializer_list<wstring> values,bool enabled=true,int left=177){
        const int right=547,wide=right-left,h=33;
        label({39,y,left-47,h},name,13,enabled?txt:muted,500);
        card({left,y,wide,h},8,0x151515,0x323232);
        int i=0,n=int(values.size());
        for(auto &v:values){
            const int id=first+i,a=left+i*wide/n,b=left+(i+1)*wide/n;
            Box rect{a+3,y+3,b-a-6,h-6};++i;
            bool on=id==first+selected;
            if(enabled)hit(id,rect);
            if(enabled&&(on||over(id)))rr(rect,6,on?0x3e3e3e:0x272727);
            label({rect.x+2,rect.y,rect.w-4,rect.h},v,13,!enabled?muted:on?txt:sub,on?650:500,DT_CENTER);
        }
    }
    void actionButton(int id,Box b,T name,bool primary=false,bool enabled=true){
        if(enabled)hit(id,b);
        U32 fill=enabled?buttonFill(id,primary):surface;
        card(b,9,fill,primary&&enabled?fill:enabled?edge(id):border);
        label({b.x+6,b.y,b.w-12,b.h},name,14,!enabled?muted:primary?dark:txt,600,DT_CENTER);
    }
    void weatherPage(const Config &c){
        title(T::Precipitation,183);
        modeCards(c);
        title(T::Motion,294);
        card({24,322,536,220},12,surface);
        constexpr int ids[]={SlideDensity,SlideAlpha,SlideRadius,SlideWind,SlideSpeed};
        constexpr T names[]={T::Intensity,T::Opacity,T::ParticleSize,T::Wind,T::FallSpeed};
        constexpr int Config::*fields[]={&Config::intensity,&Config::opacity,&Config::size,&Config::wind,&Config::speed};
        constexpr int lo[]={0,5,40,-100,30}, hi[]={200,100,225,100,210};
        for(int i=0;i<5;i++){
            int y=327+i*42;
            slider(c,ids[i],y,names[i],fields[i],lo[i],hi[i]);
            if(i<4)rule(39,y+41,505);
        }
    }
    void effectsPage(const Config &c){
        title(T::Accumulation,183);
        card({24,211,536,187},12,surface);
        bool solid=c.mode!=Rain;
        toggle(c,ToggleWindows,{29,218,260,43},solid?T::WindowSnow:T::WindowDrops,&Config::windows);
        toggle(c,ToggleGround,{292,218,262,43},T::Ground,&Config::ground,solid);
        rule(39,263,506);
        toggle(c,ToggleSweep,{29,266,260,43},T::Sweep,&Config::sweep);
        toggle(c,ToggleDepth,{292,266,262,43},T::Depth,&Config::depth);
        rule(39,310,506);
        slider(c,SlideMelt,313,c.mode==Leaves?T::LeafFade:c.mode==Blossom?T::PetalFade:T::Melt,&Config::melt,0,100,1,solid,39);
        rule(39,352,506);
        slider(c,SlideDrift,354,c.mode==Snow?T::BankHeight:T::LayerHeight,&Config::drift,6,100,1,solid,39);
        title(T::Seasonal,403);
        card({24,432,536,110},12,surface);
        bool snow=c.mode==Snow;
        choice(SelectHoliday,c.decor,440,T::SeasonMode,{words(T::Auto),words(T::None),words(T::NewYear),words(T::Halloween)},snow,151);
        toggle(c,ToggleMen,{30,475,523,36},T::Snowmen,&Config::snowmen,snow);
        label({39,511,502,25},!snow?T::SnowOnly:c.snowmen?T::HoverSnowman:T::CalendarHint,12,sub,450,DT_LEFT,true);
    }
    void systemPage(const Config &c){
        title(T::DisplayPerformance,183);
        card({24,211,536,136},12,surface);
        label({39,219,131,35},T::DisplayOn,13,txt,500);
        Box pick{177,219,370,35};hit(ChooseDisplay,pick);
        card(pick,8,over(ChooseDisplay)?hoverFill:0x151515,edge(ChooseDisplay));
        label({188,219,333,35},display.empty()?wstring(words(T::AllScreens)):display,14,txt,550);
        stroke(526,234,531,239,1.4f,sub);stroke(531,239,536,234,1.4f,sub);
        int fps=2;
        for(int i=0;i<6;++i)if(c.fps==Config::rates[i])fps=i;
        choice(SelectFps,fps,260,T::Framerate,{L"15",L"24",L"30",L"45",L"60",words(T::Auto)});
        choice(SelectQuality,c.quality,300,T::Quality,{words(T::EcoQuality),words(T::Balanced),words(T::High)});
        title(T::Overlay,354);
        card({24,382,536,94},12,surface);
        toggle(c,ToggleBehind,{29,387,260,40},T::Behind,&Config::behind);
        toggle(c,ToggleBar,{292,387,262,40},T::Taskbar,&Config::underBar);
        rule(39,428,506);
        toggle(c,ToggleFull,{29,430,260,40},T::OverFullscreen,&Config::fullscreen);
        toggle(c,ToggleEco,{292,430,262,40},T::BatteryLimit,&Config::eco);
        label({26,496,335,18},T::RefreshHint,12,sub,450);
        label({26,514,335,19},T::BatteryHint,12,sub,450);
        actionButton(RestoreDefaults,{374,491,186,40},T::ResetButton);
    }
    void terrainPage(const Config &c){
        title(T::WallpaperRelief,183);
        card({24,211,536,145},12,surface);
        label({39,220,302,34},T::WallpaperSnow,16,txt,650);
        bool on=wallState==1,enabled=on||(c.mode==Snow&&primaryVisible&&wallState!=2);
        actionButton(EnableTerrain,{382,221,165,33},on?T::WallpaperOff:wallState==2?T::Computing:T::WallpaperRead,on,enabled);
        T a=T::ReliefPrompt1,b=T::ReliefPrompt2;
        if(on){a=T::ReliefActive1;b=T::ReliefActive2;}
        else if(!primaryVisible||c.mode!=Snow){a=T::ReliefBlocked1;b=T::ReliefBlocked2;}
        else if(wallState==3){a=T::ReliefFailed1;b=T::ReliefFailed2;}
        label({39,258,507,21},a,13,sub,450);
        label({39,280,507,21},b,12,sub,450);
        rule(39,306,506);
        slider(c,SlideShift,309,T::VerticalShift,&Config::reliefShift,-25,25,1,on&&c.mode==Snow,41);
        title(T::ExtraLedge,362);
        card({24,390,536,152},12,surface);
        toggle(c,ToggleShelf,{29,395,525,35},T::LedgeOn,&Config::shelf);
        rule(39,431,506);
        slider(c,SlideLeft,432,T::LeftInset,&Config::shelfLeft,0,max(1,100-c.shelfWidth),1,c.shelf&&c.shelfWidth<100,35);
        slider(c,SlideTop,468,T::TopInset,&Config::shelfTop,5,95,1,c.shelf,35);
        slider(c,SlideWidth,504,T::LedgeWidth,&Config::shelfWidth,6,100,1,c.shelf,35);
    }
    void globe(float x,float y){
        int n=18;
        for(int i=0;i<n;i++){
            float a=2*pi*i/n,b=2*pi*(i+1)/n;
            stroke(x+std::cos(a)*6.1f,y+std::sin(a)*6.1f,x+std::cos(b)*6.1f,y+std::sin(b)*6.1f,1.0f,sub);
            stroke(x+std::cos(a)*2.5f,y+std::sin(a)*6.1f,x+std::cos(b)*2.5f,y+std::sin(b)*6.1f,1.0f,sub);
        }
        stroke(x-5.5f,y,x+5.5f,y,.95f,sub);
    }
    void footer(){
        rule(24,554,536);
        T msg=fault?T::OverlayRetry:corrupt?T::IniCorrupt:unwritable?T::IniLocked:noIcon?T::NoTray:pending?T::Saving:
            importInvalid?T::ImportInvalid:imported?T::Imported:T::LocalIni;
        label({24,563,404,29},msg,12,(fault||corrupt||unwritable)?txt:sub,500,DT_LEFT,true);
        Box b{441,562,119,31};hit(ChooseLanguage,b);
        card(b,8,over(ChooseLanguage)?hoverFill:surface,edge(ChooseLanguage));
        globe(455,577);
        label({466,562,74,31},languageNames[language],13,txt,550);
        stroke(543,576,547,580,1.4f,sub);stroke(547,580,551,576,1.4f,sub);
        actionButton(fault?RetryLayer:PauseWeather,{24,601,149,34},fault?T::Retry:paused?T::Resume:T::Pause,true);
        actionButton(ClearWeather,{181,601,129,34},T::Clear);
        actionButton(HideFooter,{318,601,121,34},noIcon?T::Minimize:T::Tray);
        actionButton(CloseApp,{447,601,113,34},T::Quit);
    }
    void languagePicker(){
        targets.clear();
        hit(ChooseLanguage,{441,562,119,31});
        rr({375,412,189,148},14,0x050505,140);
        card({375,407,185,150},13,0x202020,0x4a4a4a);
        label({387,414,159,23},T::Language,12,sub,650);
        for(int i=0;i<3;i++){
            const int id=SelectLanguage+i;Box b{383,440+i*36,169,33};
            hit(id,b);
            bool on=i==language;
            if(on||over(id))rr(b,7,on?0x393939:0x2c2c2c);
            label({b.x+11,b.y,b.w-40,b.h},languageNames[i],14,txt,on?650:500);
            if(on){
                stroke(b.right()-22,b.y+17,b.right()-18,b.y+21,1.65f,txt);
                stroke(b.right()-18,b.y+21,b.right()-11,b.y+13,1.65f,txt);
            }
        }
    }
    void dialog(){
        // Keep the underlying labels (drawn against a tinted backing) and
        // modal content on separate paint passes. No OS-language buttons.
        ink.fill(0,0,ink.w,ink.h,color(0x000000,175));
        targets.clear();
        card({86,225,412,193},17,0x202020,0x535353);
        label({109,244,366,47},T::ResetTitle,22,txt,700,DT_LEFT,true);
        label({109,299,366,52},T::ResetDetail,14,sub,500,DT_LEFT,true);
        actionButton(CancelReset,{109,368,159,34},T::Cancel);
        actionButton(ConfirmReset,{281,368,194,34},T::ResetConfirm,true);
    }
    void focusFrame(){
        if(!keyboard)return;
        auto t=byId(focus);
        if(!t)return;
        Box b=t.b;
        const int y=b.bottom()-2;
        stroke(float(b.x+8),float(y),float(b.right()-8),float(y),1.5f,0x929292);
    }
    struct Fonts {
        struct F{int size,weight;HFONT handle;};
        vector<F> cache;
        HFONT get(int size,int weight,bool embedded){
            for(auto f:cache)if(f.size==size&&f.weight==weight)return f.handle;
            const wchar_t *face=embedded?(weight>=570&&weight<680?L"Open Sans Semibold":L"Open Sans"):L"Segoe UI";
            DWORD fw=embedded?(weight>=680?FW_BOLD:FW_NORMAL):DWORD(weight);
            HFONT h=CreateFontW(-size,0,0,0,fw,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_TT_ONLY_PRECIS,
                CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH|FF_SWISS,face);
            if(h)cache.push_back({size,weight,h});
            return h;
        }
        void clear(){for(auto f:cache)DeleteObject(f.handle);cache.clear();}
        ~Fonts(){clear();}
    } fonts;
    // Returns false when a label did not fit even after reducing its size.
    // Kept separate so QA measures real glyphs with the release GDI path.
    bool drawText(HDC dc){
        SetBkMode(dc,TRANSPARENT);
        auto orig=GetCurrentObject(dc,OBJ_FONT);
        bool all=true;
        for(const auto &l:labels){
            int natural=max(8,px(float(l.size)));
            int floor=max(7,min(natural,px(float(max(10,l.size-3)))));
            bool fits=false;
            int h=0;
            const UINT flag=l.wrap?DT_WORDBREAK:DT_SINGLELINE;
            for(int fs=natural;fs>=floor;--fs){
                HFONT f=fonts.get(fs,l.weight,embeddedFonts);if(f)SelectObject(dc,f);
                int w=0;
                if(l.wrap){
                    RECT rc{0,0,l.area.w,0};
                    DrawTextW(dc,l.value.c_str(),int(l.value.size()),&rc,DT_NOPREFIX|DT_CALCRECT|DT_WORDBREAK);
                    w=rc.right-rc.left;h=rc.bottom-rc.top;
                }else{
                    SIZE ext{};
                    GetTextExtentPoint32W(dc,l.value.c_str(),int(l.value.size()),&ext);
                    w=ext.cx;h=ext.cy;
                }
                if(w<=l.area.w&&h<=l.area.h){fits=true;break;}
            }
            all&=fits;
#ifdef FLOE_QA_LAYOUT
            if(!fits)std::fwprintf(stderr,L"FIT FAIL lang=%d scale=%f w=%d h=%d: %ls\n",language,scale,l.area.w,l.area.h,l.value.c_str());
#endif
            SetTextColor(dc,RGB(l.rgb>>16,(l.rgb>>8)&255,l.rgb&255));
            int top=l.area.y+(l.wrap?max(0,(l.area.h-h)/2):0);
            RECT box{l.area.x,top,l.area.right(),l.area.bottom()};
            DrawTextW(dc,l.value.c_str(),int(l.value.size()),&box,l.align|flag|DT_NOPREFIX|(l.wrap?0:DT_VCENTER)|DT_END_ELLIPSIS);
        }
        if(orig)SelectObject(dc,orig);
        return all;
    }
    bool compose(int width,int height,const Config &c){
        if(!dib.create(width,height))return false;
        GdiFlush();
        float nextScale=min(width/float(DesignW),height/float(DesignH));
        if(std::abs(nextScale-scale)>.005f)fonts.clear();
        scale=nextScale;
        actualPage=bound(page,0,3);language=lang(c.language);
        ink.attach(width,height,dib.data);ink.fill(0,0,width,height,color(bg));
        labels.clear();targets.clear();
        skyline(c.mode);tabs();
        if(actualPage==0)weatherPage(c);else if(actualPage==1)effectsPage(c);else if(actualPage==2)systemPage(c);else terrainPage(c);
        footer();
        bool fit=drawText(dib.dc);
        if(confirm||languageOpen){
            GdiFlush();
            labels.clear();
            if(confirm)dialog();else languagePicker();
            fit=drawText(dib.dc)&&fit;
        }
        // Flush GDI writes before patching the same DIB's focus cues.
        if(keyboard){GdiFlush();focusFrame();}
        return fit;
    }
    void presentEntrance(float progress){
        if(progress>=1.f)return;
        // A single, brief reveal of the existing UI. All geometry, hit
        // targets and the completed image are exactly the normal window.
        GdiFlush();
        for(int y=0;y<dib.height;++y){
            const float delay=.105f*y/max(1,dib.height-1);
            const float k=bound((progress-delay)/(1.f-delay),0.f,1.f);
            const float rest=1.f-k;
            const int a=iround(256*(.34f+.66f*(1.f-rest*rest*rest)));
            auto *row=dib.data+size_t(y)*dib.width;
            for(int x=0;x<dib.width;++x)row[x]=0xff000000u|tint(bg,row[x],a);
        }
    }
    bool paint(HWND win,HDC out,const Config &c,float entrance=1.f){
        RECT r;GetClientRect(win,&r);
        int width=r.right-r.left,height=r.bottom-r.top;
        compose(width,height,c);
        if(!dib.dc)return false;
        presentEntrance(entrance);
        BitBlt(out,0,0,width,height,dib.dc,0,0,SRCCOPY);
        return true;
    }
};
} // namespace porosha
