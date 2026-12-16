// Windows GDI layout regression. No capture or access to other windows.
#define FLOE_QA_LAYOUT
#include "../src/panel.hpp"
#include <cstdio>
#include <set>

using namespace porosha;
static bool panelOkay(Panel &panel,int langCode,int page,int state,float scale){
    Config c;c.language=langCode;c.mode=state%4;c.wind=(state%2)?-100:100;
    c.intensity=200;c.size=225;c.fps=0;c.decor=NewYear;c.shelf=1;c.sweep=state%2;
    c.snowmen=(state/2)%2;c.shelfWidth=state<5?94:100;c.shelfLeft=2;c.reliefShift=25;
    panel.page=page;panel.wallState=state%4;panel.confirm=page==2&&state==1;
    panel.languageOpen=page==0&&state==4;
    panel.paused=state==2;panel.fullscreenPause=state==3;panel.eco=state==0;
    panel.noIcon=state==5;panel.corrupt=state==6;panel.fault=state==7;
    panel.unwritable=state==8;panel.pending=state==9;
    panel.importInvalid=state==10;panel.imported=state==11;
    panel.primaryVisible=state!=1;panel.activeHz=165;
    panel.hot=state==6?MinimizePanel:state==7?HidePanel:0;
    panel.keyboard=state==7;panel.focus=page==2?RestoreDefaults:ModeLeaf;
    Screen d;d.ordinal=12;d.rect={-2200,-1080,15360,8640};d.primary=true;
    panel.display=d.label(langCode);
    int w=iround(DesignW*scale),h=iround(DesignH*scale);
    bool pass=panel.compose(w,h,c);GdiFlush();
    std::set<int> seen;
    for(auto &t:panel.targets){
        auto b=panel.scaled(t.b);
        pass&=seen.insert(t.action).second && b.x>=0&&b.y>=0&&b.right()<=w&&b.bottom()<=h&&!b.empty();
    }
    if(panel.confirm)pass&=seen.size()==2&&seen.count(CancelReset)&&seen.count(ConfirmReset);
    else if(panel.languageOpen)pass&=seen.size()==4&&seen.count(ChooseLanguage)&&seen.count(SelectLanguage+0)&&seen.count(SelectLanguage+1)&&seen.count(SelectLanguage+2);
    else pass&=seen.count(ChooseLanguage)&&seen.count(CloseApp)&&seen.count(TabWeather)&&seen.count(TabTerrain);
    if(!pass)std::printf("LAYOUT FAIL locale=%d scale=%.3f page=%d state=%d\n",langCode,scale,page,state);
    return pass;
}
static bool launchReveal(UiFonts &fonts){
    Panel panel;panel.embeddedFonts=fonts.ready;
    Config cfg;cfg.language=English;
    const int width=DesignW,height=DesignH;
    if(!panel.compose(width,height,cfg))return false;
    GdiFlush();
    vector<U32> ready(panel.dib.data,panel.dib.data+width*height);
    std::vector<int> hits;
    for(auto &r:panel.targets)hits.push_back(r.action);
    auto distance=[&](){
        uint64_t sum=0;
        for(int i=0;i<width*height;i++)sum+=Relief::edge(ready[size_t(i)],panel.dib.data[i]);
        return sum;
    };
    panel.presentEntrance(0.f);const auto start=distance();
    if(!panel.compose(width,height,cfg))return false;
    panel.presentEntrance(.43f);const auto middle=distance();
    if(!panel.compose(width,height,cfg))return false;
    panel.presentEntrance(1.f);const auto end=distance();
    bool actions=hits.size()==panel.targets.size();
    for(size_t i=0;i<hits.size()&&i<panel.targets.size();i++)actions&=hits[i]==panel.targets[i].action;
    std::printf("[QA] Entrance image difference start=%llu mid=%llu final=%llu; controls unchanged=%d\n",
        static_cast<unsigned long long>(start),static_cast<unsigned long long>(middle),static_cast<unsigned long long>(end),actions);
    return start>middle&&middle>0&&end==0&&actions;
}
int main(){
    UiFonts fonts;bool all=fonts.load(GetModuleHandleW(nullptr));int scenarios=0;
    std::printf("[QA] private Open Sans resources loaded: %d\n",all);
    for(int l=English;l<=Kazakh;++l){
        Panel panel;panel.embeddedFonts=fonts.ready;
        for(float s:{.60f,.79f,1.f,1.25f,1.5f,2.f}){
            for(int p=0;p<4;p++)for(int state:{0,1,3,6,8,10}){
                all&=panelOkay(panel,l,p,state,s);++scenarios;
            }
        }
        for(int state:{2,4,5,7,9,11})for(int p=0;p<4;p++){
            all&=panelOkay(panel,l,p,state,1.f);++scenarios;
        }
        std::printf("[QA] locale %s tested\n",l==English?"en":l==Russian?"ru":"kk");std::fflush(stdout);
    }
    std::printf("[QA] GDI label-fit + hitboxes: %d cases: %s\n",scenarios,all?"PASS":"FAIL");
    all&=launchReveal(fonts);
    return all?0:1;
}
