#pragma once
#include "world.hpp"
#include <array>
#include <unordered_map>

namespace porosha {
// BGRA premultiplied, directly usable in a top-down Win32 layered DIB.
inline U32 color(U32 rgb,int alpha=255){
    alpha=bound(alpha,0,255);
    U32 v=U32(alpha+(alpha>>7));
    return (U32(alpha)<<24)|((((rgb&0xff00ffu)*v)>>8)&0xff00ffu)|((((rgb&0xff00u)*v)>>8)&0xff00u);
}
inline U32 tint(U32 a,U32 b,int k){
    k=bound(k,0,256);
    return ((((a&0xff00ffu)*(256-k)+(b&0xff00ffu)*k)>>8)&0xff00ffu)|
           ((((a&0xff00u)*(256-k)+(b&0xff00u)*k)>>8)&0xff00u);
}
inline U32 over(U32 base,U32 p){
    if(!p) return base;
    if(p>=0xff000000u||!base) return p;
    U32 r=256-(p>>24);
    return p+((((base&0xff00ffu)*r)>>8)&0xff00ffu)
        +(((((base>>8)&0xff00ffu)*r)&0xff00ff00u));
}
inline U32 fade(U32 p,U32 k){
    if(k>=256)return p;
    return ((((p&0xff00ffu)*k)>>8)&0xff00ffu)|((((p>>8)&0xff00ffu)*k)&0xff00ff00u);
}
struct Canvas{
    int w=0,h=0,wide=0;
    U32 *data=nullptr;
    vector<uint8_t> changed;
    int dirtyCount=0;
    static constexpr int tile=32;
    void attach(int width,int height,U32 *bits){
        data=bits;w=width;h=height;wide=(w+tile-1)/tile;
        changed.assign(size_t(wide*((h+tile-1)/tile)),0);
        std::fill(data,data+size_t(w)*h,0u);
    }
    void mark(int l,int t,int r,int b){
        l=max(0,l);t=max(0,t);r=min(w,r);b=min(h,b);
        if(r<=l||b<=t)return;
        for(int yy=t/tile;yy<=(b-1)/tile;++yy){
            auto base=changed.data()+size_t(yy*wide);
            for(int xx=l/tile;xx<=(r-1)/tile;++xx)if(!base[xx]){base[xx]=1;dirtyCount++;}
        }
    }
    void begin(){
        if(!dirtyCount)return;
        int index=0;
        if(dirtyCount>int(changed.size())*3/5){
            std::memset(data,0,size_t(w)*h*4);std::fill(changed.begin(),changed.end(),0);
        }else for(int y=0;y<h;y+=tile){
            for(int x=0;x<w;x+=tile,++index){
                if(!changed[size_t(index)])continue;
                changed[size_t(index)]=0;
                int span=min(w-x,tile);
                for(int v=y;v<min(y+tile,h);++v) std::memset(data+v*w+x,0,size_t(span)*4);
            }
        }
        dirtyCount=0;
    }
    void mask(Box clip){
        auto b=clip.clip({0,0,w,h});
        if(b.empty())return;
        for(int yy=b.y/tile;yy<=(b.bottom()-1)/tile;++yy){
            int y0=max(yy*tile,b.y),y1=min((yy+1)*tile,b.bottom());
            for(int xx=b.x/tile;xx<=(b.right()-1)/tile;++xx) if(changed[size_t(yy*wide+xx)]){
                int a=max(xx*tile,b.x),z=min((xx+1)*tile,b.right());
                for(int y=y0;y<y1;++y)std::memset(data+y*w+a,0,size_t(z-a)*4);
            }
        }
    }
    void point(int x,int y,U32 p){
        if(unsigned(x)>=unsigned(w)||unsigned(y)>=unsigned(h))return;
        mark(x,y,x+1,y+1);
        U32 &r=data[y*w+x];r=over(r,p);
    }
    void fill(int x,int y,int dx,int dy,U32 p){
        int l=max(0,x),r=min(w,x+dx),t=max(0,y),b=min(h,y+dy);
        if(l>=r||t>=b)return;
        mark(l,t,r,b);
        for(;t<b;++t){
            auto r0=data+t*w;
            if(p>=0xff000000u)std::fill(r0+l,r0+r,p);
            else for(int i=l;i<r;++i)r0[i]=over(r0[i],p);
        }
    }
    void circle(float x,float y,float r,U32 rgb,int opacity=255){
        if(r<=0||opacity<=0)return;
        int l=max(0,int(x-r-1)),t=max(0,int(y-r-1)),right=min(w,int(x+r+2)),bottom=min(h,int(y+r+2));
        mark(l,t,right,bottom);
        U32 full=color(rgb,opacity);
        float small=sq(max(0.f,r-.52f)),big=sq(r+.52f);
        for(int j=t;j<bottom;++j){
            float d=sq(j+.5f-y);
            for(int i=l;i<right;++i){
                float d2=d+sq(i+.5f-x);
                if(d2>=big)continue;
                auto &dest=data[j*w+i];
                dest=over(dest,d2<small?full:color(rgb,int(opacity*bound(r+.52f-std::sqrt(d2),0.f,1.f))));
            }
        }
    }
    void oval(float x,float y,float rx,float ry,U32 rgb,int a=255){
        if(rx<=0||ry<=0||a<=0)return;
        int l=max(0,int(x-rx-1)),t=max(0,int(y-ry-1)),r=min(w,int(x+rx+2)),b=min(h,int(y+ry+2));
        mark(l,t,r,b);
        float small=min(rx,ry);
        for(int j=t;j<b;++j)for(int i=l;i<r;++i){
            float d=sq((i+.5f-x)/rx)+sq((j+.5f-y)/ry);
            float f=bound(.5f+(1-std::sqrt(d))*small,0.f,1.f);
            if(f>0){auto &v=data[j*w+i];v=over(v,color(rgb,int(a*f)));}
        }
    }
    void line(float x,float y,float xx,float yy,float width,U32 rgb,int a=255){
        if(width<=0||a<=0)return;
        float dx=xx-x,dy=yy-y,den=max(.00001f,dx*dx+dy*dy);
        float rad=width*.5f+.5f;
        int l=max(0,int(min(x,xx)-rad-1)),t=max(0,int(min(y,yy)-rad-1));
        int r=min(w,int(max(x,xx)+rad+1)),b=min(h,int(max(y,yy)+rad+1));
        mark(l,t,r,b);
        for(int j=t;j<b;++j){
            float fy=j+.5f-y;
            for(int i=l;i<r;++i){
                float fx=i+.5f-x,u=bound((dx*fx+dy*fy)/den,0.f,1.f);
                float d=sq(fx-dx*u)+sq(fy-dy*u);
                if(d>=rad*rad)continue;
                U32 &v=data[j*w+i];v=over(v,color(rgb,int(a*min(1.f,rad-std::sqrt(d)))));
            }
        }
    }
    struct V {float x,y;};
    // Even-odd polygon with four coverage samples per scanline. Shapes are
    // small, generated in code and bounded to the destination's dirty tiles.
    void polygon(const V *pts,size_t count,U32 rgb,int alpha=255){
        if(!pts||count<3||count>32||alpha<1)return;
        float l=pts[0].x,r=l,t=pts[0].y,b=t;
        for(size_t i=0;i<count;i++){
            if(!std::isfinite(pts[i].x)||!std::isfinite(pts[i].y))return;
            l=min(l,pts[i].x);r=max(r,pts[i].x);t=min(t,pts[i].y);b=max(b,pts[i].y);
        }
        const int x0=int(std::floor(bound(l,0.f,float(w)))),x1=int(std::ceil(bound(r,0.f,float(w))));
        const int y0=int(std::floor(bound(t,0.f,float(h)))),y1=int(std::ceil(bound(b,0.f,float(h))));
        if(x0>=x1||y0>=y1)return;
        mark(x0,y0,x1,y1);
        struct Span{float a,z;};
        const U32 solid=color(rgb,alpha);
        for(int y=y0;y<y1;y++){
            std::array<Span,64> spans;
            int used=0,good=0;
            float left=float(x0),right=float(x1);
            for(int dy=0;dy<4;dy++){
                const float line=y+(dy+.5f)*.25f;
                std::array<float,32> join;
                size_t n=0;
                for(size_t i=0,j=count-1;i<count;j=i++){
                    const auto a=pts[i],d=pts[j];
                    if((a.y>line)==(d.y>line))continue;
                    join[n++]=a.x+(d.x-a.x)*(line-a.y)/(d.y-a.y);
                }
                std::sort(join.begin(),join.begin()+n);
                if(n==2){++good;left=max(left,join[0]);right=min(right,join[1]);}
                for(size_t i=0;i+1<n;i+=2)spans[used++]={join[i],join[i+1]};
            }
            if(!used)continue;
            const int from=bound(int(std::ceil(left)),x0,x1),to=bound(int(std::floor(right)),x0,x1);
            U32 *row=data+y*w;
            for(int x=x0;x<x1;x++){
                if(good==4 && x>=from && x<to){
                    if(alpha>=255)std::fill(row+x,row+to,solid);
                    else for(int a=x;a<to;a++)row[a]=over(row[a],solid);
                    x=to-1;
                    continue;
                }
                float a=0.f;
                for(int s=0;s<used;s++)a+=max(0.f,min(x+1.f,spans[s].z)-max(float(x),spans[s].a));
                int q=iround(alpha*min(1.f,a*.25f));
                if(q>0)row[x]=over(row[x],color(rgb,q));
            }
        }
    }
    void sprite(const U32 *src,int size,int x,int y,int alpha){
        if(alpha<=0)return;
        int ox=x-size/2,oy=y-size/2;
        int l=max(0,ox),t=max(0,oy),r=min(w,ox+size),b=min(h,oy+size);
        if(l>=r||t>=b)return;
        mark(l,t,r,b);
        for(int j=t;j<b;++j){
            auto dest=data+j*w;
            auto row=src+(j-oy)*size;
            for(int i=l;i<r;++i){
                U32 v=row[i-ox];
                if(v) dest[i]=over(dest[i],fade(v,unsigned(alpha)));
            }
        }
    }
};
struct Sprite {int side=0;vector<U32> pixels;};
inline void crystal(Canvas &c,float x,float y,float r,float angle,U32 rgb,int a){
    for(int i=0;i<6;++i){
        float q=angle+i*pi/3,dx=std::cos(q),dy=std::sin(q);
        c.line(x,y,x+dx*r,y+dy*r,max(.74f,r*.125f),rgb,a);
        if(r<2.6f) continue;
        for(float sign:{-1.f,1.f}){
            float bx=x+dx*.57f*r,by=y+dy*.57f*r;
            c.line(bx,by,bx+(.20f*dx+.24f*sign*dy)*r,by+(.20f*dy-.24f*sign*dx)*r,max(.57f,r*.093f),rgb,a);
        }
    }
    c.circle(x,y,r*.17f,rgb,a);
}
struct Atlas {
    std::unordered_map<U32,Sprite> map;
    size_t bytes=0;
    static constexpr size_t limit=5*1024*1024;
    static Sprite make(int mode,int radius,int rotation,int style){
        int k=radius*2+4;
        Sprite s;s.side=k;s.pixels.resize(size_t(k)*k);
        Canvas c;c.attach(k,k,s.pixels.data());
        float center=k*.5f, r=float(radius),q=rotation*pi/12.f;
        float cs=std::cos(q),sn=std::sin(q);
        if(mode==Snow){
            c.circle(center+.10f*r,center+.18f*r,r*.86f,0x497499,45);
            if(style==0&&r>=3){
                c.circle(center,center,r,0xc2e2ff,55);
                crystal(c,center,center,r*.91f,q,0xf3fcff,255);
                c.circle(center,center,r*.17f,0xffffff,245);
            }else{
                c.circle(center,center,r*.90f,0xc8e7ff,86);
                c.circle(center,center,r*.65f,0xf5fbff,224);
                c.circle(center-r*.15f,center-r*.14f,r*.38f,0xffffff,246);
            }
        }else if(mode==Blossom&&style==3){
            for(int i=0;i<5;++i){
                float a=q+i*2*pi/5;
                c.circle(center+std::cos(a)*r*.55f,center+std::sin(a)*r*.55f,r*.37f,0xffbdd2,239);
                c.circle(center+std::cos(a)*r*.67f,center+std::sin(a)*r*.67f,r*.23f,0xffedf3,214);
            }
            c.circle(center,center,r*.23f,0xdd6e96,214);
            c.circle(center,center,r*.095f,0xffe480,244);
        }else{
            const U32 leaf[]={0xffb339,0xe76524,0xca3e27,0xb89939,0xab5924};
            U32 base=mode==Leaves?leaf[style%5]:(style==0?0xffaccd:style==1?0xffc6d7:style==4?0xc48a79:0xffdae5);
            U32 rim=mode==Leaves?0xffe180:0xfff7f5;
            U32 dark=mode==Leaves?0x7f280f:0xcb547e;
            const float warp=.64f+.36f*std::cos(2*q+.7f*style);
            for(int j=0;j<k;++j)for(int i=0;i<k;++i){
                float x=i+.5f-center,y=j+.5f-center;
                float u=(x*cs+y*sn)/r, v=(x*sn-y*cs)/(r*warp);
                float curve=v-.115f*(1.f-u*u);
                float shape=0.f;
                if(mode==Leaves){
                    float serration=.033f*std::sin(u*31);
                    float width=.49f*(1-sq((u-.045f)/.91f));
                    if(style%2==0)width+=.17f*std::cos(u*10+.52f)*(1-u*u);
                    shape=(width+serration-std::abs(curve))*warp;
                }else{
                    float width=.56f*std::sqrt(max(0.f,1-sq(u/.93f)))*(.80f+.28f*u);
                    shape=min((width-std::abs(curve))*warp,.9f-u-.17f*std::exp(-sq(curve*10)));
                }
                if(std::abs(u)>.98f || shape<=-.42f/r)continue;
                float exposure=bound(.16f+.36f*u-.40f*curve+(curve>0?-.13f:.19f),-.8f,.90f);
                U32 rgb=tint(base,exposure>0?rim:dark,int(std::abs(exposure)*248));
                if(std::abs(curve)<.045f)rgb=tint(rgb,rim,145);
                c.point(i,j,color(rgb,int(250*bound(shape*r+.5f,0.f,1.f))));
            }
            if(mode==Leaves)c.line(center-.50f*cs*r,center-.50f*sn*r,center-.99f*cs*r,center-.99f*sn*r,max(.68f,r*.057f),0xb2722e,228);
        }
        return s;
    }
    void draw(Canvas &c,int mode,float x,float y,float radius,float angle,int style,int a=256){
        int r=bound(iround(radius),1,44);
        if(r>10)r=(r/2)*2;
        int rot=(iround(angle*12.f/pi)%24+24)%24;
        if(mode==Snow && (r<3||style!=0)){rot=0;style=1;}
        if(mode==Snow)rot%=4;
        U32 id=U32(mode<<24|style<<16|rot<<8|r);
        auto it=map.find(id);
        if(it==map.end()){
            if(bytes>limit){map.clear();bytes=0;}
            auto s=make(mode,r,rot,style);bytes+=s.pixels.size()*4;
            it=map.emplace(id,std::move(s)).first;
        }
        auto &s=it->second;
        c.sprite(s.pixels.data(),s.side,iround(x),iround(y),bound(a,0,256));
    }
};
} // namespace porosha

