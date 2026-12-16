#include "../src/pixels.hpp"
#include <cstdio>
using namespace porosha;
static void u16(FILE*f,unsigned v){std::fputc(v&255,f);std::fputc((v>>8)&255,f);}
static void u32(FILE*f,unsigned v){u16(f,v);u16(f,v>>16);}
int main(){
    auto f=std::fopen("src/Floevale.ico","wb"); if(!f)return 1;
    const int sizes[]={16,20,24,32,40,48,64,96,128,256};
    u16(f,0);u16(f,1);u16(f,10);
    unsigned at=6+10*16;
    for(int n:sizes){
        unsigned count=40+4*n*n+((n+31)/32)*4*n;
        std::fputc(n&255,f);std::fputc(n&255,f);u16(f,0);u16(f,1);u16(f,32);u32(f,count);u32(f,at);at+=count;
    }
    for(int n:sizes){
        u32(f,40);u32(f,n);u32(f,n*2);u16(f,1);u16(f,32);u32(f,0);u32(f,n*n*4);for(int i=0;i<4;i++)u32(f,0);
        vector<U32> px(n*n);Canvas c;c.attach(n,n,px.data());float r=n*.5f;
        for(int y=0;y<n;++y)for(int x=0;x<n;++x){
            float a=max(0.f,std::abs(x+.5f-r)-.29f*n),b=max(0.f,std::abs(y+.5f-r)-.29f*n);
            float edge=.194f*n-std::sqrt(a*a+b*b);
            c.point(x,y,color(tint(0x323232,0x111111,iround(230.f*(x+y)/(n*2))),int(255*bound(edge+.5f,0.f,1.f))));
        }
        auto visual=[&](float v,int row){return r+(-.114f*std::sin(v*pi)+.086f*(v-.5f)+row*.145f)*n;};
        for(int row=0;row<3;row++)for(int i=0;i<25;i++){
            float v=i/25.f,s=(i+1)/25.f,len=(.68f-row*.062f)*n;
            c.line(r+(v-.5f)*len,visual(v,row),r+(s-.5f)*len,visual(s,row),(.071f-row*.006f)*n,0xf6f6f6);
        }
        c.line(r+.146f*n,r-.415f*n,r+.146f*n,r-.233f*n,max(.65f,.041f*n),0xf6f6f6);
        c.line(r+.057f*n,r-.324f*n,r+.235f*n,r-.324f*n,max(.65f,.041f*n),0xf6f6f6);
        for(int y=n-1;y>=0;--y)for(int x=0;x<n;++x){
            U32 p=px[size_t(y*n+x)],a=p>>24;
            if(a && a<255)p=(a<<24)|((((p>>16)&255)*255/a)<<16)|((((p>>8)&255)*255/a)<<8)|((p&255)*255/a);
            u32(f,p);
        }
        for(int i=0;i<n*((n+31)/32);++i)u32(f,0);
    }
    std::fclose(f);
}

