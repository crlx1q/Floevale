#pragma once
#include "winbase.hpp"
#include <objbase.h>
#include <wincodec.h>
#include "relief.hpp"

namespace porosha {
template<class T>struct Interface {
    T* p=nullptr;
    Interface()=default;Interface(const Interface&)=delete;
    ~Interface(){if(p)p->Release();}
    T* operator->()const{return p;}
};
struct ComSession{
    HRESULT hr=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED|COINIT_DISABLE_OLE1DDE);
    ~ComSession(){if(SUCCEEDED(hr))CoUninitialize();}
};
inline bool decodeWallpaper(const BYTE *bytes,size_t len,int screenWidth,int screenHeight,Relief &out){
    if(!bytes||len<24||len>24*1024*1024||screenWidth<1||screenHeight<1)return false;
    const CLSID *cls=nullptr;
    if(bytes[0]==0xff&&bytes[1]==0xd8&&bytes[2]==0xff)cls=&CLSID_WICJpegDecoder;
    else if(!std::memcmp(bytes,"\x89PNG\r\n\x1a\n",8))cls=&CLSID_WICPngDecoder;
    else if(bytes[0]=='B'&&bytes[1]=='M')cls=&CLSID_WICBmpDecoder;
    else return false;
    ComSession session;if(FAILED(session.hr)&&session.hr!=RPC_E_CHANGED_MODE)return false;
    Interface<IWICImagingFactory> f;
    if(FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_IWICImagingFactory,reinterpret_cast<void**>(&f.p))))return false;
    Interface<IWICStream> in;
    if(FAILED(f->CreateStream(&in.p))||FAILED(in->InitializeFromMemory(const_cast<BYTE*>(bytes),DWORD(len))))return false;
    Interface<IWICBitmapDecoder> decoder;
    if(FAILED(CoCreateInstance(*cls,nullptr,CLSCTX_INPROC_SERVER,IID_IWICBitmapDecoder,reinterpret_cast<void**>(&decoder.p))))return false;
    if(FAILED(decoder->Initialize(in.p,WICDecodeMetadataCacheOnDemand)))return false;
    Interface<IWICBitmapFrameDecode> frame;
    if(FAILED(decoder->GetFrame(0,&frame.p)))return false;
    UINT w=0,h=0;
    if(FAILED(frame->GetSize(&w,&h))||w<24||h<20||w>12288||h>12288||uint64_t(w)*h>42000000u)return false;
    // Approximate Windows Fill: centered crop to the primary display's ratio.
    int cw=int(w),ch=int(h);
    if(int64_t(w)*screenHeight>int64_t(h)*screenWidth)cw=iround(float(h)*screenWidth/screenHeight);
    else ch=iround(float(w)*screenHeight/screenWidth);
    cw=bound(cw,1,int(w));ch=bound(ch,1,int(h));
    WICRect crop{(int(w)-cw)/2,(int(h)-ch)/2,cw,ch};
    Interface<IWICBitmapClipper> clip;
    if(FAILED(f->CreateBitmapClipper(&clip.p))||FAILED(clip->Initialize(frame.p,&crop)))return false;
    Interface<IWICBitmapScaler> resized;
    constexpr UINT rw=320;
    UINT rh=UINT(bound(iround(float(rw)*ch/cw),80,384));
    if(FAILED(f->CreateBitmapScaler(&resized.p))||FAILED(resized->Initialize(clip.p,rw,rh,WICBitmapInterpolationModeFant)))return false;
    Interface<IWICFormatConverter> colors;
    if(FAILED(f->CreateFormatConverter(&colors.p))||FAILED(colors->Initialize(resized.p,GUID_WICPixelFormat32bppBGRA,
            WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom)))return false;
    vector<U32> raw(size_t(rw)*rh);
    if(FAILED(colors->CopyPixels(nullptr,4*rw,4*rw*rh,reinterpret_cast<BYTE*>(raw.data()))))return false;
    return out.trace(raw.data(),int(rw),int(rh));
}
inline bool currentWallpaper(int sw,int sh,Relief &out){
    out.reset();
    wchar_t local[MAX_PATH]{};
    if(!SystemParametersInfoW(SPI_GETDESKWALLPAPER,MAX_PATH,local,0)||!local[0])return false;
    if(!((local[0]>=L'A'&&local[0]<=L'Z')||(local[0]>=L'a'&&local[0]<=L'z'))||local[1]!=L':'||local[2]!=L'\\')return false;
    wchar_t root[]={local[0],L':',L'\\',0};
    if(GetDriveTypeW(root)!=DRIVE_FIXED)return false;
    constexpr DWORD denied=FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_OFFLINE|
        0x00040000u /* recall on open */|0x00400000u /* recall on data access */;
    // Do not follow junctions, online-only placeholders or redirected folders.
    for(wchar_t* cur=local+3;*cur;++cur)if(*cur==L'\\'){
        *cur=0;DWORD attrs=GetFileAttributesW(local);*cur=L'\\';
        if(attrs==INVALID_FILE_ATTRIBUTES || (attrs&(denied&~FILE_ATTRIBUTE_DIRECTORY)))return false;
    }
    DWORD attrs=GetFileAttributesW(local);
    if(attrs==INVALID_FILE_ATTRIBUTES || (attrs&denied))return false;
    struct Closer{ HANDLE h;~Closer(){if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);} };
    Closer file{CreateFileW(local,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,
             FILE_FLAG_OPEN_REPARSE_POINT|FILE_FLAG_SEQUENTIAL_SCAN,nullptr)};
    if(file.h==INVALID_HANDLE_VALUE)return false;
    BY_HANDLE_FILE_INFORMATION info{};
    if(!GetFileInformationByHandle(file.h,&info)||(info.dwFileAttributes&denied)||info.nFileSizeHigh||
         info.nFileSizeLow<24||info.nFileSizeLow>24*1024*1024)return false;
    vector<BYTE> bytes(info.nFileSizeLow);
    DWORD got=0;
    if(!ReadFile(file.h,bytes.data(),info.nFileSizeLow,&got,nullptr)||got!=info.nFileSizeLow)return false;
    return decodeWallpaper(bytes.data(),bytes.size(),sw,sh,out);
}
} // namespace porosha
