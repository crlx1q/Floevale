// Synthetic frame test, does not read or capture a desktop.
#include "../src/winbase.hpp"
using namespace porosha;
int main(){
    std::vector<U32> out(1366*768);
    World w(1366,768,1,331);
    Render render;render.attach(1366,768,out.data());
    render.extraMasks.push_back({391,69,584,630});
    Config c;c.fps=15;c.intensity=180;c.size=185;c.speed=150;c.decor=1;
    for(int mode:{3,1,2,3,0}){
        c.mode=mode; w.configure(c);
        for(int i=0;i<32;++i){
            w.advance(1.f/15.f,{});render.draw(w);
            if(i==0||i==31){
               int visible=0,bright=0;for(U32 a:out){if(a)visible++;if(a>>24>128)bright++;}
               std::printf("[QA] Windows draw mode=%d n=%zu visible=%d bright=%d i=%d\n",mode,w.particles.size(),visible,bright,i);std::fflush(stdout);
               if(!visible)return 99;
            }
        }
    }
    return 0;
}
