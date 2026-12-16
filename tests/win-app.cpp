// Disposable Wine or dedicated test VM only. Uses the production App entry
// path; supplies a generated ridge rather than touching any wallpaper file.
#define wWinMain untouchedAppEntry
#include "../src/main.cpp"
#undef wWinMain
#include <cstdio>
#include <cstdlib>

using namespace porosha;
#define check(x) do{if(!(x)){std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 2;}}while(false)
int main(){
    // This guard requires an explicit marker before even opening a Floevale
    // test window. Never run from a folder containing real user's settings.
    if(GetFileAttributesW(L"DISPOSABLE-FLOEVALE-QA")==INVALID_FILE_ATTRIBUTES)return 65;
    App app;
    check(app.start(GetModuleHandleW(nullptr)));
    check(app.hwnd&&IsWindowVisible(app.hwnd)&&app.layers.size()==1);
    auto *layer=app.layers.front().get();
    check(layer->world&&layer->world->warmingSnow()&&layer->world->particles.empty());
    app.cfg.decor=None;app.cfg.windows=1;app.cfg.ground=1;app.changed();app.commit();
    // Simulate the accepted in-memory result of reading a local synthetic image.
    Relief test;test.line.resize(320);
    for(size_t i=0;i<test.line.size();i++)test.line[i]=.53f+.063f*std::sin(i*.025f);
    app.terrain=test;app.terrainDisplay=layer->screen.device;app.panel.wallState=1;
    layer->world->contour(test);
    for(int i=0;i<1500;i++)layer->world->advance(1.f/30);
    const auto bank=layer->world->slopes.level;
    const auto n=layer->world->slopes.landings;
    check(n>30);
    const double now=timestamp();
    check(layer->paint(app.cfg,{2,6},{-200,-200},now,false));
    auto before=layer->hwnd;
    check(before&&IsWindowVisible(before));
    app.process(WM_SETTINGCHANGE,SPI_SETWORKAREA,0);
    app.process(WM_TIMER,TiScreen,0);
    app.refreshScreens();
    check(app.layers.front().get()==layer&&layer->hwnd==before&&layer->world->slopes.level==bank);
    check(app.panel.wallState==1&&app.terrain.valid());
    app.action(PauseWeather);
    check(app.paused&&IsWindowVisible(app.hwnd)&&!layer->hwnd&&layer->world->slopes.level==bank);
    app.action(PauseWeather);
    check(!app.paused&&layer->paint(app.cfg,{2,6},{-200,-200},timestamp(),false));
    check(layer->hwnd&&IsWindowVisible(layer->hwnd)&&!layer->world->warmingSnow());
    app.finishEntrance();
    const auto title=app.hwnd;
    app.action(HideFooter);
    check(!IsWindowVisible(title)||IsIconic(title));
    // Same show message used by the tray and the single-instance launcher.
    app.process(MsgShow,0,0);
    check(IsWindowVisible(title)&&!IsIconic(title));
    app.shutdown();
    check(!IsWindow(title)&&app.layers.empty());
    if(app.timer)CloseHandle(app.timer);
    std::printf("PASS: App.start; %llu impacts; same Layer and bank after work area event; settings survive pause; resumed overlay; tray hide/reopen; clean quit.\n",static_cast<unsigned long long>(n));
    return 0;
}
