#pragma once
#include "festival.hpp"

namespace porosha {
struct Render {
    Canvas canvas;
    Atlas atlas;
    Festival festival;
    vector<Box> extraMasks;
    void attach(int w,int h,U32 *bits){canvas.attach(w,h,bits);}
    void landscape(World &w){
        auto &c=canvas;
        bool guide=w.preview&&w.cfg.shelf;
        if(guide){
            int x=w.width*w.cfg.shelfLeft/100;
            int y=w.height*w.cfg.shelfTop/100;
            int end=min(w.width,x+w.width*w.cfg.shelfWidth/100);
            int hop=max(4,iround(w.scale*12));
            for(int i=x;i<end;i+=hop)c.fill(i,y,min(end-i,hop/2),max(1,iround(w.scale*1.7f)),color(0x7fffee,200));
            c.circle(float(x),float(y),4*w.scale,0x7fffee);c.circle(float(end-1),float(y),4*w.scale,0x7fffee);
        }
        bool relief=w.cfg.mode==Snow && w.slopes.active();
        if(relief){
            const auto &s=w.slopes;
            for(int x=0;x<w.width;++x){
                const float depth=s.thickness(float(x)+.5f);
                if(depth<.045f&&!w.preview)continue;
                const float row=s.at(float(x)+.5f);
                if(w.preview&&x%9<5)c.point(x,iround(row),color(0xa8fffa,211));
                if(depth<.045f)continue;
                // Fractional top edge and a subtle contact shadow. White
                // snow is legible on dark photos, its rim on light photos.
                const float top=max(0.f,row-depth);
                const float fringe=min(2.25f,1.12f*w.scale);
                const int first=max(0,int(std::floor(top)));
                const int last=min(w.height,int(std::ceil(row+fringe)));
                c.mark(x,first,x+1,last);
                for(int py=first;py<last;++py){
                    const float snow=bound(min(py+1.f,row)-max(float(py),top),0.f,1.f);
                    const float shadow=bound(min(py+1.f,row+fringe)-max(float(py),row),0.f,1.f);
                    auto &pixel=c.data[size_t(py)*c.w+x];
                    if(shadow>0){
                        const float strength=min(1.f,depth/(.80f*w.scale));
                        pixel=over(pixel,color(0x253949,iround(108*shadow*strength)));
                    }
                    if(snow>0){
                        const float k=bound((row-py-.07f)/max(.9f,depth),0.f,1.f);
                        pixel=over(pixel,color(tint(0x859db1,0xf6fbff,iround(185+71*k)),iround(244*snow)));
                    }
                }
            }
            for(auto&p:w.particles){
                if(!w.terrainFlake(p)||p.x<0||p.x>=w.width||p.y>s.at(p.x))continue;
                c.circle(p.x,p.y,p.size*w.cfg.size*.017f,0xd4f2ff,156);
            }
        }
        if(relief||guide)for(auto b:w.masks)c.mask(b);
    }
    void weather(World &w){
        float m=w.cfg.size*.01f;
        int mode=w.cfg.mode;
        auto &c=canvas;
        for(auto &p:w.particles){
            if(w.terrainFlake(p))continue;
            float r=p.size*m;
            float depth=w.cfg.depth?p.depth:1;
            if(mode==Rain){
                float length=bound(15*r,3.f,47.f*w.scale);
                float vx=w.cfg.wind*3.8f*(.68f+.32f*depth)*w.scale+p.extraX;
                float dx=bound(length*vx/(818*p.fall*max(.3f,.01f*w.cfg.speed)),-length*1.2f,length*1.2f);
                int a=100+int(114*depth);
                c.line(p.x,p.y,p.x-dx,p.y-length,bound(r,.51f,3.4f),0xb8e2ff,a);
                if(depth>.57f&&w.cfg.quality)c.line(p.x,p.y,p.x-dx*.29f,p.y-length*.29f,bound(r,.6f,3.f),0xe3f5ff,214);
            }else if(mode==Snow){
                bool flake=(p.seed%6==0&&w.cfg.quality>0);
                float rad=(flake?4.9f:2.31f)*r;
                if(rad<1.45f)c.circle(p.x,p.y,rad*.74f,0xe7f4ff,113+int(122*depth));
                else atlas.draw(c,mode,p.x,p.y,rad,p.phase*.36f,flake?0:1,134+int(depth*121));
            }else{
                int kind=mode==Blossom?((p.seed%19u==0)?3:int(p.seed%3u)):int(p.seed%4u);
                float rad=r*(mode==Leaves?11.8f:kind==3?10.6f:7.2f);
                float a=p.phase*((p.seed&1)?1.1f:-1.03f)+float(p.seed%17);
                atlas.draw(c,mode,p.x,p.y,rad,a,kind,163+int(93*depth));
            }
        }
    }
    void banks(World &w){
        if(w.cfg.mode==Rain)return;
        auto &c=canvas;
        int mode=w.cfg.mode;
        for(auto &s:w.shelves){
            int floorY=s.bounds.y;
            if(floorY<1||floorY>w.height)continue;
            for(size_t i=0;i<s.count();++i){
                if(!s.visible[i] || s.height[i]<.05f)continue;
                const int a=s.start+int(i)*s.step, end=min(a+s.step,s.end);
                float h0=s.height[i],h1=(i+1<s.count()&&s.visible[i+1]?s.height[i+1]:h0);
                float left=i>0&&s.visible[i-1]?s.height[i-1]:h0;
                int first=max(0,floorY-iround(max(h1,max(h0,left)))-2);
                c.mark(a,first,end,floorY);
                U32 rand=scramble(U32(s.id)^U32(i*31));
                for(int x=a;x<end;++x){
                    float f=(x-a+.5f)/s.step;
                    float h=f<=.5f?mix(left,h0,.5f+f):mix(h0,h1,f-.5f);
                    if(s.id!=FloorId)h=min(h,float(min(x-s.start+1,s.end-x))*1.8f);
                    const int n=min(floorY,int(h)+1);
                    U32 top=mode==Snow?0xf6fdff:mode==Leaves?0xef9935:0xffdded;
                    U32 dark=mode==Snow?0x87b6df:mode==Leaves?0x863920:0xb65d81;
                    for(int j=0;j<n;++j){
                        float covered=h-j;if(covered<=0)break;
                        int opacity=mode==Snow?238:208;
                        int lum=bound(int(108+140*(j+1)/max(1.f,h)+int(rand%17)-8),0,256);
                        if(h-j<1.9f)lum=254;
                        auto &v=c.data[(floorY-1-j)*c.w+x];
                        v=over(v,color(tint(dark,top,lum),int(opacity*min(1.f,covered))));
                    }
                }
                if(mode==Snow){
                    if(h0>1.5f*w.scale&&rand%9==0&&w.cfg.quality){
                        c.circle(float(s.px(i)),floorY-h0-.22f*w.scale,.80f*w.scale,0xffffff,220);
                    }
                    continue;
                }
                if(h0<.66f)continue;
                int layers=bound(1+int(h0/(8*w.scale)),1,w.cfg.quality==0?1:3);
                for(int j=0;j<layers;++j){
                    U32 v=scramble(rand+U32(j));
                    if((i+j)%2!=0 && h0<6)continue;
                    float at=1-j*.34f;
                    int k=int(v%U32(mode==Leaves?4:3));
                    if(w.cfg.melt>0&&j>=1&&v%3==0)k=4;
                    float r=min((mode==Leaves?8.f:5.7f)*w.scale*std::sqrt(w.cfg.size*.01f),h0+2*w.scale);
                    atlas.draw(c,mode,float(s.px(i)),floorY-h0*at,r,(v%15)*.115f-.83f,k,235);
                }
            }
        }
    }
    void trails(World &w){
        auto &c=canvas;
        for(auto&p:w.impulse){
            float r=p.size;
            float life=bound(1.f-p.age/p.life,0.f,1.f);
            if(p.kind==Bead){
                float len=min(24.f*w.scale,p.vy*.36f);
                c.line(p.x,p.y-len,p.x,p.y,r*.78f,0x88bad9,int(91*min(1.f,life*3)));
                c.circle(p.x+.25f*r,p.y+.5f*r,r*1.14f,0x405f83,131);
                c.oval(p.x,p.y,r,r*1.14f,0x95d5ff,126);
                c.circle(p.x-.31f*r,p.y-.42f*r,.43f*r,0xf1fcff,240);
                c.circle(p.x+.38f*r,p.y+.42f*r,.24f*r,0xc5eeff,228);
            }else if(p.kind==Drop || p.kind==Splash){
                if(p.kind==Drop)c.line(p.x,p.y-r*3,p.x,p.y,r,0xb2dcff,190);
                c.circle(p.x,p.y,r,0xd4efff,int(245*std::sqrt(life)));
            }else if(p.kind==Clump && w.cfg.mode!=Snow){
                atlas.draw(c,w.cfg.mode,p.x,p.y,r*2,p.age*6,int(p.seed%3),int(min(1.f,life*2)*255));
            }else{
                c.circle(p.x,p.y,r,0xe0f4ff,int(min(1.f,life*2)*235));
                if(r>2)c.circle(p.x,p.y-r*.36f,r*.7f,0xffffff,212);
            }
        }
    }
    void draw(World &w,const Clock &clock={}){
        canvas.begin();
        landscape(w);festival.paint(canvas,w,clock);
        weather(w);banks(w);trails(w);
        if(w.cfg.behind)for(auto b:w.masks)canvas.mask(b);
        for(auto b:extraMasks) canvas.mask(b);
    }
};
} // namespace porosha
