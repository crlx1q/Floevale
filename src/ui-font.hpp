#pragma once
#include "winbase.hpp"

namespace porosha {
constexpr int FontRegular=110,FontSemibold=111,FontBold=112;

// Windows registers these bytes only for this process. No extraction,
// installation, registry changes or public system-font registration.
struct UiFonts {
    HANDLE handles[3]{};
    bool ready=false;
    UiFonts()=default;
    UiFonts(const UiFonts&)=delete;
    UiFonts& operator=(const UiFonts&)=delete;
    bool load(HINSTANCE module){
        for(int i=0;i<3;++i){
            if(handles[i])continue;
            HRSRC res=FindResourceW(module,MAKEINTRESOURCEW(FontRegular+i),RT_RCDATA);
            if(!res)continue;
            HGLOBAL got=LoadResource(module,res);
            auto *mem=got?LockResource(got):nullptr;
            DWORD fonts=0,sz=SizeofResource(module,res);
            if(mem&&sz)handles[i]=AddFontMemResourceEx(mem,sz,nullptr,&fonts);
        }
        ready=handles[0]&&handles[1]&&handles[2];
        return ready;
    }
    ~UiFonts(){for(auto h:handles)if(h)RemoveFontMemResourceEx(h);}
};
} // namespace porosha
