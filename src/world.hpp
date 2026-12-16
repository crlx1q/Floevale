#pragma once
#include "config.hpp"
#include "relief.hpp"
#include <cmath>
#include <cstdint>
#include <vector>
#include <utility>

namespace porosha {
using U32=uint32_t;
using Id=unsigned long long;
using std::vector;
constexpr float pi=3.14159265f;
constexpr Id FloorId=~0ULL, LedgeId=FloorId-1;
inline int iround(float v){return int(v+(v>=0?.5f:-.5f));}
inline float sq(float v){return v*v;}
inline float mix(float a,float b,float t){return a+t*(b-a);}
inline U32 scramble(U32 x){x ^= x>>16;x *= 0x7feb352du;x ^= x>>15;x *= 0x846ca68bu;x ^= x>>16;return x;}

struct Slopes {
    Relief outline;
    vector<float> level;
    int w=0,h=0,step=3,shift=0;
    float dpi=1;
    uint64_t landings=0;

    void rebuild(const Relief &shape,int width,int height,int cell,float s,int offset){
        outline=shape;w=width;h=height;step=cell;dpi=s;shift=offset;
        level.assign(shape.valid()?size_t((width+cell-1)/cell):0,0);
        landings=0;
    }
    bool active()const{return !level.empty();}
    int index(float x)const{return bound(int(x)/step,0,max(0,int(level.size())-1));}
    float at(float x)const{
        return bound((outline.heightAt(x/max(1,w))+shift*.01f)*h,2.f,h-1.f);
    }
    float thickness(float x)const{
        if(!active())return 0;
        const float slot=bound(x/step-.5f,0.f,float(level.size()-1));
        const int a=int(slot),b=min(a+1,int(level.size())-1);
        return mix(level[size_t(a)],level[size_t(b)],slot-a);
    }
    float surface(float x)const{return max(1.f,at(x)-thickness(x));}
    void clear(){std::fill(level.begin(),level.end(),0);landings=0;}

    bool deposit(float prevX,float oldY,float x,float y,float flake,float limit){
        if(!active()||x<0||x>=w||y<=oldY||flake<=0||limit<=0)return false;
        if(std::abs(x-prevX)>.5f*w)prevX=x; // avoid a sweep across the screen on wraparound
        const float foot=max(.54f*dpi,flake*.74f);
        const float begin=oldY+foot-surface(prevX),end=y+foot-surface(x);
        if(end<0 || begin>1.45f*dpi)return false;
        const float u=end>begin?bound(-begin/(end-begin),0.f,1.f):1.f;
        const float touch=bound(mix(prevX,x,u),0.f,float(w-1));
        const float a=at(touch-step),b=at(touch+step);
        const float incline=(b-a)/(2*step);
        // One actual collision adds compact fresh snow to neighbouring bins.
        // Heavy flakes make deeper deposits; steep faces shed some volume downhill.
        constexpr int reach=3;
        const float middle=bound(touch/step-.5f+bound(incline*.30f,-.7f,.7f),0.f,float(level.size()-1));
        const int center=iround(middle);
        const int lo=max(0,center-reach),hi=min(int(level.size())-1,center+reach);
        float weights[2*reach+1],weight=0;
        for(int j=lo;j<=hi;++j){
            const float d=1.f-std::abs(j-middle)/(reach+1.f);
            weight+=(weights[j-lo]=d*d);
        }
        const float packed=dpi*(5.5f+12.5f*bound(flake/dpi,.13f,2.4f))/(1.f+.37f*std::abs(incline));
        for(int j=lo;j<=hi;++j){
            auto &h0=level[size_t(j)];
            const float top=max(0.f,at((j+.5f)*step)-1.4f);
            h0=min(min(limit,top),h0+packed*weights[j-lo]/weight);
        }
        ++landings;
        return true;
    }
    void thaw(float seconds,float melt,float limit){
        // A low setting preserves dust long enough to form a bank; at high
        // settings the same layer visibly recedes. Zero remains no melting.
        const float m=bound(melt*.01f,0.f,1.f),m2=m*m;
        const float ablation=seconds*dpi*(.046f*m2+.34f*m2*m2);
        for(auto &v:level)v=bound(v-ablation,0.f,limit);
        for(int phase=0;phase<2;++phase)for(size_t i=size_t(phase)+1;i<level.size();i+=2){
            const float amount=(level[i-1]-level[i])*.085f;
            level[i-1]-=amount;level[i]+=amount;
        }
    }
    void brush(float x,float y,float radius){
        if(!active())return;
        for(int n=index(x-radius);n<=index(x+radius);n++){
            auto &height=level[size_t(n)];if(height<=0)continue;
            const float cx=(n+.5f)*step,bottom=at(cx);
            const float nearest=bound(y,max(1.f,bottom-height),bottom);
            if(sq(x-cx)+sq(y-nearest)<=radius*radius)height=0;
        }
    }
};
struct Dice {
    U32 n=873655003u;
    U32 next(){n^=n<<13;n^=n>>17;n^=n<<5;return n;}
    float u(){return (next()>>8)*(1.0f/16777216.f);}
    float range(float a,float b){return mix(a,b,u());}
};
struct Particle {
    float x,y,depth,fall,phase,phaseRate,size,side,extraX=0,extraY=0;
    U32 seed;
};
enum Kind { Powder, Clump, Splash, Drop, Bead, Glint };
struct Impulse {
    float x,y,vx,vy,size,age,life;
    Kind kind;
    U32 seed;
    Id owner;
};
struct Shelf {
    Id id=0;
    Box bounds;
    int start=0,end=0,step=3;
    vector<float> height;
    vector<uint8_t> visible;
    vector<uint8_t> bottomVisible;
    float total()const {float sum=0; for(float v:height) sum+=v;return sum;}
    size_t count()const{return height.size();}
    int ix(int x)const {return (x>=start&&x<end)?((x-start)/step):-1;}
    int px(size_t i)const{return min(end-1,start+int(i)*step+step/2);}
    void set(Box b,int width,int stride){
        bounds=b;
        start=max(0,b.x);end=min(width,b.right());step=stride;
        size_t n=size_t(max(0,end-start+step-1)/step);
        height.resize(n,0.f);
        visible.assign(n,1);bottomVisible.assign(n,1);
    }
};
struct Pointer {float x=-10000,y=-10000; bool in=false;};
struct Impact {Shelf *s=nullptr; int bin=-1; float y=0;};
struct World {
    int width=0,height=0,ground=0,stride=3;
    float scale=1,t=0,accum=0,relaxTime=0;
    int activeMode=-1;
    Config cfg;
    Dice rng;
    vector<Particle> particles;
    vector<Impulse> impulse;
    vector<Shelf> shelves;
    vector<WindowInfo> geometry;
    vector<Box> masks;
    Pointer pointer;
    Slopes slopes;
    bool preview=false;
    static constexpr float snowfallIntroSeconds=4.2f;
    float snowfallAge=snowfallIntroSeconds;
    bool warmingSnow()const{return cfg.mode==Snow&&snowfallAge<snowfallIntroSeconds;}
    bool terrainFlake(const Particle &p)const{return cfg.mode==Snow&&slopes.active()&&p.depth<.46f;}
    void contour(const Relief &r){
        if(slopes.outline.line==r.line)return;
        slopes.rebuild(r,width,height,stride,scale,cfg.reliefShift);
    }
    int simulated=0;
    int crossed=0;
    int poured=0;
    int maxImpulses()const{return cfg.quality==0?460:cfg.quality==1?1150:2300;}
    int desired()const{
        const float density=cfg.mode==Snow?415.f:cfg.mode==Rain?305.f:cfg.mode==Leaves?120.f:142.f;
        const float quality=cfg.quality==0?.65f:cfg.quality==1?1.f:1.35f;
        const float area=(float(width)*height)/(1920.f*1080.f*scale*scale);
        int cap=cfg.quality==0?1100:cfg.quality==1?2450:4200;
        return bound(iround(density*quality*area*cfg.intensity*.01f),0,cap);
    }
    explicit World(int w=1280,int h=720,float d=1,U32 seed=557411u):width(w),height(h),ground(h),scale(bound(d,.5f,4.f)){
        rng.n=seed?seed:12345u;
        stride=max(2,iround(3*scale));
        impulse.reserve(2300);
    }
    Shelf *find(Id id){for(auto &s:shelves) if(s.id==id)return &s;return nullptr;}
    float volume()const {float n=0;for(auto&s:shelves)n+=s.total();return n;}
    void clear(){
        for(auto&s:shelves) std::fill(s.height.begin(),s.height.end(),0);
        impulse.clear();slopes.clear();
    }
    void spawn(Particle &p,bool initial){
        p.seed=rng.next();
        p.depth=rng.u();
        const float z=cfg.depth?.36f+.72f*p.depth:.88f;
        p.x=rng.u()*width;
        p.y=initial?rng.u()*height:-rng.range(2,40)*scale;
        p.phase=rng.range(0,2*pi);
        p.phaseRate=rng.range(.65f,1.6f)*(cfg.mode==Leaves?2.3f:cfg.mode==Blossom?1.8f:1.f);
        p.size=scale*rng.range(.82f,1.24f)*z;
        p.fall=scale*(.52f+.60f*z)*rng.range(.73f,1.24f);
        p.side=scale*rng.range(-8,8);
        p.extraX=p.extraY=0;
    }
    void configure(const Config &c,bool smoothSnow=false){
        const bool reset=(activeMode!=c.mode);
        const bool newSurfaces=reset||cfg.ground!=c.ground||cfg.windows!=c.windows||cfg.underBar!=c.underBar||
            cfg.shelf!=c.shelf||cfg.shelfLeft!=c.shelfLeft||cfg.shelfTop!=c.shelfTop||cfg.shelfWidth!=c.shelfWidth;
        bool reseed=reset||cfg.depth!=c.depth;
        cfg=c;cfg.normalize();slopes.shift=cfg.reliefShift;
        if(reset){
            clear();activeMode=cfg.mode;
            snowfallAge=smoothSnow&&cfg.mode==Snow?0.f:snowfallIntroSeconds;
            if(warmingSnow())particles.clear();
        }
        if(warmingSnow()){
            // Reserve once and emit from above the screen. No pre-filled
            // random positions, no allocation on every added flake.
            particles.reserve(size_t(desired()));
            if(particles.size()>size_t(desired()))particles.resize(size_t(desired()));
        }else{
            const size_t old=particles.size();
            particles.resize(size_t(desired()));
            for(size_t i=reseed?0:old;i<particles.size();++i)spawn(particles[i],true);
        }
        if(newSurfaces){auto copy=geometry;sync(copy,ground);}
    }
    void kick(float x,float y,float vx,float vy,float size,Kind kind,float life,Id from=0){
        if(int(impulse.size())<maxImpulses()) impulse.push_back({x,y,vx,vy,size,0,life,kind,rng.next(),from});
    }
    void release(Shelf &s,float fraction,float drag){
        if(fraction<=0) return;
        float bank=0;
        for(size_t i=0;i<s.count();i++){
            float a=s.height[i]*fraction;
            s.height[i]-=a;
            if(a<=.01f || !s.visible[i]) continue;
            bank+=a;
            if(bank<1.7f*scale && i+1<s.count()) continue;
            const float r=bound(std::sqrt(bank*stride/pi),1.f,6.8f*scale);
            kick(float(s.px(i)),s.bounds.y-a*.45f,drag+rng.range(-26,26)*scale,rng.range(-40,16)*scale,r,Clump,6.f,s.id);
            bank=0;
        }
    }
    // Native layer supplies front-to-back geometry only. No title, process or screen pixels.
    void sync(const vector<WindowInfo> &front,int floorY){
        geometry=front;
        floorY=bound(floorY,1,height);ground=floorY;
        vector<Shelf> next;next.reserve(front.size()+1);
        const Box screen{0,0,width,height};
        masks.clear();
        for(auto &item:front) if(!item.rect.clip(screen).empty()) masks.push_back(item.rect.clip(screen));
        auto add=[&](Id id,Box b,size_t above){
            Shelf now;now.id=id;
            auto *old=find(id);
            if(old){
                int dx=b.x-old->bounds.x,dy=b.y-old->bounds.y;
                if(dx || dy){
                    float strength=bound((std::abs(dx)+std::abs(dy))/(28.f*scale),.12f,1.f);
                    release(*old,strength,bound(dx*2.5f,-120.f*scale,120.f*scale));
                }
                if(b.w<old->bounds.w-2*stride && !dx && !dy){
                    for(size_t i=0;i<old->count();++i) if(old->px(i)>=b.right()&&old->height[i]>1)
                        kick(float(old->px(i)),float(b.y),rng.range(-18,18),0,min(old->height[i],4*scale),Clump,5,id);
                }
                now.height=std::move(old->height);old->id=0;
            }
            now.set(b,width,stride);
            for(size_t j=0;j<above && j<front.size();++j){
                Box cover=front[j].rect;
                const bool top=(cover.y<=b.y && cover.bottom()>b.y-1);
                const bool low=(cover.y<=b.bottom() && cover.bottom()>b.bottom()-1);
                if(!top&&!low) continue;
                const int a=max(0,(cover.x-now.start)/stride-1);
                const int z=min(int(now.count()),(cover.right()-now.start)/stride+2);
                for(int k=a;k<z;++k){
                    int x=now.px(size_t(k));if(x<cover.x||x>=cover.right()) continue;
                    if(top) now.visible[size_t(k)]=0;
                    if(low) now.bottomVisible[size_t(k)]=0;
                }
            }
            next.push_back(std::move(now));
        };
        if(cfg.windows){
            for(size_t i=0;i<front.size()&&next.size()<96;++i){
                auto &a=front[i];auto &b=a.rect;
                if(!a.obstacle || !a.id || b.w<12 || b.y<2 || b.y>height || b.x>=width || b.right()<=0) continue;
                add(a.id,b,i);
            }
        }
        if(cfg.shelf){
            const int x=width*cfg.shelfLeft/100;
            const int y=height*cfg.shelfTop/100;
            add(LedgeId,{x,y,max(1,min(width-x,width*cfg.shelfWidth/100)),1},front.size());
        }
        if(cfg.ground||cfg.mode==Rain) add(FloorId,{0,ground,width,1},0);
        for(auto &s:shelves) if(s.id && s.id!=FloorId && (cfg.windows||s.id==LedgeId))release(s,1,0);
        shelves.swap(next);
        // Droplets attached to a moved or closed window fall away.
        for(auto &a:impulse) if(a.kind==Bead){
            auto *s=find(a.owner);
            if(!s||a.x<s->bounds.x || a.x>=s->bounds.right()||a.y<s->bounds.y || a.y>s->bounds.bottom()+6*scale){
                a.kind=Drop;a.age=0;a.life=4;
            }
        }
    }
    Impact collide(float x,float lastY,float y,Id ignore=0,float radius=0){
        Impact hit; hit.y=1e9f;
        if(y+radius<0 || y<lastY || x<0 || x>=width)return hit;
        for(auto &s:shelves){
            if(s.id==ignore||lastY>s.bounds.y+radius+2 || y+radius<s.bounds.y-cfg.drift*scale-1) continue;
            int k=s.ix(int(x));if(k<0||!s.visible[size_t(k)])continue;
            float edge=s.bounds.y-s.height[size_t(k)];
            if(y+radius>=edge&&lastY<=edge+radius+3*scale&&edge<hit.y)hit={&s,k,edge};
        }
        return hit;
    }
    void deposit(Shelf &s,int at,float mass){
        if(at<0 || at>=int(s.count()) || cfg.mode==Rain || mass<=0 || !s.visible[size_t(at)])return;
        float limit=min(float(s.bounds.y-1),cfg.drift*scale*(s.id==FloorId?1.f:.72f));
        if(limit<=0) return;
        float weight=0;
        int reach=mass>4*scale?2:1;
        for(int k=max(0,at-reach);k<=min(int(s.count())-1,at+reach);++k)
            if(s.visible[size_t(k)])weight+=float(1+reach-std::abs(k-at));
        for(int k=max(0,at-reach);k<=min(int(s.count())-1,at+reach);++k){
            if(!s.visible[size_t(k)]) continue;
            auto &h=s.height[size_t(k)];
            h=min(limit,h+mass*float(1+reach-std::abs(k-at))/weight);
        }
        ++poured;
    }
    void relax(float dt){
        const float melt=cfg.melt*.0016f*scale*dt;
        const float cap=cfg.drift*scale;
        if(slopes.active())slopes.thaw(dt,float(cfg.melt),cap*.72f);
        for(auto &s:shelves){
            float maxHeight=min(float(s.bounds.y-1),cap*(s.id==FloorId?1.f:.72f));
            for(auto &h:s.height) h=bound(h-(melt*(.35f+.10f*h/scale)),0.f,maxHeight);
            for(size_t i=1;i<s.count();i++){
                float &a=s.height[i-1], &b=s.height[i];
                float diff=b-a;
                float repose=(cfg.mode==Snow?.30f:.56f)*stride;
                if(std::abs(diff)>repose){
                    float transfer=(diff-std::copysign(repose,diff))*.40f;
                    b-=transfer;a+=transfer;
                }
            }
        }
    }
    void impact(const Impact &hit,float x,float size,float vx){
        ++crossed;
        auto &s=*hit.s;
        if(cfg.mode==Rain){
            int jets=cfg.quality?2:1;
            for(int j=0;j<jets;j++){
                kick(x,hit.y,vx*.12f+rng.range(-40,40)*scale,-rng.range(25,87)*scale,
                    rng.range(.50f,1.35f)*scale,Splash,rng.range(.13f,.37f));
            }
            if(s.id!=FloorId && s.id!=LedgeId && rng.u()<.32f){
                float y0=(rng.u()<.22f && s.bounds.bottom()<height-3 && s.bottomVisible[size_t(hit.bin)])?
                    s.bounds.bottom()-scale:s.bounds.y+scale;
                kick(x,y0,0,rng.range(2,11)*scale,rng.range(1.2f,2.8f)*scale,Bead,rng.range(1.5f,5.5f),s.id);
            }
        }else{
            float volume=cfg.mode==Snow?2.40f:6.8f;
            deposit(s,hit.bin,volume*size);
            if(cfg.mode==Snow && cfg.quality==2 && rng.u()<.14f)
                kick(x,hit.y,vx*.3f,-27*scale,size, Powder,.4f);
        }
    }
    static float distanceSegment(float x,float y,const Pointer &a,const Pointer &b){
        const float dx=b.x-a.x,dy=b.y-a.y, r=(x-a.x)*dx+(y-a.y)*dy;
        const float k=bound(r/max(.001f,dx*dx+dy*dy),0.f,1.f);
        return sq(x-a.x-k*dx)+sq(y-a.y-k*dy);
    }
    void sweep(const Pointer &a,const Pointer &b){
        if(!cfg.sweep||!a.in||!b.in)return;
        const float dx=b.x-a.x,dy=b.y-a.y;
        const float reach=25*scale;
        if(dx*dx+dy*dy<.12f || dx*dx+dy*dy>sq(550*scale))return;
        float v=bound(dx*12,-260*scale,260*scale);
        if(slopes.active()){
            int steps=bound(int(std::sqrt(dx*dx+dy*dy)/reach)+1,1,25);
            for(int j=0;j<=steps;++j)slopes.brush(mix(a.x,b.x,float(j)/steps),mix(a.y,b.y,float(j)/steps),reach);
        }
        for(auto &s:shelves){
            if(s.bounds.y<min(a.y,b.y)-reach || s.bounds.y>max(a.y,b.y)+reach+cfg.drift*scale)continue;
            const int lo=max(0,int((min(a.x,b.x)-reach-s.start)/stride)-1);
            const int hi=min(int(s.count()),int((max(a.x,b.x)+reach-s.start)/stride)+2);
            for(int i=lo;i<hi;++i){
                auto &z=s.height[size_t(i)];if(z<=.05f||!s.visible[size_t(i)]) continue;
                float x=float(s.px(size_t(i))),y=s.bounds.y-z;
                float d=distanceSegment(x,bound(b.y,y,float(s.bounds.y)),a,b);
                if(d>reach*reach) continue;
                float lift=z*(1-d/(reach*reach));
                z-=lift;
                if(lift>.10f)kick(x,y,v*.7f+rng.range(-40,40)*scale,-rng.range(55,135)*scale,
                    bound(std::sqrt(lift*stride*.25f),scale*.7f,5*scale),Clump,4.f,s.id);
            }
        }
        for(auto &p:particles) if(distanceSegment(p.x,p.y,a,b)<sq(reach*1.25f)){
            p.extraX=v*.85f+rng.range(-38,38)*scale;p.extraY=dy<0?max(-150*scale,dy*6):14*scale;
        }
        for(auto &p:impulse) if(p.kind==Bead&&distanceSegment(p.x,p.y,a,b)<sq(reach)){
            p.kind=Drop;p.vx=v;p.vy=-40*scale;p.age=0;p.life=3;
        }
    }

    void step(float dt){
        t+=dt; ++simulated;
        if(t>7200.f) t-=3600.f;
        if(warmingSnow()){
            snowfallAge=min(snowfallIntroSeconds,snowfallAge+dt);
            const float p=snowfallAge/snowfallIntroSeconds;
            const size_t n=size_t(iround(desired()*p*(.34f+.66f*p)));
            while(particles.size()<n){particles.emplace_back();spawn(particles.back(),false);}
        }
        const bool rain=cfg.mode==Rain;
        const float speed=cfg.speed*.01f;
        const float wind=scale*cfg.wind*(rain?3.80f:1.75f);
        const float gust=scale*(std::sin(t*.37f)*7+std::sin(t*.74f+1.8f)*5);
        const float vyBase=rain?818.f:cfg.mode==Snow?68.f:cfg.mode==Leaves?85.f:59.f;
        const float swing=rain?0.f:cfg.mode==Snow?13.f:cfg.mode==Leaves?47.f:36.f;
        const float decay=1.f/(1+dt*4.8f);
        const float sizeScale=cfg.size*.01f;
        for(auto &p:particles){
            float lastX=p.x,lastY=p.y;
            p.phase+=p.phaseRate*dt*speed;
            if(p.phase>2*pi) p.phase-=2*pi;
            float sw=rain?0.f:std::sin(p.phase);
            float vx=(wind+gust)*(.68f+.32f*p.depth)+sw*swing*scale+p.side+p.extraX;
            float vy=(vyBase*p.fall*(rain?1.f:.93f+.10f*sw)+p.extraY)*speed;
            p.x+=vx*dt;p.y+=vy*dt;p.extraX*=decay;p.extraY*=decay;
            if(p.x<-8*scale)p.x+=width+16*scale;
            else if(p.x>=width+8*scale)p.x-=width+16*scale;
            float r=p.size*sizeScale*(rain?.2f:cfg.mode==Snow?1.6f:3.3f);
            if(terrainFlake(p)){
                if(slopes.deposit(lastX,lastY,p.x,p.y,p.size*sizeScale,cfg.drift*scale*.72f)||
                   p.y>slopes.at(p.x)+4*scale)spawn(p,false);
                continue;
            }
            auto hit=collide(p.x,lastY,p.y,0,r);
            if(hit.s && hit.s->id!=FloorId && !rain && cfg.depth && p.depth>.78f && !cfg.behind) hit={};
            if(hit.s){impact(hit,p.x,p.size*sizeScale,vx);spawn(p,false);}
            else if(p.y>height+20*scale)spawn(p,false);
        }
        for(size_t i=0;i<impulse.size();){
            auto &a=impulse[i];
            a.age+=dt;
            float prevY=a.y;
            bool remove=a.age>=a.life;
            if(a.kind==Bead){
                Shelf *s=find(a.owner);
                if(!s){a.kind=Drop;a.age=0;a.life=4;}
                else{
                    float f=std::sin(a.age*3+(a.seed%130));
                    a.vy+=dt*((f>.28f?80:5)*scale-a.vy*1.28f);
                    a.x+=dt*std::sin(a.age*5.f+float(a.seed%32))*scale*1.85f;
                    if(a.y>=s->bounds.bottom()){
                        a.y=float(s->bounds.bottom());
                        a.size+=dt*3*scale;
                        if(a.size>=3.6f*scale || a.age>a.life-.17f){
                            a.kind=Drop;a.age=0;a.life=3;a.vy=8*scale;a.size=1.6f*scale;
                        }
                    }else a.y=min(float(s->bounds.bottom()),a.y+a.vy*dt);
                }
            }
            if(a.kind!=Bead){
                a.x+=a.vx*dt; a.y+=a.vy*dt;
                a.vy+=dt*(a.kind==Glint?65.f:410.f)*scale;
                a.vx+=(wind*.35f-a.vx)*dt*.57f;
                if(a.kind==Clump||a.kind==Drop){
                    auto hit=collide(a.x,prevY,a.y,a.age<.3f?a.owner:0,a.size*.65f);
                    if(hit.s){
                        float x=a.x,z=a.size,y=hit.y;
                        if(a.kind==Clump){
                            deposit(*hit.s,hit.bin,min(8*scale,z*z*1.3f/stride));
                            if(z>1.7f*scale)for(int j=0;j<3;++j)
                                kick(x,y,rng.range(-52,52)*scale,-rng.range(14,57)*scale,rng.range(.6f,1.4f)*scale,Powder,.27f);
                        }else kick(x,y,rng.range(-50,50)*scale,-50*scale,.8f*scale,Splash,.21f);
                        remove=true;
                    }
                }
            }
            if(remove || a.y>height+24*scale || a.x<-100*scale || a.x>=width+100*scale){
                impulse[i]=impulse.back(); impulse.pop_back();
            }else ++i;
        }
        relaxTime+=dt;
        if(relaxTime>=.08f){if(!rain)relax(relaxTime);relaxTime=0;}
    }
    // Fixed substeps, clipped catch-up: no backlog after suspend or dragging the panel.
    void advance(float seconds,Pointer next={}){
        sweep(pointer,next);pointer=next;
        accum+=bound(seconds,0.f,.10f);
        constexpr float quantum=1.f/90;
        while(accum+1e-7f>=quantum){step(quantum);accum-=quantum;}
    }
};
} // namespace porosha
