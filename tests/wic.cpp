// Synthetic, non-personal inputs only: created by qa-fixture steps in BUILD.md.
#include "../src/wallpaper.hpp"
using namespace porosha;
static bool probe(const char *path,bool expected){
    FILE *fp=std::fopen(path,"rb");
    if(!fp){std::printf("[QA] No test fixture %s\n",path);return false;}
    std::vector<BYTE> input(512*1024);
    size_t size=std::fread(input.data(),1,input.size(),fp);
    bool good=!std::ferror(fp)&&std::feof(fp);
    std::fclose(fp);if(!good)return false;
    Relief outline;
    bool ok=decodeWallpaper(input.data(),size,1366,768,outline);
    std::printf("[QA] %s detected=%d columns=%zu\n",path,ok,outline.line.size());
    return ok==expected&&(expected?outline.line.size()==320:!outline.valid());
}
int main(){
    bool all=probe("test.jpg",true);
    all&=probe("test.png",true);
    all&=probe("plain.png",false);
    Relief blank;
    BYTE dummy[32]{};
    all&=!decodeWallpaper(nullptr,0,1366,768,blank);
    all&=!decodeWallpaper(dummy,sizeof dummy,1366,768,blank);
    std::printf("[QA] WIC file suite: %s\n",all?"PASS":"FAIL");
    return all?0:1;
}
