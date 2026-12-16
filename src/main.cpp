#include "panel.hpp"
#include "wallpaper.hpp"

namespace porosha {
static constexpr GUID displayState={0x6fe69556,0x704a,0x47a0,{0x8f,0x24,0xc2,0x8d,0x93,0x6f,0xda,0x47}};
static int chooseMenu(HWND owner,HMENU menu,POINT at){
    SetForegroundWindow(owner);
    int id=TrackPopupMenuEx(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON|TPM_WORKAREA,at.x,at.y,owner,nullptr);
    PostMessageW(owner,WM_NULL,0,0);
    DestroyMenu(menu);
    return id;
}
static void item(HMENU m,int id,const wstring &s,bool mark=false,bool enabled=true){
    AppendMenuW(m,MF_STRING|(mark?MF_CHECKED:0)|(enabled?0:MF_GRAYED),UINT_PTR(id),s.c_str());
}
static void separator(HMENU m){AppendMenuW(m,MF_SEPARATOR,0,nullptr);}
static void submenu(HMENU m,HMENU child,const wchar_t *label){
    AppendMenuW(m,MF_POPUP|MF_STRING,reinterpret_cast<UINT_PTR>(child),label);
}
struct App {
    HINSTANCE inst=nullptr;
    HWND hwnd=nullptr;
    HICON icon=nullptr,smallIcon=nullptr;
    HPOWERNOTIFY power=nullptr;
    HANDLE timer=nullptr;
    UINT taskbarCreated=0;
    NOTIFYICONDATAW tray{};
    bool hasTray=false,exiting=false,started=false,locked=false,asleep=false,screenOff=false,paused=false,saver=false;
    bool error=false,needRefresh=false;
    static constexpr double entranceSeconds=.36;
    double nextDesktop=0,nextBattery=0,entranceStart=-1.;
    vector<Screen> screens;
    vector<std::unique_ptr<Layer>> layers;
    Desktop desktop;
    UiFonts uiFonts;
    Panel panel;
    SettingsFile settings;
    Config cfg;
    Relief terrain;
    wstring terrainDisplay;
    Target dragging;
    const wchar_t* words(T k)const{return tr(cfg.language,k);}
    void invalidate()const{if(hwnd&&IsWindowVisible(hwnd)&&!IsIconic(hwnd))InvalidateRect(hwnd,nullptr,FALSE);}
    bool hidden()const{return locked||asleep||screenOff||paused;}
    void summary(){
        panel.primaryVisible=cfg.display==0 || (!screens.empty()&&cfg.display==1&&screens.front().primary);
        panel.paused=paused;panel.noIcon=!hasTray;panel.fault=error;
        panel.corrupt=settings.damaged;panel.pending=settings.dirty;panel.unwritable=!settings.writable;
        panel.imported=settings.imported;panel.importInvalid=settings.legacyInvalid;
        panel.eco=cfg.eco&&saver;
        panel.display=cfg.display>0&&cfg.display<=int(screens.size())?screens[size_t(cfg.display-1)].label(cfg.language):words(T::AllScreens);
        int rate=0;bool all=!layers.empty();
        for(auto &a:layers){rate=max(rate,cfg.frameRate(a->screen.hz,saver));if(!a->covered)all=false;}
        panel.activeHz=rate;panel.fullscreenPause=all;
    }
    void refreshDesktop(){
        bool before=!layers.empty()&&std::all_of(layers.begin(),layers.end(),[](const auto&p){return p->covered;});
        desktop.refresh();
        bool after=!layers.empty();
        for(auto &p:layers){
            p->updateGeometry(desktop,hwnd,cfg);
            if(p->covered)p->hide();else after=false;
        }
        nextDesktop=timestamp()+(after?.50:(saver&&cfg.eco?.20:.105));
        if(before!=after)invalidate();
    }
    void refreshScreens(){
        needRefresh=false;
        screens=getScreens();error=screens.empty();
        const auto primary=std::find_if(screens.begin(),screens.end(),[](const auto&s){return s.primary;});
        if(terrain.valid()&&(primary==screens.end()||primary->device!=terrainDisplay))detachWallpaper();
        // Panel moves, DPI broadcasts and taskbar work-area changes do not
        // recreate an unchanged monitor's simulation or erase its banks.
        auto previous=std::move(layers);
        layers.clear();layers.reserve(screens.size());
        if(cfg.display>int(screens.size()))cfg.display=0;
        for(auto &s:screens){
            if(cfg.display && cfg.display!=s.ordinal)continue;
            auto old=std::find_if(previous.begin(),previous.end(),[&](const auto &p){return p&&p->screen.device==s.device;});
            std::unique_ptr<Layer> p;
            if(old!=previous.end()&&(*old)->canReuse(s)){
                p=std::move(*old);p->rebind(s,cfg);
            }else{
                p=std::make_unique<Layer>(s);
                if(!p->open(inst,cfg)){error=true;continue;}
            }
            const bool useTerrain=s.primary&&terrain.valid()&&s.device==terrainDisplay;
            p->world->contour(useTerrain?terrain:Relief{});
            if(useTerrain&&old!=previous.end()&&*old){
                // On an actual resolution change on the same monitor keep
                // normalized deposits; the image itself is never reopened.
                const auto &before=(*old)->world->slopes;
                auto &after=p->world->slopes;
                if(before.active()&&before.outline.line==after.outline.line){
                    const float scale=after.dpi/before.dpi;
                    for(size_t i=0;i<after.level.size();++i){
                        const float x=(i+.5f)*after.step;
                        after.level[i]=min(after.at(x)-1.f,before.thickness(x/after.w*before.w)*scale);
                    }
                    after.landings=before.landings;
                }
            }
            layers.push_back(std::move(p));
        }
        if(!hidden())refreshDesktop();
        invalidate();
    }
    void show(){
        ShowWindow(hwnd,IsIconic(hwnd)?SW_RESTORE:SW_SHOW);
        SetForegroundWindow(hwnd);SetFocus(hwnd);
        nextDesktop=0;invalidate();UpdateWindow(hwnd);
    }
    void beginEntrance(){
        BOOL motion=TRUE;
        if(SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&motion,0)&&!motion)return;
        entranceStart=timestamp();
        if(!SetTimer(hwnd,TiEntrance,20,nullptr))entranceStart=-1.;
    }
    void finishEntrance(){
        if(entranceStart<0)return;
        entranceStart=-1.;KillTimer(hwnd,TiEntrance);invalidate();
    }
    float entranceProgress()const{
        return entranceStart<0?1.f:bound(float((timestamp()-entranceStart)/entranceSeconds),0.f,1.f);
    }
    void toTray(){
        finishEntrance();
        panel.languageOpen=false;
        ShowWindow(hwnd,hasTray?SW_HIDE:SW_MINIMIZE);
        nextDesktop=0;
    }
    void createTray(){
        tray={};tray.cbSize=sizeof(tray);tray.hWnd=hwnd;tray.uID=1;
        tray.uFlags=NIF_ICON|NIF_MESSAGE|NIF_TIP|NIF_SHOWTIP;tray.uCallbackMessage=MsgIcon;tray.hIcon=smallIcon;
        trayText();
        hasTray=Shell_NotifyIconW(NIM_ADD,&tray)!=FALSE;
        if(hasTray){tray.uVersion=NOTIFYICON_VERSION_4;Shell_NotifyIconW(NIM_SETVERSION,&tray);}
        else if(!IsWindowVisible(hwnd))show();
        invalidate();
    }
    void trayText(){
        auto s=wstring(AppName)+L"  ·  "+(paused?words(T::Paused):modeTitle(cfg.language,cfg.mode))+L"  ·  "+words(T::TrayClick);
        lstrcpynW(tray.szTip,s.c_str(),int(sizeof(tray.szTip)/sizeof(*tray.szTip)));
    }
    void tip(){
        if(!hasTray)return;
        tray.uFlags=NIF_TIP|NIF_SHOWTIP;trayText();
        Shell_NotifyIconW(NIM_MODIFY,&tray);
        tray.uFlags=NIF_ICON|NIF_MESSAGE|NIF_TIP|NIF_SHOWTIP;
    }
    void commit(){
        KillTimer(hwnd,TiSave);
        if(settings.dirty)settings.save(cfg);
        invalidate();
    }
    void changed(bool resetLayers=false){
        cfg.normalize();settings.dirty=true;
        SetTimer(hwnd,TiSave,480,nullptr);
        if(resetLayers)refreshScreens();
        else{
            for(auto&p:layers){p->world->configure(cfg,true);p->next=0;}
            nextDesktop=0;
        }
        invalidate();
    }
    void sleepState(){
        for(auto &p:layers)p->hide();
        nextDesktop=nextBattery=0;
        invalidate();
    }
    HMENU displayMenu()const{
        HMENU m=CreatePopupMenu();
        item(m,SelectDisplay,words(T::AllScreens),cfg.display==0);
        for(auto &s:screens)item(m,SelectDisplay+s.ordinal,s.label(cfg.language),cfg.display==s.ordinal);
        return m;
    }
    HMENU languageMenu()const{
        HMENU m=CreatePopupMenu();
        for(int i=0;i<3;++i)item(m,SelectLanguage+i,languageNames[i],cfg.language==i);
        return m;
    }
    void openTrayMenu(){
        POINT p{};GetCursorPos(&p);
        HMENU m=CreatePopupMenu();
        item(m,OpenPanel,words(T::OpenSettings));SetMenuDefaultItem(m,OpenPanel,FALSE);
        item(m,PauseWeather,paused?words(T::Resume):words(T::Pause));
        item(m,ClearWeather,words(cfg.mode==Rain?T::ClearDrops:T::Clear));
        separator(m);
        for(int i=0;i<4;++i)item(m,ModeSnow+i,modeTitle(cfg.language,i),cfg.mode==i);
        separator(m);
        HMENU fps=CreatePopupMenu();
        for(int i=0;i<6;++i){
            int hz=Config::rates[i];
            item(fps,SelectFps+i,hz?to_wstring(hz)+L" "+words(T::Fps):words(T::MatchRefresh),cfg.fps==hz);
        }
        submenu(m,fps,words(T::Framerate));
        submenu(m,displayMenu(),words(T::Displays));
        HMENU layer=CreatePopupMenu();
        item(layer,ToggleWindows,words(cfg.mode==Rain?T::WindowDrops:T::WindowSnow),cfg.windows);item(layer,ToggleGround,words(T::Ground),cfg.ground,cfg.mode!=Rain);
        item(layer,ToggleSweep,words(T::Sweep),cfg.sweep);item(layer,ToggleBehind,words(T::Behind),cfg.behind);
        item(layer,ToggleFull,words(T::OverFullscreen),cfg.fullscreen);
        submenu(m,layer,words(T::Effects));
        submenu(m,languageMenu(),words(T::Language));
        separator(m);
        item(m,CloseApp,words(T::Quit));
        int id=chooseMenu(hwnd,m,p);
        if(id)action(id);
    }
    static int Config::*toggleField(int id){
        switch(id){
            case ToggleGround:return &Config::ground;
            case ToggleWindows:return &Config::windows;
            case ToggleSweep:return &Config::sweep;
            case ToggleDepth:return &Config::depth;
            case ToggleBehind:return &Config::behind;
            case ToggleBar:return &Config::underBar;
            case ToggleFull:return &Config::fullscreen;
            case ToggleEco:return &Config::eco;
            case ToggleMen:return &Config::snowmen;
            case ToggleShelf:return &Config::shelf;
            default:return nullptr;
        }
    }
    void detachWallpaper(){
        terrain.reset();terrainDisplay.clear();panel.wallState=0;
        for(auto &layer:layers)layer->world->contour(terrain);
        invalidate();
    }
    void toggleTerrain(){
        if(terrain.valid()){detachWallpaper();return;}
        if(panel.wallState==2||cfg.mode!=Snow)return;
        auto primary=std::find_if(layers.begin(),layers.end(),[](const auto&l){return l->screen.primary;});
        if(primary==layers.end())return;
        panel.wallState=2;invalidate();UpdateWindow(hwnd);
        HCURSOR old=SetCursor(LoadCursorW(nullptr,IDC_WAIT));
        const auto area=(*primary)->screen.rect;
        const auto device=(*primary)->screen.device;
        Relief candidate;
        bool ok=currentWallpaper(area.w,area.h,candidate);
        SetCursor(old);
        const bool same=std::any_of(layers.begin(),layers.end(),[&](const auto &layer){
            return layer->screen.primary&&layer->screen.device==device;
        });
        if(panel.wallState!=2)return;
        if(ok&&same&&cfg.mode==Snow){
            terrain=std::move(candidate);terrainDisplay=device;panel.wallState=1;
            for(auto &layer:layers)if(layer->screen.primary&&layer->screen.device==device)layer->world->contour(terrain);
        }else panel.wallState=3;
        invalidate();
    }
    void action(int id){
        if(!id||exiting)return;
        if(panel.confirm && id!=CancelReset && id!=ConfirmReset){
            if(id==CloseApp)panel.confirm=false;
            else if(id==OpenPanel){show();return;}
            else return;
        }
        if(id>=SelectLanguage&&id<SelectLanguage+3){
            panel.languageOpen=false;panel.hot=0;panel.focus=ChooseLanguage;invalidate();
            if(cfg.language!=id-SelectLanguage){
                cfg.language=id-SelectLanguage;
                settings.dirty=true;
                SetTimer(hwnd,TiSave,480,nullptr);
                for(auto &p:layers)p->setLanguage(cfg.language);
                panel.hot=0;tip();invalidate();
            }
            return;
        }
        if(id>=TabWeather&&id<=TabTerrain){
            panel.page=id-TabWeather;panel.hot=0;panel.focus=id;invalidate();return;
        }
        if(id>=ModeSnow&&id<=ModeFlower){cfg.mode=id-ModeSnow;changed();tip();return;}
        if(id>=SelectFps&&id<SelectFps+6){cfg.fps=Config::rates[id-SelectFps];changed();return;}
        if(id>=SelectQuality&&id<SelectQuality+3){cfg.quality=id-SelectQuality;changed();return;}
        if(id>=SelectHoliday&&id<SelectHoliday+4){cfg.decor=id-SelectHoliday;changed();return;}
        if(id>=SelectDisplay&&id<=SelectDisplay+int(screens.size())){
            cfg.display=id-SelectDisplay;changed(true);return;
        }
        if(auto field=toggleField(id)){cfg.*field=!(cfg.*field);changed();return;}
        switch(id){
            case HidePanel:case HideFooter:toTray();break;
            case MinimizePanel:ShowWindow(hwnd,SW_MINIMIZE);break;
            case OpenPanel:show();break;
            case EnableTerrain:toggleTerrain();break;
            case CloseApp:shutdown();break;
            case RetryLayer:refreshScreens();break;
            case PauseWeather:paused=!paused;sleepState();tip();break;
            case ClearWeather:
                for(auto&p:layers){p->world->clear();p->next=0;}
                break;
            case RestoreDefaults:
                panel.languageOpen=false;panel.confirm=true;panel.hot=0;panel.focus=CancelReset;panel.keyboard=true;invalidate();break;
            case CancelReset:
                panel.confirm=false;panel.hot=0;panel.focus=RestoreDefaults;invalidate();break;
            case ConfirmReset:{
                panel.confirm=false;panel.hot=0;panel.focus=RestoreDefaults;
                int language=cfg.language;
                detachWallpaper();cfg=Config{};cfg.language=language;changed(true);tip();break;
            }
            case ChooseLanguage:
                panel.languageOpen=!panel.languageOpen;panel.hot=0;
                panel.focus=panel.languageOpen?SelectLanguage+cfg.language:ChooseLanguage;
                invalidate();UpdateWindow(hwnd);break;
            case ChooseDisplay:{
                auto b=panel.scaled(panel.byId(id).b);
                POINT pt{b.x,b.bottom()};ClientToScreen(hwnd,&pt);
                int pick=chooseMenu(hwnd,displayMenu(),pt);
                if(pick)action(pick);
                break;
            }
        }
    }
    void slide(Target a,int x){
        if(!a.slider())return;
        float f=bound(float(x-a.x0)/(a.x1-a.x0),0.f,1.f);
        int v=a.first+iround(f*(a.last-a.first)/a.step)*a.step;
        if(a.action==SlideWind&&std::abs(v)<3)v=0;
        if(cfg.*a.field!=v){cfg.*a.field=v;changed();}
    }
    void key(WPARAM code){
        panel.keyboard=true;
        if(code==VK_ESCAPE){
            if(panel.confirm)action(CancelReset);
            else if(panel.languageOpen)action(ChooseLanguage);
            else toTray();
            return;
        }
        if(panel.languageOpen){
            if(code==VK_DOWN||code==VK_UP||code==VK_LEFT||code==VK_RIGHT||code==VK_HOME||code==VK_END||code==VK_TAB){
                bool prev=code==VK_UP||code==VK_LEFT||(code==VK_TAB&&(GetKeyState(VK_SHIFT)&0x8000));
                int i=bound(panel.focus-SelectLanguage,0,2);
                panel.focus=SelectLanguage+(code==VK_HOME?0:code==VK_END?2:(i+(prev?2:1))%3);invalidate();
            }else if(code==VK_RETURN||code==VK_SPACE)action(panel.focus);
            return;
        }
        if(code==VK_TAB){panel.focus=panel.nextTarget((GetKeyState(VK_SHIFT)&0x8000)!=0);invalidate();return;}
        if(panel.confirm && code>=VK_F1 && code<=VK_F4)return;
        if(code==VK_F1){action(TabWeather);return;}
        if(code==VK_F2){action(TabLayers);return;}
        if(code==VK_F3){action(TabSystem);return;}
        if(code==VK_F4){action(TabTerrain);return;}
        auto a=panel.byId(panel.focus);
        bool plus=code==VK_RIGHT||code==VK_UP,minus=code==VK_LEFT||code==VK_DOWN;
        if(a.slider()){
            int x=cfg.*a.field;
            if(plus)x+=a.step;
            if(minus)x-=a.step;
            if(code==VK_HOME)x=a.first;
            if(code==VK_END)x=a.last;
            if(x!=cfg.*a.field){cfg.*a.field=bound(x,a.first,a.last);changed();}
        }else if(plus||minus){panel.focus=panel.nextTarget(minus);invalidate();}
        else if(code==VK_RETURN||code==VK_SPACE)action(a?panel.focus:panel.confirm?CancelReset:PauseWeather);
    }
    void arrange(int dpi=0,RECT *target=nullptr){
        HMONITOR h=target?MonitorFromRect(target,MONITOR_DEFAULTTONEAREST):MonitorFromWindow(hwnd,MONITOR_DEFAULTTOPRIMARY);
        MONITORINFO mi{};mi.cbSize=sizeof(mi);GetMonitorInfoW(h,&mi);
        Box work=box(mi.rcWork);if(work.empty()) work={0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN)};
        if(!dpi)dpi=int(windowDpi(hwnd));
        float s=min(dpi/96.f,min((work.w-12)/float(DesignW),(work.h-12)/float(DesignH)));s=max(.34f,s);
        int width=iround(DesignW*s),height=iround(DesignH*s);
        int x=target?int(target->left):work.x+(work.w-width)/2;
        int y=target?int(target->top):work.y+(work.h-height)/2;
        x=bound(x,work.x,max(work.x,work.right()-width));y=bound(y,work.y,max(work.y,work.bottom()-height));
        SetWindowPos(hwnd,nullptr,x,y,width,height,SWP_NOACTIVATE|SWP_NOZORDER);
        int corner=2;
        if(FAILED(DwmSetWindowAttribute(hwnd,33,&corner,sizeof(corner)))){
            int radius=iround(28*s);
            auto region=CreateRoundRectRgn(0,0,width+1,height+1,radius,radius);
            if(region&&!SetWindowRgn(hwnd,region,TRUE))DeleteObject(region);
        }
        nextDesktop=0;
    }
    void shutdown(){
        if(exiting)return;
        exiting=true;finishEntrance();commit();
        if(hasTray)Shell_NotifyIconW(NIM_DELETE,&tray);
        if(power){UnregisterPowerSettingNotification(power);power=nullptr;}
        WTSUnRegisterSessionNotification(hwnd);
        layers.clear();
        DestroyWindow(hwnd);
    }
    LRESULT process(UINT m,WPARAM wp,LPARAM lp){
        if(started&&taskbarCreated&&m==taskbarCreated){createTray();return 0;}
        switch(m){
            case MsgShow:show();return 0;
            case MsgIcon:{
                UINT actionType=LOWORD(lp);
                if(actionType==WM_LBUTTONUP||actionType==NIN_SELECT||actionType==NIN_KEYSELECT)show();
                if(actionType==WM_CONTEXTMENU || actionType==WM_RBUTTONUP)openTrayMenu();
                return 0;
            }
            case WM_CLOSE:if(panel.confirm)action(CancelReset);else toTray();return 0;
            case WM_DESTROY:PostQuitMessage(0);return 0;
            case WM_QUERYENDSESSION:commit();return TRUE;
            case WM_ENDSESSION:if(wp)shutdown();return 0;
            case WM_TIMER:
                if(wp==TiSave)commit();
                else if(wp==TiScreen){
                    KillTimer(hwnd,TiScreen);needRefresh=true;
                    RECT present{};
                    arrange(0,GetWindowRect(hwnd,&present)?&present:nullptr);
                }
                else if(wp==TiEntrance){
                    if(!IsWindowVisible(hwnd)||IsIconic(hwnd)||entranceProgress()>=1.f)finishEntrance();
                    else invalidate();
                }
                return 0;
            case WM_POWERBROADCAST:
                if(wp==PBT_APMSUSPEND)asleep=true;
                if(wp==PBT_APMRESUMEAUTOMATIC||wp==PBT_APMRESUMESUSPEND){
                    asleep=false;screenOff=false;needRefresh=true;
                }
                if(wp==PBT_POWERSETTINGCHANGE&&lp){
                    auto *s=reinterpret_cast<POWERBROADCAST_SETTING*>(lp);
                    if(IsEqualGUID(s->PowerSetting,displayState)&&s->DataLength>=sizeof(DWORD)){
                        DWORD value;std::memcpy(&value,s->Data,sizeof value);
                        screenOff=value==0;
                    }
                }
                sleepState();return TRUE;
            case WM_WTSSESSION_CHANGE:
                if(wp==WTS_SESSION_LOCK||wp==WTS_CONSOLE_DISCONNECT||wp==WTS_REMOTE_DISCONNECT)locked=true;
                if(wp==WTS_SESSION_UNLOCK||wp==WTS_CONSOLE_CONNECT||wp==WTS_REMOTE_CONNECT)locked=false;
                sleepState();return 0;
            case WM_DISPLAYCHANGE:
                if(started)SetTimer(hwnd,TiScreen,350,nullptr);
                return 0;
            case WM_SETTINGCHANGE:
                if(started&&wp==SPI_SETDESKWALLPAPER)detachWallpaper();
                if(started&&wp==SPI_SETWORKAREA)SetTimer(hwnd,TiScreen,350,nullptr);
                return 0;
            case WM_DPICHANGED:
                if(started){arrange(HIWORD(wp),reinterpret_cast<RECT*>(lp));needRefresh=true;}
                return 0;
            case WM_MOVE:case WM_SIZE:case WM_SHOWWINDOW:
                nextDesktop=0;break;
            case WM_ERASEBKGND:return 1;
            case WM_PAINT:{
                PAINTSTRUCT ps;HDC dc=BeginPaint(hwnd,&ps);summary();
                if(!IsIconic(hwnd)&&!panel.paint(hwnd,dc,cfg,entranceProgress())){
                    FillRect(dc,&ps.rcPaint,GetSysColorBrush(COLOR_WINDOW));
                    const wchar_t *errorText=words(T::MemoryError);
                    TextOutW(dc,10,20,errorText,int(std::wcslen(errorText)));
                }
                EndPaint(hwnd,&ps);return 0;
            }
            case WM_NCHITTEST:{
                POINT p{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};ScreenToClient(hwnd,&p);
                if(!panel.confirm&&p.y>=0&&p.y<panel.px(111.f)&&p.x>=0&&p.x<panel.px(495.f))return HTCAPTION;
                return HTCLIENT;
            }
            case WM_KEYDOWN:
                if(wp==VK_TAB||wp==VK_LEFT||wp==VK_RIGHT||wp==VK_UP||wp==VK_DOWN||(lp&(1LL<<30))==0)key(wp);
                return 0;
            case WM_SETCURSOR:
                if(LOWORD(lp)==HTCLIENT){SetCursor(LoadCursorW(nullptr,panel.hot?IDC_HAND:IDC_ARROW));return TRUE;}
                break;
            case WM_MOUSELEAVE:
                if(panel.hot){panel.hot=0;invalidate();}return 0;
            case WM_CAPTURECHANGED:
                dragging={};panel.pressed=0;invalidate();return 0;
            case WM_LBUTTONDOWN:case WM_LBUTTONUP:case WM_MOUSEMOVE:{
                float v=panel.scale>0?panel.scale:1.f;
                int x=iround(GET_X_LPARAM(lp)/v),y=iround(GET_Y_LPARAM(lp)/v);
                auto hit=panel.target(x,y);
                if(m==WM_MOUSEMOVE){
                    TRACKMOUSEEVENT t{sizeof(t),TME_LEAVE,hwnd,0};TrackMouseEvent(&t);
                    if(panel.hot!=hit.action||panel.keyboard){
                        panel.hot=hit.action;panel.keyboard=false;invalidate();
                    }
                    if(dragging.slider())slide(dragging,x);
                }else if(m==WM_LBUTTONDOWN){
                    if(!hit&&panel.languageOpen){action(ChooseLanguage);return 0;}
                    if(hit){
                        panel.focus=panel.pressed=hit.action;panel.keyboard=false;dragging=hit;
                        SetCapture(hwnd);
                        if(dragging.slider()&&x>=dragging.x0-15&&x<=dragging.x1+15)slide(dragging,x);
                        else if(dragging.slider())dragging={};
                        invalidate();
                    }
                }else{
                    auto was=dragging;
                    dragging={};panel.pressed=0;
                    if(GetCapture()==hwnd)ReleaseCapture();
                    if(was.slider())slide(was,x);
                    else if(was&&was.action==hit.action)action(hit.action);
                    invalidate();
                }
                return 0;
            }
        }
        return DefWindowProcW(hwnd,m,wp,lp);
    }
    static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
        App* app=reinterpret_cast<App*>(GetWindowLongPtrW(h,GWLP_USERDATA));
        if(m==WM_NCCREATE){
            auto info=reinterpret_cast<CREATESTRUCTW*>(l);app=reinterpret_cast<App*>(info->lpCreateParams);
            app->hwnd=h;SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(app));
        }
        return app?app->process(m,w,l):DefWindowProcW(h,m,w,l);
    }
    bool start(HINSTANCE instance){
        inst=instance;
        cfg=settings.load();
        panel.embeddedFonts=uiFonts.load(inst);
        icon=static_cast<HICON>(LoadImageW(inst,MAKEINTRESOURCEW(IconId),IMAGE_ICON,32,32,LR_SHARED));
        smallIcon=static_cast<HICON>(LoadImageW(inst,MAKEINTRESOURCEW(IconId),IMAGE_ICON,GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_SHARED));
        if(!icon)icon=LoadIconW(nullptr,IDI_APPLICATION);
        if(!smallIcon)smallIcon=icon;
        WNDCLASSEXW wc{};wc.cbSize=sizeof(wc);wc.hInstance=inst;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
        wc.hIcon=icon;wc.hIconSm=smallIcon;wc.lpszClassName=AppClass;wc.lpfnWndProc=proc;
        if(!RegisterClassExW(&wc))return false;
        wc.lpszClassName=OverlayClass;wc.lpfnWndProc=overlayProc;
        if(!RegisterClassExW(&wc))return false;
        if(!CreateWindowExW(WS_EX_APPWINDOW,AppClass,AppName,WS_POPUP|WS_SYSMENU|WS_MINIMIZEBOX,
            0,0,DesignW,DesignH,nullptr,nullptr,inst,this))return false;
        started=true;
        arrange();
        if(!settings.known&&settings.writable)settings.save(cfg);
        taskbarCreated=RegisterWindowMessageW(L"TaskbarCreated");
        WTSRegisterSessionNotification(hwnd,NOTIFY_FOR_THIS_SESSION);
        power=RegisterPowerSettingNotification(hwnd,&displayState,DEVICE_NOTIFY_WINDOW_HANDLE);
        timer=CreateWaitableTimerExW(nullptr,nullptr,0x00000002,TIMER_MODIFY_STATE|SYNCHRONIZE);
        if(!timer)timer=CreateWaitableTimerW(nullptr,FALSE,nullptr);
        createTray();refreshScreens();beginEntrance();show();
        return true;
    }
    void wait(double seconds){
        if(seconds<0){
            MsgWaitForMultipleObjectsEx(0,nullptr,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
            return;
        }
        seconds=bound(seconds,.001,2.);
        if(timer){
            LARGE_INTEGER due;due.QuadPart=-LONGLONG(seconds*10000000.);
            if(SetWaitableTimer(timer,&due,0,nullptr,nullptr,FALSE)){
                MsgWaitForMultipleObjectsEx(1,&timer,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
                return;
            }
        }
        MsgWaitForMultipleObjectsEx(0,nullptr,DWORD(std::ceil(seconds*1000)),QS_ALLINPUT,MWMO_INPUTAVAILABLE);
    }
    int loop(){
        while(!exiting){
            MSG m;
            for(int i=0;i<96&&PeekMessageW(&m,nullptr,0,0,PM_REMOVE);++i){
                if(m.message==WM_QUIT){exiting=true;break;}
                TranslateMessage(&m);DispatchMessageW(&m);
                if(exiting)break;
            }
            if(exiting)break;
            if(needRefresh)refreshScreens();
            if(hidden()){wait(-1);continue;}
            double now=timestamp();
            if(now>=nextBattery){
                bool value=battery();
                if(value!=saver){saver=value;invalidate();}
                nextBattery=now+12.;
            }
            if(now>=nextDesktop)refreshDesktop();
            double deadline=nextDesktop;
            POINT mouse{-30000,-30000};
            Clock clock{};
            bool sampled=false;
            for(auto &p:layers){
                if(p->covered||p->failed)continue;
                if(now>=p->next-.00025){
                    if(!sampled){
                        clock=localClock();
                        if(cfg.sweep||(cfg.mode==Snow&&(cfg.snowmen||cfg.season(clock.month,clock.day)==NewYear)))GetCursorPos(&mouse);
                        sampled=true;
                    }
                    p->world->preview=panel.page==3&&IsWindowVisible(hwnd)&&!IsIconic(hwnd);
                    if(!p->paint(cfg,clock,mouse,now,saver)){error=true;invalidate();continue;}
                }
                deadline=min(deadline,p->next);
            }
            wait(max(.001,deadline-timestamp()));
        }
        if(timer)CloseHandle(timer);
        return 0;
    }
};
} // namespace porosha
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,wchar_t*,int){
    using namespace porosha;
    HANDLE instance=CreateMutexW(nullptr,FALSE,L"Local\\Porosha.Portable.1.A77BEC2A");
    if(instance&&GetLastError()==ERROR_ALREADY_EXISTS){
        HWND existing=FindWindowW(AppClass,nullptr);
        if(!existing)existing=FindWindowW(LegacyAppClass,nullptr);
        if(existing){
            DWORD pid;GetWindowThreadProcessId(existing,&pid);AllowSetForegroundWindow(pid);
            PostMessageW(existing,MsgShow,0,0); CloseHandle(instance);return 0;
        }
        CloseHandle(instance);
        return 0;
    }
    int result=1;
    try{
        App app;
        if(app.start(inst))result=app.loop();
        else MessageBoxW(nullptr,tr(app.cfg.language,T::StartError),AppName,MB_ICONERROR);
    }catch(const std::bad_alloc&){
        MessageBoxW(nullptr,tr(defaultLanguage(),T::MemoryError),AppName,MB_ICONERROR);
    }
    if(instance)CloseHandle(instance);
    return result;
}
