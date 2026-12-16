#include "../src/render.hpp"
#include "../src/i18n.hpp"
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <string>
#include <limits>
using namespace porosha;
static int groups=0;
#define check(test) do{if(!(test)){std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#test); std::exit(2);}}while(false)
void ok(const char *s){++groups;std::printf("PASS %2d | %s\n",groups,s);}
static void valid(World &w){
    check(int(w.impulse.size())<=w.maxImpulses());
    check(int(w.particles.size())==w.desired());
    for(auto &a:w.particles)check(std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.phase));
    for(auto &a:w.impulse)check(std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.age));
    for(auto &s:w.shelves)for(auto h:s.height)check(std::isfinite(h)&&h>=0&&h<=w.scale*w.cfg.drift+.02f);
}
static void picture(Render &r,int mode,const char *suffix=""){
    auto &c=r.canvas;
    std::string name="build/scene"+std::to_string(mode)+suffix+".ppm";
    auto f=std::fopen(name.c_str(),"wb");check(f!=nullptr);
    std::fprintf(f,"P6\n%d %d\n255\n",c.w,c.h);
    for(int y=0;y<c.h;y++)for(int x=0;x<c.w;x++){
        U32 base=tint(0x12243c,0x325680,y*180/c.h);
        if(Box{400,225,446,250}.has(x,y))base=y<258?0x496682:0x2a3e59;
        if(Box{90,158,368,210}.has(x,y))base=y<193?0x506b89:0x263b53;
        U32 v=over(color(base),c.data[y*c.w+x]);
        std::fputc((v>>16)&255,f);std::fputc((v>>8)&255,f);std::fputc(v&255,f);
    }
    std::fclose(f);
}
void units(){
    Config c;c.wind=-87;c.display=2;c.mode=Leaves;c.language=Kazakh;
    auto saved=c.encode();check(Config::decode(saved).encode()==saved);
    ok("INI round trip including UTF-8 comments, signed wind and language");
    bool recognized=false;
    auto old=Config::decode("[Weather]\r\nspeed=156\r\nwindows=0\r\nledge_top=63\r\nrelief_offset=-3\r\n",&recognized);
    check(recognized&&old.language==-1&&old.speed==156&&old.windows==0&&old.shelfTop==63&&old.reliefShift==-3);
    auto migrated=old;migrated.language=Russian;
    check(Config::decode(migrated.encode()).language==Russian);
    for(unsigned i=0;i<static_cast<unsigned>(T::Count);++i){
        for(int l=English;l<=Kazakh;++l){
            auto k=static_cast<T>(i);check(*tr(l,k)!=L'\0');
        }
    }
    check(std::wstring(modeTitle(English,Blossom))==L"Blossom"&&std::wstring(modeTitle(Kazakh,Rain))==L"Жаңбыр");
    ok("Legacy settings and complete English, Russian and Kazakh string table");
    bool parsed=true;
    auto bad=Config::decode("fps=3000\nwind=1g\nopacity=-8\nmode=89\nquality=4\nintensity=999999999\nsize=1234567890\nfoo=3\n",&parsed);
    check(parsed && bad.fps==30&&bad.wind==10&&bad.opacity==5&&bad.mode==3&&bad.intensity==200&&bad.size==100);
    Config::decode(std::string(16385,'?'),&parsed);check(!parsed);
    Config::decode(std::string("wind=34\0mode=3",14),&parsed);check(!parsed);
    ok("Malformed, oversized and partial settings are bounded");
    c=Config{};check(c.season(12,1)==NewYear&&c.season(1,8)==NewYear&&c.season(1,9)==None&&c.season(10,30)==Halloween);
    Clock k{12,31,23,59,52};check(k.countdown()==8);k.hour=8;check(k.countdown()==0);
    check(c.frameRate(60,true)==20);c.eco=0;c.fps=0;check(c.frameRate(240,false)==165);c.fps=24;check(c.frameRate(60,false)==24);
    ok("Season boundaries, countdown and refresh/battery strategy");
    c=Config{};c.decor=None;c.melt=0;
    World w(960,540);w.configure(c); w.sync({{11,{169,95,230,201}},{22,{72,190,420,158}}},504);
    auto a=w.find(11),b=w.find(22),bot=w.find(FloorId);
    check(a&&b&&bot&&bot->bounds.y==504);
    check(!b->visible[size_t(b->ix(250))]&&b->visible[size_t(b->ix(134))]);
    check(w.collide(250,82,212).s==a&&w.collide(250,141,226).s==nullptr);
    check(w.collide(134,158,201).s==b&&w.collide(777,490,525).s==bot);
    ok("Only visible shelf portions collide, nearest edge wins");
    w.deposit(*a,a->ix(250),9);w.deposit(*b,b->ix(250),200);
    check(b->total()==0&&std::abs(a->total()-9)<.01f);
    auto before=a->total();w.relax(.1f);check(std::abs(a->total()-before)<.001f);
    ok("Mass conserved during smoothing, no deposit behind occluder");
    for(int i=0;i<60;i++)w.deposit(*a,a->ix(250),12);
    check(*std::max_element(a->height.begin(),a->height.end())<=c.drift);
    w.sync({{11,{216,107,230,201}},{22,{72,190,420,158}}},504);
    check(!w.impulse.empty()&&w.find(11)->total()==0);
    ok("Bounded drift releases clumps on window drag");
    a=w.find(11);w.deposit(*a,a->ix(252),22);size_t n0=w.impulse.size();
    w.sync({},504);check(!w.find(11)&&w.impulse.size()>n0);
    ok("Closing or minimizing a window releases its snow");
    w.clear();bot=w.find(FloorId);w.deposit(*bot,bot->ix(400),55);
    w.sweep({376,495,true},{430,495,true});check(w.volume()<43 && !w.impulse.empty());
    w.clear();check(!w.volume()&&w.impulse.empty());
    ok("Cursor stroke and clear");
    w.deposit(*bot,bot->ix(300),18);before=w.volume();w.cfg.melt=75;
    for(int i=0;i<100;i++)w.relax(.12f);
    check(w.volume()<before);
    ok("Melting reduces grounded mass");
    w.cfg.melt=0;w.clear();
    for(int i=0;i<900;i++)w.advance(1.f/60);
    check(w.volume()>0&&w.poured>0);valid(w);
    ok("Natural snowfall and accumulation");
    c.mode=Rain;w.configure(c);w.sync({{40,{20,125,910,205}}},504);
    bool bead=false,splash=false;for(int i=0;i<360;i++){
        w.advance(1.f/60);for(auto &p:w.impulse){bead|=p.kind==Bead;splash|=p.kind==Splash;}
    }
    check(bead&&splash&&w.volume()==0);valid(w);
    ok("Rain beads, splashes and no snow banks");
    c.mode=Blossom;w.configure(c);check(w.impulse.empty());w.advance(100.f);
    int steps=w.simulated;w.advance(2.f);check(w.simulated-steps<=10);
    ok("No backlog after suspend; switching weather clears transients");
    World left(800,450,1,86),right(800,450,1,86);
    left.configure(c);right.configure(c);
    for(int i=0;i<150;i++)left.advance(1.f/15);
    for(int i=0;i<600;i++)right.advance(1.f/60);
    check(std::abs(left.simulated-right.simulated)<=1&&std::abs(left.volume()-right.volume())<10);
    ok("Fixed-step consistency at 15 and 60 FPS");
    w.sync({{10,{-320,100,590,220}},{20,{881,95,510,80}},{30,{1230,-20,180,90}}},540);
    check(w.find(10)->start==0&&w.find(10)->end==270&&w.find(20)->end==960&&!w.find(30));
    ok("Negative and positive monitor offsets clip correctly");
    Config cc;cc.intensity=200;cc.quality=2;
    World v(8000,4000,1);v.configure(cc);check(v.particles.size()<=4200);
    cc.quality=0;v.configure(cc);check(v.particles.size()<=1100);
    ok("Hard particle caps on large desktops and economy mode");
    std::vector<U32> bpx(101*55+2,0xabcdu);Canvas canvas;canvas.attach(101,55,bpx.data()+1);
    canvas.circle(0,0,14,0xffaaff);canvas.line(-4,60,115,4,3,0xffffff);
    canvas.fill(90,51,30,20,color(0xbadf00));canvas.begin();
    for(size_t i=1;i+1<bpx.size();++i){check(!bpx[i]);}check(bpx.front()==0xabcdu&&bpx.back()==0xabcdu);
    ok("Dirty tiles, clipping and guards on non-multiple-of-32 surfaces");
    for(int alpha=0;alpha<=255;++alpha)for(int beta=0;beta<=255;++beta){
        U32 p=over(color(0x8cecfa,alpha),color(0xfffaf4,beta));
        check((p>>24)>=(p&255)&&(p>>24)>=((p>>8)&255)&&(p>>24)>=((p>>16)&255));
    }
    ok("Premultiplied alpha invariants on all 65,536 alpha combinations");
    c=Config{};c.behind=1;c.decor=None;
    World cover(640,360);cover.configure(c);cover.sync({{10,{0,0,640,360}}},360);
    std::vector<U32> px(640*360);Render r;r.attach(640,360,px.data());cover.advance(.05f);r.draw(cover);
    for(auto value:px)check(!value);
    ok("Behind-window masking hides every covered pixel");
    {
        const int x=107,y=69;
        std::vector<U32> field(size_t(x)*y+2,0x150e3fae);
        Canvas sample;sample.attach(x,y,field.data()+1);
        Canvas::V icon[]={{-25,45},{20,-7},{41,40},{71,20},{135,85},{30,66}};
        sample.polygon(icon,sizeof(icon)/sizeof(*icon),0xf3e5d7,211);
        check(field[0]==0x150e3fae&&field.back()==0x150e3fae);
        int solid=0,partial=0;
        for(auto p=field.begin()+1;p<field.end()-1;p++){
            auto pixel=*p,a=(pixel>>24)&255;
            if(a==211)solid++;
            else if(a)partial++;
            check(((pixel>>16)&255)<=a&&((pixel>>8)&255)<=a&&(pixel&255)<=a);
        }
        check(solid>500&&partial>40);
        sample.begin();check(std::count(field.begin()+1,field.end()-1,0)==x*y);
        check(field[0]==0x150e3fae&&field.back()==0x150e3fae);
        ok("Subpixel procedural polygons, premultiplied edges and clipping");
    }
    cover.sync({},360);c.snowmen=1;cover.configure(c);cover.t=0;
    for(int ii=0;ii<120;++ii){
        float x=cover.width*.73f+std::sin(cover.t*.29f)*min(cover.width*.14f,138.f*1.08f);
        cover.advance(1.f/60,{x,315,true});r.draw(cover);
    }
    check(r.festival.hits>0);
    ok("Local hover-based snowball hit and response");
    Relief shape;
    std::vector<U32> hill(320*180);
    for(int x=0;x<320;++x)for(int y=0;y<180;++y){
        int border=iround(86+std::sin(x*.042f)*21);
        hill[size_t(y*320+x)]=y<border?0x94b6df:0x192936;
    }
    check(shape.trace(hill.data(),320,180));
    for(int x=2;x<316;++x)check(std::abs(shape.heightAt(x/319.f)*180-(86+std::sin(x*.042f)*21))<2.1f);
    ok("Ridge contour recovered from a synthetic landscape to within 2.1 samples");
    Relief blank;
    std::fill(hill.begin(),hill.end(),0x679ab1);check(!blank.trace(hill.data(),320,180));
    check(!blank.trace(nullptr,320,180)&&!blank.trace(hill.data(),0,0));
    ok("Blank, untrusted and missing terrain inputs fail closed");
    Config hills;hills.mode=Snow;hills.melt=0;hills.quality=2;
    World scene(800,450,1,44);scene.configure(hills);scene.contour(shape);
    check(scene.slopes.active()&&scene.slopes.outline.line.size()==320);
    for(int i=0;i<450;++i)scene.advance(.05f);
    float amount=0;for(auto &v:scene.slopes.level)amount+=v;
    check(amount>2);
    scene.clear();for(auto &v:scene.slopes.level)check(v==0);
    scene.contour(blank);check(!scene.slopes.active());
    ok("Optional local ridge captures snow, clears and detaches");
    Config mine;mine.windows=0;mine.shelf=1;mine.shelfLeft=50;mine.shelfTop=50;mine.shelfWidth=45;
    scene.configure(mine);scene.sync({{13,{500,115,100,200}}},440);
    auto *shelf=scene.find(LedgeId);check(shelf&&shelf->bounds.x==400&&shelf->bounds.y==225);
    check(scene.collide(416,201,237).s==shelf && !scene.collide(550,200,250).s);
    mine.shelfWidth=80;mine.normalize();check(mine.shelfLeft==20);
    mine.shelf=0;scene.configure(mine);check(!scene.find(LedgeId));
    ok("Manual shelf bounds, occlusion and independence from native windows");

}
void stress(){
    Dice d;
    for(int k=0;k<5;++k){
        int w=267+k*67,h=149+k*55;
        World world(w,h,.75f+k*.55f);
        std::vector<U32> out(size_t(w)*h+2,0x36eb123u);
        Render r;r.attach(w,h,out.data()+1);
        for(int it=0;it<540;++it){
            if(it%39==0){
                Config c;c.mode=int(d.next()%4);c.intensity=200;c.size=int(40+d.next()%186);c.drift=int(6+d.next()%95);
                c.speed=210;c.wind=int(d.next()%201)-100;c.quality=int(d.next()%3);
                c.decor=int(d.next()%4);c.behind=int(d.next()%2);c.ground=int(d.next()%2);
                c.snowmen=1;c.melt=int(d.next()%101);world.configure(c);
            }
            if(it%7==0){
                vector<WindowInfo> frames;
                for(unsigned j=1;j<12;j++)frames.push_back({j,{int(d.next()%(w*3))-w,int(d.next()%(h*2))-50,int(d.next()%500+30),120}});
                world.sync(frames,h-20);
            }
            world.advance(1.f/24,{d.u()*w,d.u()*h,true});r.draw(world,{12,31,23,59,58});
            valid(world);
            check(out.front()==0x36eb123u&&out.back()==0x36eb123u);
        }
    }
    ok("2,700 randomized scene frames, varying DPI, windows, modes and cursor");
}
void bench(bool write){
    for(int mode=0;mode<4;++mode){
        Config c;c.mode=mode;c.melt=8;c.decor=NewYear;
        World w(960,540);w.configure(c);w.sync({{10,{90,158,368,210}},{20,{400,225,446,250}}},534);
        for(int i=0;i<1800;i++)w.advance(1.f/30);
        std::vector<U32> pixels(size_t(w.width)*w.height);
        Render r;r.attach(w.width,w.height,pixels.data());r.draw(w,{12,16});
        size_t lit=0;
        for(auto p:pixels)lit+=bool(p);
        check(lit>190);
        if(write)picture(r,mode);
        std::printf("mode=%d particles=%zu collisions=%d visible_pixels=%zu\n",mode,w.particles.size(),w.crossed,lit);
        if(mode==0){c.decor=Halloween;w.configure(c);r.draw(w);if(write)picture(r,mode,"-halloween");}
    }
    ok("Rendered non-empty scenes in all four modes");
    for(int mode=0;mode<4;++mode){
        Config c;c.mode=mode;c.decor=NewYear;
        World w(1920,1080);w.configure(c);w.sync({{11,{400,312,822,513}},{12,{923,230,488,725}},{13,{32,438,421,352}}},1032);
        for(int i=0;i<1200;i++)w.advance(1.f/30);
        Render r;std::vector<U32> px(size_t(w.width)*w.height);r.attach(w.width,w.height,px.data());
        constexpr int frames=240;
        vector<double> ms;
        for(int i=0;i<frames+30;++i){
            auto then=std::chrono::steady_clock::now();
            w.advance(1.f/30);r.draw(w,{12,16});
            auto end=std::chrono::steady_clock::now();
            if(i>=30)ms.push_back(std::chrono::duration<double,std::milli>(end-then).count());
        }
        std::sort(ms.begin(),ms.end());
        std::printf("1080p mode=%d N=%zu cpu_median=%.3f ms cpu_p95=%.3f ms cached_sprites=%zu B\n",mode,w.particles.size(),ms[frames/2],ms[frames*95/100],r.atlas.bytes);
    }
}
int main(int argc,char**argv){
    bool quick=argc>1&&std::string(argv[1])=="quick";
    units();stress();if(!quick)bench(argc>1&&std::string(argv[1])=="pictures");
    std::printf("PASS %d groups\n",groups);
}

