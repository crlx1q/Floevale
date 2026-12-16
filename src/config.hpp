#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>

namespace porosha {
using std::min;
using std::max;
template<class T> constexpr T bound(T v,T lo,T hi){ return min(hi,max(lo,v)); }
enum Mode { Snow, Rain, Leaves, Blossom };
enum Season { Calendar, None, NewYear, Halloween };
struct Config {
    int mode=Snow, intensity=80, opacity=91, size=100, wind=10, speed=100, melt=22, drift=36;
    int ground=1, windows=1, sweep=1, behind=0, underBar=0, depth=1;
    int fullscreen=0, eco=1, quality=1, fps=30, display=0, decor=Calendar, snowmen=0;
    int language=-1;
    int shelf=0,shelfLeft=18,shelfTop=64,shelfWidth=40,reliefShift=0;
    int season(int month,int day) const {
        if(mode!=Snow) return None;
        if(decor!=Calendar) return decor;
        if(month==12 || (month==1 && day<=8)) return NewYear;
        if(month==10 && day>=30) return Halloween;
        return None;
    }
    int frameRate(int refresh, bool battery) const {
        int n = fps ? fps : bound(refresh,24,165);
        if(eco && battery) n=min(n,20);
        return n;
    }
    struct Field { const char *name; int Config::*ptr; int lo,hi; };
    static constexpr Field fields[] = {
        {"mode",&Config::mode,Snow,Blossom}, {"intensity",&Config::intensity,0,200},
        {"opacity",&Config::opacity,5,100}, {"size",&Config::size,40,225},
        {"wind",&Config::wind,-100,100}, {"speed",&Config::speed,30,210},
        {"melt",&Config::melt,0,100}, {"drift",&Config::drift,6,100},
        {"ground",&Config::ground,0,1}, {"windows",&Config::windows,0,1},
        {"sweep",&Config::sweep,0,1}, {"behind",&Config::behind,0,1},
        {"under_taskbar",&Config::underBar,0,1}, {"depth",&Config::depth,0,1},
        {"over_fullscreen",&Config::fullscreen,0,1}, {"battery_saver",&Config::eco,0,1},
        {"quality",&Config::quality,0,2}, {"fps",&Config::fps,0,165},
        {"display",&Config::display,0,64}, {"decor",&Config::decor,Calendar,Halloween},
        {"snowmen",&Config::snowmen,0,1}, {"language",&Config::language,-1,2},
        {"ledge",&Config::shelf,0,1},{"ledge_left",&Config::shelfLeft,0,94},
        {"ledge_top",&Config::shelfTop,5,95},{"ledge_width",&Config::shelfWidth,6,100},
        {"relief_offset",&Config::reliefShift,-25,25}
    };
    static constexpr int rates[]={15,24,30,45,60,0};
    void normalize(){
        if(language< -1||language>2)language=-1;
        for(auto &f:fields) this->*f.ptr=bound(this->*f.ptr,f.lo,f.hi);
        bool allowed=false;for(int n:rates) allowed|=(n==fps);
        if(!allowed) fps=30;
        shelfLeft=min(shelfLeft,100-shelfWidth);
    }
    std::string encode() const {
        std::string out="; Floevale portable | UTF-8 | v2\r\n[Weather]\r\n";
        for(auto &f:fields){
            char line[80]; std::snprintf(line,sizeof(line),"%s=%d\r\n",f.name,this->*f.ptr);
            out+=line;
        }
        return out;
    }
    static std::string_view trim(std::string_view x){
        while(!x.empty() && (x.front()==' '||x.front()=='\t'||x.front()=='\r')) x.remove_prefix(1);
        while(!x.empty() && (x.back()==' '||x.back()=='\t'||x.back()=='\r')) x.remove_suffix(1);
        return x;
    }
    static Config decode(std::string_view text,bool *ok=nullptr){
        Config c;
        if(ok) *ok=false;
        if(text.size()>16384 || text.find('\0')!=std::string_view::npos) return c;
        if(text.substr(0,3)=="\xef\xbb\xbf") text.remove_prefix(3);
        while(!text.empty()){
            auto end=text.find('\n'); auto row=trim(text.substr(0,end));
            text.remove_prefix(end==text.npos?text.size():end+1);
            if(row.empty()||row[0]==';'||row[0]=='['||row[0]=='#') continue;
            auto sep=row.find('='); if(sep==row.npos) continue;
            auto key=trim(row.substr(0,sep)), value=trim(row.substr(sep+1));
            if(value.empty()||value.size()>9) continue;
            int sign=1, n=0;
            if(value.front()=='-'){sign=-1;value.remove_prefix(1);}
            bool valid=!value.empty();
            for(char ch:value){if(ch<'0'||ch>'9'){valid=false;break;} n=n*10+(ch-'0');}
            if(!valid) continue;
            for(auto &f:fields) if(key==f.name){
                c.*f.ptr=n*sign;if(ok) *ok=true;break;
            }
        }
        c.normalize();
        return c;
    }
};
struct Box {
    int x=0,y=0,w=0,h=0;
    int right()const{return x+w;} int bottom()const{return y+h;}
    bool has(int a,int b)const{return x<=a && a<right() && y<=b && b<bottom();}
    Box clip(Box r) const {
        const int l=max(x,r.x), t=max(y,r.y);
        return {l,t,max(0,min(right(),r.right())-l),max(0,min(bottom(),r.bottom())-t)};
    }
    bool empty() const {return w<=0||h<=0;}
};
struct WindowInfo { unsigned long long id; Box rect; bool obstacle=true; };
struct Clock {
    int month=2,day=1,hour=12,minute=0,second=0;
    int countdown() const {
        if(month==12&&day==31&&hour==23&&minute==59&&second>=50) return 60-second;
        return 0;
    }
};
} // namespace porosha

