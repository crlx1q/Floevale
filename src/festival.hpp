#pragma once
#include "pixels.hpp"
#include <initializer_list>

namespace porosha {
// Original procedural festival objects. Matte evergreen, porcelain and paper.
// The same soft rim light and simple facets are used for all seasonal pieces.
struct Festival {
    float lastTime=-1,hover=0,flight=-1,hitAt=-99;
    float targetX=0,targetY=0,startX=0,startY=0,sway=0;
    int selected=-1,hitIndex=-1,hits=0;
    bool overFriend=false;
    using V=Canvas::V;
    static void shape(Canvas &c,float x,float y,float u,U32 tone,std::initializer_list<V> points,int a=255){
        std::array<V,32> r;
        if(points.size()>r.size())return;
        size_t i=0;for(auto p:points)r[i++]={x+u*p.x,y+u*p.y};
        c.polygon(r.data(),i,tone,a);
    }
    static void shadow(Canvas &c,float x,float y,float rx,float ry){
        c.oval(x,y,rx,ry,0x101419,41);
        c.oval(x,y+.1f*ry,rx*.74f,ry*.66f,0x121820,44);
    }
    static void glint(Canvas& c,float x,float y,float u,U32 col,int a=255){
        shape(c,x,y,u,col,{{0,-1},{.23f,-.25f},{1,0},{.23f,.22f},{0,1},{-.21f,.22f},{-1,0},{-.21f,-.25f}},a);
    }
    bool hitTest(float x,float y,const World &w)const{
        for(auto &b:w.masks)if(b.has(iround(x),iround(y)))return false;
        return true;
    }
    static void ceramic(Canvas &c,float x,float y,float rx,float ry){
        c.oval(x,y,rx,ry,0x9aadb1);
        c.oval(x-.064f*rx,y-.092f*ry,.934f*rx,.922f*ry,0xe3e9e4);
        c.oval(x-.25f*rx,y-.31f*ry,.63f*rx,.55f*ry,0xf6f6ec);
        c.oval(x-.32f*rx,y-.44f*ry,.40f*rx,.24f*ry,0xffffff,170);
    }
    static void snowman(Canvas& c,float x,float y,float s,float dir,int i,bool nearby,float progress){
        const U32 coal=0x33373a,scarf=i==0?0xa75b49:0x506c6a, light=i==0?0xc9785d:0x76918b;
        shadow(c,x,y-1*s,19*s,3.3f*s);
        auto stick=[&](float sign,float to){
            c.line(x+sign*9*s,y-16*s,x+sign*to*s,y-(nearby&&sign>0?28.f:24.f)*s,2.15f*s,0x65544c);
            c.line(x+sign*(to-3)*s,y-(nearby&&sign>0?26.f:22.f)*s,x+sign*to*s,y-(nearby&&sign>0?31.f:27.f)*s,1.2f*s,0x6b594e);
        };
        stick(-1,21);stick(1,20);
        ceramic(c,x,y-12.3f*s,15.2f*s,13.3f*s);
        ceramic(c,x+.75f*dir*s,y-31.4f*s,11.35f*s,10.9f*s);
        const float tail=dir*(nearby?1.12f:1.f);
        shape(c,x,y,s,scarf,{{3*tail,-25},{8*tail,-24},{13*tail,-15},{11*tail,-11},{6*tail,-16}});
        c.line(x-9.8f*s,y-23.5f*s,x+9.8f*s,y-25*s,4.5f*s,scarf);
        c.line(x-8.8f*s,y-24.3f*s,x+9*s,y-25.7f*s,1.8f*s,light);
        c.oval(x+.9f*dir*s,y-40.5f*s,11.9f*s,2.6f*s,0x282f32);
        if(i==0){
            shape(c,x,y,s,0x343b40,{{-7.2f,-41},{-6.2f,-51},{6.2f,-51},{8.2f,-40.8f}});
            c.line(x-6.6f*s,y-42.5f*s,x+7.5f*s,y-42.5f*s,2.3f*s,0x82624f);
            c.line(x-5.6f*s,y-49.5f*s,x-6.2f*s,y-43.8f*s,1.1f*s,0x5e6665);
        }else{
            c.oval(x+.45f*s,y-43.5f*s,8.35f*s,6.2f*s,0x475f5b);
            c.line(x-7.1f*s,y-41.4f*s,x+7.3f*s,y-41.6f*s,2.5f*s,0x6b8982);
        }
        for(float dx:{-4.4f,3.5f})c.circle(x+(dx+dir*.9f)*s,y-33.3f*s,1.18f*s,coal);
        shape(c,x,y,s,0xb96b43,{{-.45f,-31},{dir*7.45f,-28.9f},{-.45f,-28}});
        c.circle(x+.55f*s,y-17.2f*s,1.2f*s,0x656d65);
        c.circle(x+.55f*s,y-10.6f*s,1.08f*s,0x656d65);
        if(nearby&&progress>0.f){
            int ticks=bound(iround(18.f*progress/.73f),0,18);
            for(int j=0;j<ticks;j++){
                const float a=j*2*pi/18-pi/2;
                c.circle(x+std::cos(a)*29*s,y-(25+std::sin(a)*28)*s,1.0f*s,0xe4dac3,210);
            }
        }
    }
    void friends(Canvas &c,World &w,float dt){
        float u=w.scale,t=w.t;
        int focus=-1;
        for(int i=0;i<2;++i){
            float s=u*(i==0?1.08f:.74f);
            float x=w.width*(i==0?.73f:.39f)+std::sin(t*.29f+1.7f*i)*min(w.width*.14f,138.f*s);
            float y=w.ground-(i==0?17.f:32.f)*s-std::abs(std::sin(t*3.4f+i))*2.6f*s;
            if(i==selected&&flight>=0&&flight<.52f){targetX=x;targetY=y-24*s;}
            if(i==hitIndex&&t-hitAt<.52f)y+=8*s*std::sin((t-hitAt)*6);
            float dir=std::cos(t*.29f+1.7f*i)>0?1.f:-1.f;
            bool nearby=w.pointer.in&&sq(w.pointer.x-x)+sq(w.pointer.y-(y-24*s))<sq(33*s)&&hitTest(w.pointer.x,w.pointer.y,w);
            if(nearby)focus=i;
            snowman(c,x,y,s,dir,i,nearby,flight<0?hover:0);
        }
        overFriend=focus>=0;
        if(flight<0){
            if(focus<0||focus!=selected)hover=0;
            selected=focus;
            if(focus>=0&&(t-hitAt>2.6f||hitAt<0)){
                hover+=dt;
                if(hover>.73f){
                    startX=w.width*.54f;startY=w.ground+8*u;
                    targetX=w.pointer.x;targetY=w.pointer.y;flight=0;hover=0;
                }
            }
        }else{
            float old=flight;flight+=dt;
            if(old<.52f&&flight>=.52f){hitIndex=selected;hitAt=t;hits++;}
            if(flight<.52f||(flight>.83f&&flight<1.52f)){
                float k=flight<.52f?flight/.52f:1-(flight-.83f)/.69f;
                float x=mix(startX,targetX,k),y=mix(startY,targetY,k)-std::sin(pi*k)*115*u;
                float r=mix(13.f,4.f,k)*u;
                ceramic(c,x,y,r,r);
            }
            if(flight>=.52f&&flight<.85f){
                float f=(flight-.52f)*3;
                for(int j=0;j<7;++j){
                    float a=j*2*pi/7;
                    c.circle(targetX+std::cos(a)*f*28*u,targetY+std::sin(a)*f*28*u,(1-f)*2.55f*u,0xf4f0df,int(223*(1-f)));
                }
            }
            if(flight>1.54f)flight=-1;
        }
    }
    static void digit(Canvas &c,int n,float x,float y,float r){
        constexpr int mask[]={63,6,91,79,102,109,125,7,127,111};
        constexpr int pts[][4]={{0,0,1,0},{1,0,1,1},{1,1,1,2},{1,2,0,2},{0,1,0,2},{0,0,0,1},{0,1,1,1}};
        for(int i=0;i<7;++i)if(mask[n]&(1<<i)){
            auto a=pts[i];c.line(x+a[0]*r,y+a[1]*r,x+a[2]*r,y+a[3]*r,1.25f*r/6.f,0xf4e7c5);
        }
    }
    static void fireworks(Canvas &c,const World &w,const Clock &clock){
        const bool midnight=(clock.month==1&&clock.day==1&&!clock.hour&&!clock.minute&&clock.second<30);
        const float period=midnight?1.45f:clock.month==12&&clock.day>=29?5.2f:11.f;
        const float cycle=std::fmod(w.t,period);
        if(cycle>1.55f)return;
        U32 seed=scramble(U32(w.t/period)+182u);
        float x=w.width*(.26f+.55f*float(seed%100)/100.f),y=w.height*(.13f+.25f*((seed>>8)%100)/100.f);
        float u=w.scale;
        const U32 tone=(seed&1)?0xe5c993:0xd3e3df;
        if(cycle<.42f){
            float k=cycle/.42f;
            c.line(x,y+160*u*(1-k),x,y+160*u*(1-k)+9*u,1.25f*u,tone,145);
        }else{
            float f=(cycle-.42f)/1.13f,opacity=1-f;
            for(int i=0;i<14;i++){
                float a=(i+.37f)*2*pi/14,r=(48+float(scramble(seed+U32(i))%38))*u;
                float dx=std::cos(a)*r,dy=std::sin(a)*r,p=f*(2-f);
                float x1=x+dx*p,y1=y+dy*p+31*u*f*f,tail=(.11f*(1-f)+.035f);
                c.line(x1-dx*tail,y1-dy*tail,x1,y1,1.4f*u,tone,int(opacity*190));
                c.circle(x1,y1,1.7f*u,tone,int(opacity*232));
            }
        }
    }
    static void gift(Canvas& c,float x,float y,float u,int i,float lifted){
        constexpr U32 paper[]={0x9e6556,0x6c8373,0xc0ac80}, face[]={0x835348,0x526a5d,0xa08a61};
        constexpr U32 shade[]={0x66483e,0x3f554a,0x7b6a4d}, ribbon[]={0xe3d1a9,0xe3d7b5,0xf3e5c8};
        shadow(c,x+2*u,y,14*u,2.8f*u);
        shape(c,x,y,u,face[i],{{-13,-16},{4,-16},{4,0},{-13,-2}});
        shape(c,x,y,u,shade[i],{{4,-16},{12,-20},{12,-4},{4,0}});
        shape(c,x,y,u,ribbon[i],{{-7,-16},{-3,-16},{-3,-.8f},{-7,-1.3f}});
        float h=y-lifted*u;
        shape(c,x,h,u,paper[i],{{-14,-20},{-6,-25},{13,-22},{4,-17}});
        shape(c,x,h,u,face[i],{{-14,-20},{4,-17},{4,-13},{-14,-16}});
        shape(c,x,h,u,shade[i],{{4,-17},{13,-22},{13,-18},{4,-13}});
        shape(c,x,h,u,ribbon[i],{{-8,-19.2f},{.1f,-24.2f},{4.1f,-23.55f},{-4,-18.5f},{-4,-14.3f},{-8,-15.0f}});
        c.line(x-13*u,h-20*u,x+4*u,h-17*u,.9f*u,0xffead1,66);
        c.oval(x-3*u,h-24.5f*u,3.4f*u,1.35f*u,ribbon[i]);
        c.oval(x+1.8f*u,h-25.3f*u,3.15f*u,1.2f*u,ribbon[i]);
        if(lifted>1)glint(c,x+.2f*u,h-30*u,(2.5f+lifted*.1f)*u,0xf9e9b7,229);
    }
    static void tier(Canvas&c,float x,float y,float width,float height,float bend,int i){
        constexpr U32 green[]={0x284940,0x31574b,0x3b6557,0x4d7666};
        constexpr U32 lit[]={0x3c5c4c,0x4c6b58,0x567965,0x6b8e76};
        const float w=width,h=height;
        shape(c,x,y,1,green[i],{{-w,-.02f*h},{-.87f*w,-.24f*h},{-.57f*w,-.52f*h},{bend,-h},
            {.51f*w,-.52f*h},{.83f*w,-.19f*h},{w,-.03f*h},{.54f*w,.053f*h},{.02f*w,.08f*h},{-.56f*w,.057f*h}});
        shape(c,x,y,1,lit[i],{{-w,-.02f*h},{-.87f*w,-.24f*h},{-.57f*w,-.52f*h},{bend,-h},
            {.07f*w,-.35f*h},{.02f*w,.08f*h},{-.56f*w,.057f*h}},196);
        shape(c,x,y,1,0xd6e3d9,{{bend,-h},{-.57f*w,-.52f*h},{-.87f*w,-.24f*h},{-.63f*w,-.28f*h},
            {-.37f*w,-.43f*h},{-.16f*w,-.42f*h},{.11f*w,-.54f*h},{.42f*w,-.39f*h},{.72f*w,-.34f*h},{.51f*w,-.52f*h}},236);
        c.line(x-.78f*w,y-.025f*h,x-.38f*w,y+.02f*h,max(.65f,w*.016f),0xa1b9a4,134);
    }
    void tree(Canvas &c,const World &w,const Clock &clock,float dt){
        const float u=min(w.scale,min(w.height/365.f,w.width/400.f)),t=w.t;
        float x=114*u,y=w.ground-8*u;
        float desired=0;
        if(w.pointer.in&&std::abs(w.pointer.x-x)<78*u&&w.pointer.y>y-167*u)desired=(x-w.pointer.x)*.12f;
        sway+=(desired-sway)*min(1.f,6*dt);
        shadow(c,x,y,65*u,4.6f*u);
        shape(c,x,y,u,0x635347,{{-8,0},{-5,-42},{7,-42},{9,0}});
        shape(c,x,y,u,0x937e65,{{-8,0},{-5,-42},{0,-42},{-1,0}});
        constexpr float widths[]={60.f,47.f,34.5f,22.f}, rises[]={23.f,57.f,88.f,113.f}, hs[]={80.f,69.f,57.f,52.f};
        for(int i=0;i<4;++i){
            float movement=(sway+.95f*std::sin(t*1.3f+.8f*i))*(.15f+.23f*i);
            tier(c,x+movement,y-rises[i]*u,widths[i]*u,hs[i]*u,movement*.51f,i);
        }
        float top=x+sway*.94f;
        c.circle(top,y-169*u,9*u,0xf0d69b,37);
        glint(c,top,y-169*u,7.1f*u,0xffe6b2);
        constexpr V ornaments[]={{-33,-34},{38,-28},{-24,-67},{23,-59},{-15,-96},{17,-90},{-.5f,-122}};
        for(size_t i=0;i<sizeof(ornaments)/sizeof(*ornaments);i++){
            float xx=x+ornaments[i].x*u+sway*(.16f+i*.08f),yy=y+ornaments[i].y*u;
            U32 tone=i%3==1?0xb77e64:0xe5c88c;
            c.circle(xx,yy,2.73f*u,tone,217+iround(28*std::sin(t*.94f+i*1.2f)));
            c.circle(xx-.50f*u,yy-.80f*u,.93f*u,0xffecd2,196);
        }
        constexpr float positions[]={-29,8,40}, sizes[]={.80f,.68f,1.02f};
        for(int j=0;j<3;++j){
            float xx=x+positions[j]*u,s=u*sizes[j];
            bool nearby=w.pointer.in&&sq(w.pointer.x-xx)+sq(w.pointer.y-(y-12*u))<sq(17*u);
            gift(c,xx,y+1.2f*u,s,j,nearby?6.f+1.2f*std::sin(t*5):0);
        }
        int n=clock.countdown();
        if(n){
            const float mid=y-77*u;
            c.oval(top,mid,13.5f*u,12*u,0x233e38,246);
            if(n==10)digit(c,1,top-8.5f*u,mid-6.7f*u,6.7f*u);
            digit(c,n%10,top+(n==10?1.9f:-3.3f)*u,mid-6.7f*u,6.7f*u);
        }
    }
    static void pumpkins(Canvas &c,const World &w){
        float u=w.scale;
        for(int i=0;i<3;++i){
            float s=(i==1?1.16f:.80f)*u,x=(42+i*44)*u,y=w.ground-13*s;
            shadow(c,x,y+10*s,18*s,3*s);
            c.line(x-.5f*s,y-9*s,x+3*s,y-17*s,3.1f*s,0x656044);
            c.oval(x,y,17*s,11.4f*s,0x965536);
            c.oval(x-5.8f*s,y-.95f*s,10.7f*s,10.8f*s,0xb56a42);
            c.oval(x+.75f*s,y-1.05f*s,9.3f*s,10.55f*s,0xc38353);
            if(i==1){
                shape(c,x,y,s,0x432d27,{{-8,-2},{-4,-6},{-1,-2}});
                shape(c,x,y,s,0x432d27,{{1,-2},{4,-6},{8,-2}});
                c.line(x-5.5f*s,y+3*s,x,y+5*s,2.2f*s,0x5d3a2a);
                c.line(x,y+5*s,x+5.5f*s,y+3*s,2.2f*s,0x5d3a2a);
                for(int k:{-1,1})c.circle(x+k*4*s,y-2.4f*s,.88f*s,0xf1c986);
            }
        }
        float y=w.ground-(60+4.5f*std::sin(w.t*1.7f))*u,x=(82+12.f*std::sin(w.t*.9f))*u;
        shadow(c,x,w.ground-4*u,13*u,2.5f*u);
        c.oval(x,y-5*u,11*u,12.5f*u,0xd9ded4,226);
        shape(c,x,y,u,0xd9ded4,{{-11,-5},{-10,4},{-12,14},{-7,14},{-4,11},{0,15},
            {4,11},{9,14},{12,12},{10,1},{11,-5}},226);
        c.oval(x-2*u,y-9*u,6.1f*u,5.9f*u,0xf4f1df,141);
        for(int s:{-1,1})c.oval(x+s*3.4f*u,y-3.8f*u,1.35f*u,2.1f*u,0x41454a);
    }
    void paint(Canvas &c,World &w,Clock clock){
        float dt=lastTime<0?0:bound(w.t-lastTime,0.f,.13f);
        lastTime=w.t;
        int season=w.cfg.season(clock.month,clock.day);
        if(w.cfg.mode!=Snow||(!w.cfg.snowmen&&season==None)){
            hover=0;flight=-1;selected=-1;overFriend=false;
            return;
        }
        if(season==NewYear){tree(c,w,clock,dt);fireworks(c,w,clock);}
        if(season==Halloween)pumpkins(c,w);
        if(w.cfg.snowmen)friends(c,w,dt);
        else{hover=0;flight=-1;selected=-1;overFriend=false;}
        for(auto b:w.masks)c.mask(b);
    }
};
} // namespace porosha
