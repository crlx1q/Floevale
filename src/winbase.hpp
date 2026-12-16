#pragma once
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <wtsapi32.h>
#include <cwchar>
#include <memory>
#include <array>
#include <new>
#include <cstdlib>
#include "render.hpp"
#include "i18n.hpp"

namespace porosha {
using std::wstring;
using std::to_wstring;
constexpr wchar_t AppClass[]=L"Floevale.Settings.Main.v2";
constexpr wchar_t LegacyAppClass[]=L"Porosha.Settings.Main.v1";
constexpr wchar_t OverlayClass[]=L"Floevale.Decorative.Layer.v2";
constexpr UINT MsgShow=WM_APP+101,MsgIcon=WM_APP+102;
constexpr UINT_PTR TiSave=103, TiScreen=104, TiHover=105, TiEntrance=106;
constexpr int IconId=101;
inline Box box(RECT r){return {int(r.left),int(r.top),int(r.right-r.left),int(r.bottom-r.top)};}
inline Box screenRect(HWND hwnd){
    RECT r{};
    if(FAILED(DwmGetWindowAttribute(hwnd,DWMWA_EXTENDED_FRAME_BOUNDS,&r,sizeof r)) || r.right<=r.left){
        if(!GetWindowRect(hwnd,&r))return {};
    }
    return box(r);
}
inline double timestamp(){
    static LARGE_INTEGER freq=[](){LARGE_INTEGER f{};QueryPerformanceFrequency(&f);return f;}();
    LARGE_INTEGER t;QueryPerformanceCounter(&t);return double(t.QuadPart)/double(freq.QuadPart);
}
inline bool covers(Box a,Box b){return a.x<=b.x+1&&a.y<=b.y+1&&a.right()>=b.right()-1&&a.bottom()>=b.bottom()-1;}
inline Clock localClock(){SYSTEMTIME st;GetLocalTime(&st);return {st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond};}
inline bool battery(){SYSTEM_POWER_STATUS s{};return GetSystemPowerStatus(&s)&&s.ACLineStatus==0;}
inline int defaultLanguage(){
    auto p=PRIMARYLANGID(GetUserDefaultUILanguage());
    return p==LANG_RUSSIAN?Russian:p==LANG_KAZAK?Kazakh:English;
}
inline wstring fileNextToExe(const wchar_t* name){
    wchar_t path[32768];DWORD count=GetModuleFileNameW(nullptr,path,32768);
    if(!count || count>=32768)return {};
    wstring d(path,count);
    auto slash=d.find_last_of(L"\\/");
    if(slash==d.npos)return {};
    d.resize(slash+1);
    if(d.size()>220 && d.rfind(L"\\\\?\\",0)!=0){
        d=d.rfind(L"\\\\",0)==0?L"\\\\?\\UNC\\"+d.substr(2):L"\\\\?\\"+d;
    }
    return d+name;
}
struct SettingsFile {
    wstring path=fileNextToExe(ININame);
    bool writable=true,damaged=false,known=false,dirty=false;
    bool imported=false,legacyInvalid=false;
    enum State { Missing, Okay, Denied, Malformed };
    static State read(const wstring &path,Config &out,bool &readonly){
        if(path.empty())return Denied;
        DWORD attrs=GetFileAttributesW(path.c_str());
        if(attrs==INVALID_FILE_ATTRIBUTES)return GetLastError()==ERROR_FILE_NOT_FOUND?Missing:Denied;
        if(attrs&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT))return Denied;
        readonly=(attrs&FILE_ATTRIBUTE_READONLY)!=0;
        HANDLE h=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,
            FILE_FLAG_OPEN_REPARSE_POINT|FILE_FLAG_SEQUENTIAL_SCAN,nullptr);
        if(h==INVALID_HANDLE_VALUE)return Denied;
        BY_HANDLE_FILE_INFORMATION info{};
        bool good=GetFileInformationByHandle(h,&info)!=FALSE &&
            !(info.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT));
        if(!good||info.nFileSizeHigh||info.nFileSizeLow>16384){CloseHandle(h);return good?Malformed:Denied;}
        std::array<char,16385> a{};DWORD got=0;
        good=ReadFile(h,a.data(),DWORD(a.size()),&got,nullptr)!=FALSE;
        CloseHandle(h);
        if(!good)return Denied;
        bool valid=false;
        out=Config::decode(std::string_view(a.data(),got),&valid);
        return valid?Okay:Malformed;
    }
    Config load(){
        Config c;bool readonly=false;
        const int ui=defaultLanguage();
        const State now=read(path,c,readonly);
        known=now!=Missing;
        damaged=now==Malformed;writable=!readonly&&now!=Denied&&now!=Malformed;
        if(now==Missing){
            // The sibling legacy file is opened read-only. Never renamed or
            // rewritten, even when it has the read-only attribute.
            bool legacyReadonly=false;
            const State old=read(fileNextToExe(LegacyINI),c,legacyReadonly);
            imported=old==Okay;legacyInvalid=old==Denied||old==Malformed;
        }
        if(c.language<0)c.language=ui;
        return c;
    }
    bool save(const Config &c){
        dirty=false;
        if(path.empty()||damaged)return writable=false;
        DWORD attrs=GetFileAttributesW(path.c_str());
        if(attrs!=INVALID_FILE_ATTRIBUTES&&(attrs&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_READONLY|FILE_ATTRIBUTE_REPARSE_POINT)))
            return writable=false;
        wstring temp=path+L"."+to_wstring(GetCurrentProcessId())+L"."+to_wstring(GetTickCount64())+L".tmp";
        auto data=c.encode();
        HANDLE f=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        if(f==INVALID_HANDLE_VALUE)return writable=false;
        DWORD written=0;
        bool ok=WriteFile(f,data.data(),DWORD(data.size()),&written,nullptr)&&written==data.size();
        if(ok)ok=FlushFileBuffers(f);
        CloseHandle(f);
        if(ok)ok=MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
        if(!ok)DeleteFileW(temp.c_str());else known=true;
        return writable=ok;
    }
};
struct Dib {
    HDC dc=nullptr;HBITMAP bitmap=nullptr;HGDIOBJ prev=nullptr;U32 *data=nullptr;int width=0,height=0;
    Dib()=default;Dib(const Dib&)=delete;Dib&operator=(const Dib&)=delete;
    void destroy(){
        if(dc&&prev) SelectObject(dc,prev);
        if(bitmap)DeleteObject(bitmap);
        if(dc)DeleteDC(dc);
        dc=nullptr;bitmap=nullptr;prev=nullptr;data=nullptr;width=height=0;
    }
    ~Dib(){destroy();}
    bool create(int w,int h){
        if(w==width&&h==height&&dc&&data)return true;
        destroy();
        if(w<1||h<1||w>16384||h>16384||int64_t(w)*h>64000000)return false;
        dc=CreateCompatibleDC(nullptr);if(!dc)return false;
        BITMAPINFO bmi{};
        bmi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bmi.bmiHeader.biWidth=w;bmi.bmiHeader.biHeight=-h;
        bmi.bmiHeader.biPlanes=1;bmi.bmiHeader.biBitCount=32;bmi.bmiHeader.biCompression=BI_RGB;
        void *ptr=nullptr;
        bitmap=CreateDIBSection(dc,&bmi,DIB_RGB_COLORS,&ptr,nullptr,0);
        if(!bitmap||!ptr){destroy();return false;}
        prev=SelectObject(dc,bitmap);
        if(!prev||prev==HGDI_ERROR){destroy();return false;}
        data=static_cast<U32*>(ptr);width=w;height=h;
        return true;
    }
};
struct Screen {
    HMONITOR handle{};
    Box rect,work;
    int ordinal=0,hz=60;
    bool primary=false;
    wstring device;
    wstring label(int language)const{
        return wstring(tr(language,T::Display))+L" "+to_wstring(ordinal)+L"  ·  "+to_wstring(rect.w)+L" × "+to_wstring(rect.h)+
            (primary?wstring(L"  ·  ")+tr(language,T::Primary):L"");
    }
};
inline BOOL CALLBACK monitorCallback(HMONITOR mon,HDC,LPRECT,LPARAM param){
    MONITORINFOEXW info{};info.cbSize=sizeof(info);
    if(!GetMonitorInfoW(mon,&info))return TRUE;
    Screen s;s.handle=mon;s.rect=box(info.rcMonitor);s.work=box(info.rcWork);
    s.device=info.szDevice;s.primary=(info.dwFlags&MONITORINFOF_PRIMARY)!=0;
    DEVMODEW dm{};dm.dmSize=sizeof(dm);
    if(EnumDisplaySettingsW(info.szDevice,ENUM_CURRENT_SETTINGS,&dm)&&dm.dmDisplayFrequency>=24)
        s.hz=bound(int(dm.dmDisplayFrequency),24,165);
    reinterpret_cast<vector<Screen>*>(param)->push_back(std::move(s));
    return TRUE;
}
inline vector<Screen> getScreens(){
    vector<Screen> list;
    EnumDisplayMonitors(nullptr,nullptr,monitorCallback,reinterpret_cast<LPARAM>(&list));
    std::sort(list.begin(),list.end(),[](auto &a,auto &b){return a.primary!=b.primary?a.primary:a.device<b.device;});
    for(size_t i=0;i<list.size();++i)list[i].ordinal=int(i+1);
    return list;
}
struct Desktop {
    vector<WindowInfo> windows;
    vector<Box> taskbars;
    Box foreground;
    DWORD me=GetCurrentProcessId();
    HWND fg{};
    static BOOL CALLBACK collect(HWND hwnd,LPARAM l){
        auto &d=*reinterpret_cast<Desktop*>(l);
        if(!IsWindowVisible(hwnd)||IsIconic(hwnd)||hwnd==GetShellWindow()||hwnd==GetDesktopWindow())return TRUE;
        DWORD pid=0;GetWindowThreadProcessId(hwnd,&pid);if(pid==d.me)return TRUE;
        DWORD ex=DWORD(GetWindowLongPtrW(hwnd,GWL_EXSTYLE));
        if(ex&WS_EX_TRANSPARENT)return TRUE;
        DWORD cloaked=0;if(SUCCEEDED(DwmGetWindowAttribute(hwnd,DWMWA_CLOAKED,&cloaked,sizeof cloaked))&&cloaked)return TRUE;
        wchar_t cls[96]{};GetClassNameW(hwnd,cls,96);
        if(!wcscmp(cls,L"Progman")||!wcscmp(cls,L"WorkerW")||!wcscmp(cls,L"tooltips_class32")||
           !wcscmp(cls,L"SysShadow")||!wcscmp(cls,L"#32768")||!wcscmp(cls,L"IME")||!wcscmp(cls,L"MSCTFIME UI"))
            return TRUE;
        Box b=screenRect(hwnd);if(b.empty())return TRUE;
        if(!wcscmp(cls,L"Shell_TrayWnd")||!wcscmp(cls,L"Shell_SecondaryTrayWnd")){d.taskbars.push_back(b);return TRUE;}
        if(hwnd==d.fg)d.foreground=b;
        if(b.w<64||b.h<36 || (ex&WS_EX_NOACTIVATE && ex&WS_EX_TOOLWINDOW))return TRUE;
        if(d.windows.size()<160)d.windows.push_back({Id(reinterpret_cast<UINT_PTR>(hwnd)),b,true});
        return TRUE;
    }
    void refresh(){
        windows.clear();taskbars.clear();foreground={};fg=GetForegroundWindow();
        EnumWindows(collect,reinterpret_cast<LPARAM>(this));
    }
};
inline UINT windowDpi(HWND hwnd){
    using GetDpi=UINT(WINAPI*)(HWND);
    static const auto get=[](){GetDpi fn=nullptr;auto ptr=GetProcAddress(GetModuleHandleW(L"user32.dll"),"GetDpiForWindow");static_assert(sizeof(ptr)==sizeof(fn));std::memcpy(&fn,&ptr,sizeof(fn));return fn;}();
    if(get){UINT d=get(hwnd);if(d)return d;}
    HDC dc=GetDC(hwnd);int dpi=dc?GetDeviceCaps(dc,LOGPIXELSX):96;
    if(dc)ReleaseDC(hwnd,dc);
    return dpi>0?unsigned(dpi):96;
}
inline LRESULT CALLBACK overlayProc(HWND h,UINT m,WPARAM w,LPARAM l){
    switch(m){
        case WM_NCHITTEST:return HTTRANSPARENT;
        case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
        case WM_ERASEBKGND:return 1;
        case WM_PAINT:{ PAINTSTRUCT ps;BeginPaint(h,&ps);EndPaint(h,&ps);return 0; }
        case WM_CLOSE:return 0;
    }
    return DefWindowProcW(h,m,w,l);
}
struct Layer {
    Screen screen;
    HWND hwnd=nullptr;
    Dib dib;
    Render render;
    std::unique_ptr<World> world;
    bool covered=false,shown=false,failed=false;
    double last=0,next=0;
    int fps=30,updates=0,language=English;
    explicit Layer(const Screen &v):screen(v){}
    Layer(const Layer&)=delete; Layer&operator=(const Layer&)=delete;
    ~Layer(){if(hwnd)DestroyWindow(hwnd);}
    HINSTANCE module=nullptr;
    bool createOverlay(){
        auto &b=screen.rect;
        hwnd=CreateWindowExW(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_TOPMOST,
            OverlayClass,tr(language,T::OverlayCaption),WS_POPUP,b.x,b.y,b.w,b.h,nullptr,nullptr,module,nullptr);
        return hwnd!=nullptr;
    }
    bool open(HINSTANCE inst,const Config &c){
        module=inst;language=lang(c.language);
        auto &b=screen.rect;
        if(!createOverlay())return false;
        if(!hwnd||!dib.create(b.w,b.h))return false;
        float dpi=windowDpi(hwnd)/96.f;
        world=std::make_unique<World>(b.w,b.h,dpi,scramble(2145893u+U32(screen.ordinal*72)+GetTickCount()));
        world->configure(c,true);render.attach(b.w,b.h,dib.data);
        return true;
    }
    bool canReuse(const Screen &s)const{
        return world&&!failed&&screen.device==s.device&&screen.rect.w==s.rect.w&&screen.rect.h==s.rect.h&&
            (!hwnd||std::abs(world->scale-windowDpi(hwnd)/96.f)<.025f);
    }
    void rebind(const Screen &s,const Config &c){
        const bool moved=screen.rect.x!=s.rect.x||screen.rect.y!=s.rect.y;
        screen=s;
        if(moved&&hwnd)SetWindowPos(hwnd,nullptr,s.rect.x,s.rect.y,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
        world->configure(c,true);
        next=0;
    }
    void setLanguage(int v){language=lang(v);if(hwnd)SetWindowTextW(hwnd,tr(language,T::OverlayCaption));}
    void hide(){
        if(hwnd){
            // A few non-Windows compositors keep the previous layered surface
            // after SW_HIDE alone. Clear the buffer and release the window.
            if(shown){
                POINT src{},at{screen.rect.x,screen.rect.y};SIZE dim{screen.rect.w,screen.rect.h};
                BLENDFUNCTION none{AC_SRC_OVER,0,0,AC_SRC_ALPHA};
                render.canvas.begin();
                UpdateLayeredWindow(hwnd,nullptr,&at,&dim,dib.dc,&src,0,&none,ULW_ALPHA);
                ShowWindow(hwnd,SW_HIDE);
            }
            DestroyWindow(hwnd);hwnd=nullptr;shown=false;
        }
        last=next=0;world->pointer={};
    }
    void updateGeometry(const Desktop &desktop,HWND panel,const Config& cfg){
        auto &b=screen.rect;
        covered=!cfg.fullscreen && !desktop.foreground.empty() && covers(desktop.foreground,b);
        vector<WindowInfo> local;local.reserve(desktop.windows.size());
        for(auto item:desktop.windows)if(!item.rect.clip(b).empty()){
            item.rect.x-=b.x;item.rect.y-=b.y;local.push_back(item);
        }
        int end=cfg.underBar?b.h:bound(screen.work.bottom()-b.y,1,b.h);
        world->sync(local,end);
        render.extraMasks.clear();
        if(cfg.underBar)for(Box v:desktop.taskbars)if(!(v=v.clip(b)).empty()){
            v.x-=b.x;v.y-=b.y;render.extraMasks.push_back(v);
        }
        if(panel&&IsWindowVisible(panel)&&!IsIconic(panel)){
            Box v=screenRect(panel).clip(b);
            v.x-=b.x;v.y-=b.y;
            if(!v.empty())render.extraMasks.push_back(v);
        }
    }
    bool paint(const Config &c,const Clock &date,POINT mouse,double now,bool onBattery){
        if(!hwnd&&!createOverlay()){failed=true;return false;}
        double dt=last<=0?1./60.:bound(now-last,0.,.100);
        fps=c.frameRate(screen.hz,onBattery);
        const double step=1./fps;
        if(next<=0||next<now-step)next=now+step;
        else next+=step;
        last=now;
        auto &b=screen.rect;
        Pointer p{float(mouse.x-b.x),float(mouse.y-b.y),b.has(mouse.x,mouse.y)};
        world->advance(float(dt),p);
        render.draw(*world,date);
        POINT origin{b.x,b.y},source{};
        SIZE size{b.w,b.h};
        BLENDFUNCTION blend{AC_SRC_OVER,0,BYTE(c.opacity*255/100),AC_SRC_ALPHA};
        if(!UpdateLayeredWindow(hwnd,nullptr,&origin,&size,dib.dc,&source,0,&blend,ULW_ALPHA)){
            failed=true;hide();return false;
        }
        if(!shown){
            SetWindowPos(hwnd,HWND_TOPMOST,b.x,b.y,b.w,b.h,SWP_NOACTIVATE|SWP_SHOWWINDOW);
            shown=true;
        }
        ++updates;
        return true;
    }
};
} // namespace porosha
