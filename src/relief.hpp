#pragma once
#include "config.hpp"
#include <cmath>
#include <cstdint>
#include <vector>

namespace porosha {
// One dominant horizontal edge, using a minimum-cost path. This is a visual
// heuristic, not an ML depth estimate. Only normalized heights are retained.
struct Relief {
    std::vector<float> line;
    bool valid() const {return line.size()>1;}
    void reset(){line.clear();}
    static int edge(uint32_t a,uint32_t b){
        return std::abs(int((a>>16)&255)-int((b>>16)&255))
             +std::abs(int((a>>8)&255)-int((b>>8)&255))
             +std::abs(int(a&255)-int(b&255));
    }
    bool trace(const uint32_t* px,int w,int h){
        line.clear();
        if(!px||w<24||h<20||w>768||h>512)return false;
        int lo=std::max(3,h/9),hi=std::min(h-4,h*9/10);
        std::vector<float> prev(size_t(h),0),next(size_t(h),0);
        std::vector<int8_t> from(size_t(w)*h);
        float strength=0;
        auto contrast=[&](int x,int y){
            auto p=px+y*w+x;
            return std::min(400.,.0+double(edge(p[-w],p[0]))*.64+edge(p[-3*w],p[2*w])*.36);
        };
        for(int x=0;x<w;x++){
            for(int y=lo;y<=hi;y++){
                float best=-1e9f;int by=y;
                for(int yy=std::max(lo,y-3);yy<=std::min(hi,y+3);yy++){
                    float move=float(yy-y);
                    float v=prev[size_t(yy)]-3.25f*std::abs(move)-2.15f*move*move;
                    if(v>best){best=v;by=yy;}
                }
                from[size_t(y*w+x)]=int8_t(by-y);
                // Compress the contrast reward so a pale but continuous
                // ridge is not replaced by a nearly flat, low-cost path.
                const float signal=float(contrast(x,y));
                next[size_t(y)]=best+signal*.55f+std::sqrt(signal)*6.f-std::abs(y-h*.51f)*.021f;
            }
            next.swap(prev);
        }
        int y=int(std::max_element(prev.begin()+lo,prev.begin()+hi+1)-prev.begin());
        line.resize(size_t(w));
        for(int x=w-1;x>=0;x--){
            strength+=float(contrast(x,y));
            line[size_t(x)]=float(y)/h;
            y+=from[size_t(y*w+x)];
        }
        if(strength/w<12.f){line.clear();return false;}
        auto old=line;
        for(int x=1;x<w-1;x++)line[size_t(x)]=old[size_t(x-1)]*.17f+old[size_t(x)]*.66f+old[size_t(x+1)]*.17f;
        return true;
    }
    float heightAt(float x)const{
        if(!valid())return 1;
        float z=bound(x,0.f,1.f)*(line.size()-1);
        int i=std::min(int(z),int(line.size())-2);
        return line[size_t(i)]+(line[size_t(i+1)]-line[size_t(i)])*(z-i);
    }
};
} // namespace porosha
