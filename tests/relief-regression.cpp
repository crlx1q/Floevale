#ifdef _WIN32
#include "../src/wallpaper.hpp"
#else
#include "../src/render.hpp"
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <numeric>
#include <string>

using namespace porosha;
#define check(x) do{if(!(x)){std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);std::exit(2);}}while(false)
static float shape(float x){
    return .59f+.108f*std::sin(pi*3.2f*x)+.027f*std::sin(pi*9.7f*x+1.4f);
}
static std::vector<U32> landscape(int w,int h,bool light){
    std::vector<U32> pic(size_t(w)*h);
    for(int y=0;y<h;++y)for(int x=0;x<w;++x){
        int haze=iround(250.f*y/h);
        const bool sky=y<h*shape(float(x)/w);
        const U32 rgb=sky?(light?tint(0xcddfe6,0xeef3f4,haze):tint(0x121e31,0x465c76,haze)):
            (light?tint(0xf8faf5,0xdde9ee,haze):tint(0x0f262a,0x141f2c,haze));
        pic[size_t(y)*w+x]=rgb;
    }
    return pic;
}
static void picture(const std::string &file,const vector<U32> &bg,const vector<U32> *layer,int w,int h,int opacity=91){
    FILE *f=std::fopen(file.c_str(),"wb");check(f);
    std::fprintf(f,"P6\n%d %d\n255\n",w,h);
    for(size_t i=0;i<bg.size();++i){
        U32 p=bg[i];
        if(layer)p=over(color(p),fade((*layer)[i],unsigned(opacity*256/100)));
        std::fputc((p>>16)&255,f);std::fputc((p>>8)&255,f);std::fputc(p&255,f);
    }
    std::fclose(f);
}
struct Metrics{double mean=0;int pixels=0,diff=0,cols=0;};
static Metrics layerMeasurements(World &w,Render &r,const vector<U32> &bg){
    std::vector<Particle> hidden;
    hidden.swap(w.particles);
    r.canvas.begin();
    r.landscape(w);
    hidden.swap(w.particles);
    Metrics m;
    m.mean=std::accumulate(w.slopes.level.begin(),w.slopes.level.end(),0.0)/w.slopes.level.size();
    for(int x=0;x<w.width;++x){
        bool visible=false;
        // Restrict to the true terrain band, not the airborne particles or floor.
        int y0=max(0,iround(w.slopes.at(float(x))-w.cfg.drift*w.scale-4));
        int y1=min(w.height,iround(w.slopes.at(float(x))+4));
        for(int y=y0;y<y1;++y){
            const size_t i=size_t(y)*w.width+x;
            const U32 p=r.canvas.data[i];
            if((p>>24)<88)continue;
            ++m.pixels;visible=true;
            U32 composites=over(color(bg[i]),fade(p,unsigned(w.cfg.opacity*256/100)));
            if(Relief::edge(composites,bg[i])>=36)++m.diff;
        }
        if(visible)++m.cols;
    }
    return m;
}
static void stepTo(World &w,int &frames,int seconds){
    while(frames<seconds*30){w.advance(1.f/30);++frames;}
}
static void sample(const std::string &name,const Relief &r,bool light,int density,int w,int h,bool frames){
    check(r.valid());
    const auto bg=landscape(w,h,light);
    std::vector<U32> out(bg.size());
    Render render;render.attach(w,h,out.data());
    Config c;c.mode=Snow;c.intensity=density;c.windows=0;c.ground=0;c.decor=None;
    World world(w,h,1,810131);
    world.configure(c,true);world.contour(r);
    auto zero=layerMeasurements(world,render,bg);
    check(!world.slopes.landings&&!zero.pixels&&!zero.diff&&world.particles.empty());
    if(frames)picture(name+"-before.ppm",bg,&out,w,h);
    int steps=0;
    stepTo(world,steps,20);
    auto first=layerMeasurements(world,render,bg);
    stepTo(world,steps,45);
    auto second=layerMeasurements(world,render,bg);
    check(first.diff>60&&second.diff>first.diff&&second.mean>first.mean+.10);
    if(density>=80)check(second.mean>3.&&second.diff>1000);
    if(density<=12)check(second.mean>.20&&second.diff>130);
    if(frames)picture(name+"-after.ppm",bg,&out,w,h);
    auto preserved=world.slopes.level;world.contour(r);check(world.slopes.level==preserved);
    if(frames){
        // Directly exercise the real brush on top of the bank.
        const int x=w/2;
        const float y=world.slopes.surface(float(x));
        for(int shift=-45;shift<=45;shift+=5){
            Pointer p{float(x+shift),y,true};
            world.sweep({p.x-5.f,p.y,true},p);
        }
        check(world.slopes.thickness(float(x))<.05f);
        world.slopes.level=preserved;
        // Indoor-height windows are still shelves even with wallpaper enabled.
        c.windows=1;world.configure(c,true);world.sync({{21,{25,h/2,3*w/4,h/3}}},h-2);
        stepTo(world,steps,80);
        auto *s=world.find(21);check(s&&s->total()>12.f);
        world.sync({{21,{34,h/2+60,3*w/4,h/3}}},h-2);
        auto *moved=world.find(21);check(moved&&world.impulse.size()>0);
        c.intensity=0;c.melt=100;world.configure(c,true);
        stepTo(world,steps,190);
        auto melted=layerMeasurements(world,render,bg);
        check(melted.mean<.035);
    }
    std::printf("%-24s density=%3d | 20 s %.3f px mean, %5d contrast pixels | 45 s %.3f px mean, %5d contrast pixels, %5.1f%% columns\n",
        name.c_str(),density,first.mean,first.diff,second.mean,second.diff,100.f*second.cols/w);
}
static Relief nativeContour(bool light){
    Relief r;
    auto test=landscape(320,180,light);
    check(r.trace(test.data(),320,180));
    std::vector<float> errors;
    for(int x=1;x<319;x++)errors.push_back(std::abs(r.heightAt(x/319.f)-shape(x/320.f)));
    std::sort(errors.begin(),errors.end());
    const double mean=std::accumulate(errors.begin(),errors.end(),0.0)/errors.size();
    const float p90=errors[errors.size()*9/10];
    std::printf("traced synthetic %s horizon: mean %.3f%% height, p90 %.3f%%, max %.3f%%\n",light?"bright":"dark",mean*100,p90*100,errors.back()*100);
    check(mean<.009&&p90<.019f);
    return r;
}
static void startup(){
    const int w=1920,h=1080;
    Config c;c.mode=Snow;c.intensity=80;c.decor=None;
    World s(w,h,1,117829);s.configure(c,true);
    check(s.particles.empty()&&s.warmingSnow());
    int seen=0,frames=0;
    for(int checkpoint:{6,15,30,60,95,130,150}){
        while(frames<checkpoint){s.advance(1.f/30);++frames;}
        check(int(s.particles.size())>=seen);seen=int(s.particles.size());
        if(checkpoint<=60){
            check(s.warmingSnow()&&seen<s.desired()/2);
            for(auto &p:s.particles)check(p.y<240);
        }
        if(checkpoint>=130)check(!s.warmingSnow()&&seen==s.desired());
        std::printf("snow arrival %.2f s: %d / %d particles\n",frames/30.f,seen,s.desired());
    }
    c.opacity=47;s.configure(c,true);
    check(s.particles.size()==size_t(s.desired())&&!s.warmingSnow());
    for(int mode:{Rain,Leaves,Blossom}){c.mode=mode;s.configure(c,true);check(s.particles.size()==size_t(s.desired())&&!s.warmingSnow());}
    c.mode=Snow;s.configure(c,true);check(s.particles.empty()&&s.warmingSnow());
}
static void soak(){
    const int w=1920,h=1080;
    World s(w,h,1,4077);Config c;c.intensity=80;c.decor=None;c.windows=c.ground=0;
    s.configure(c,true);s.contour(nativeContour(false));
    const auto particles=s.particles.capacity(),height=s.slopes.level.capacity(),line=s.slopes.outline.line.capacity(),impulse=s.impulse.capacity();
    int f=0;
    std::vector<U32> data(size_t(w)*h+2,0x75756c69u);
    Render render;render.attach(w,h,data.data()+1);
    std::vector<double> millis;millis.reserve(240);
    const auto started=std::chrono::steady_clock::now();
    // Every sample checks the same bounded buffers. Rendering in bursts avoids
    // conflating a 15-minute simulation with 15 minutes of wall-clock time.
    for(int j=0;j<180;++j){
        stepTo(s,f,(j+1)*5);
        const auto t1=std::chrono::steady_clock::now();
        render.draw(s,{2,4});const auto t2=std::chrono::steady_clock::now();
        millis.push_back(std::chrono::duration<double,std::milli>(t2-t1).count());
        check(s.particles.capacity()==particles&&s.slopes.level.capacity()==height&&s.slopes.outline.line.capacity()==line&&s.impulse.capacity()==impulse);
        check(render.atlas.bytes<Atlas::limit+120000);
        check(data.front()==0x75756c69u&&data.back()==0x75756c69u);
        for(float m:s.slopes.level)check(std::isfinite(m)&&m>=0&&m<=s.cfg.drift*s.scale*.72f+.005f);
    }
    std::sort(millis.begin(),millis.end());
    double wall=std::chrono::duration<double>(std::chrono::steady_clock::now()-started).count();
    std::printf("15 min simulated / 180 rendered frames, wall %.3fs | render median %.3f ms, p95 %.3f ms | capacities unchanged; landings %llu\n",
        wall,millis[millis.size()/2],millis[millis.size()*95/100],static_cast<unsigned long long>(s.slopes.landings));
}
#ifdef _WIN32
static Relief loadWic(const std::string &name,int w,int h){
    FILE *f=std::fopen(name.c_str(),"rb");check(f);
    check(std::fseek(f,0,SEEK_END)==0);
    const long len=std::ftell(f);
    check(len>=24&&len<=24*1024*1024);
    check(std::fseek(f,0,SEEK_SET)==0);
    std::vector<BYTE> data(size_t(len),0);
    check(std::fread(data.data(),1,data.size(),f)==data.size());std::fclose(f);
    Relief r;check(decodeWallpaper(data.data(),data.size(),w,h,r));
    check(r.line.size()==320);
    std::vector<float> errors;
    for(int x=6;x<314;x++)errors.push_back(std::abs(r.heightAt(x/319.f)-shape(x/320.f)));
    std::sort(errors.begin(),errors.end());
    const double mean=std::accumulate(errors.begin(),errors.end(),0.0)/errors.size();
    std::printf("WIC %s: mean contour error %.3f%%, p90 %.3f%%\n",name.c_str(),mean*100,errors[errors.size()*9/10]*100);
    check(mean<.013&&errors[errors.size()*9/10]<.023f);
    return r;
}
#endif
int main(int argc,char **argv){
    if(argc>1&&std::strcmp(argv[1],"fixtures")==0){
        picture("ridge-dark.ppm",landscape(640,360,false),nullptr,640,360);
        picture("ridge-light.ppm",landscape(640,360,true),nullptr,640,360);
        return 0;
    }
#ifdef _WIN32
    if(argc>1&&std::strcmp(argv[1],"wic")==0){
        for(const char* ext:{"bmp","png","jpg"})for(bool light:{false,true}){
            auto n=std::string(light?"ridge-light":"ridge-dark")+"."+ext;
            const auto r=loadWic(n,960,540);
            sample(n,r,light,80,960,540,false);
            sample(n,r,light,12,960,540,false);
        }
        std::puts("PASS: BMP, PNG and JPEG decoding, read contour and retained visible deposits on both backgrounds.");
        return 0;
    }
#endif
    const bool make=argc>1&&std::strcmp(argv[1],"pictures")==0;
    for(bool light:{false,true})for(int density:{80,12}){
        auto n=std::string(light?"bright":"dark")+"-"+std::to_string(density);
        sample(n,nativeContour(light),light,density,1920,1080,make);
    }
    startup();
    if(!(argc>1&&std::strcmp(argv[1],"quick")==0))soak();
    std::puts("PASS: bounded visible accumulation, cold start, legacy weather, and redraw retention.");
    return 0;
}
