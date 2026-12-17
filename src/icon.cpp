#define GAMESHARK_ART
#include "art.hpp"

static bool write_texture(const char* output,const void* pixels,size_t bytes) {
    FILE* f=fopen(output,"wb");
    if(!f)return false;
    size_t n=fwrite(pixels,1,bytes,f);
    return fclose(f)==0 && n==bytes;
}

// Render the supplied JPEG through the same circular viewport as the other
// phone tiles. Its outer rim starts 35 pixels in. Keep the sampling footprint
// just inside the rim so the white JPEG corners can't bleed into the tile.
static int export_tile(const char* output) {
    Bitmap art(L"assets/gameshark.jpeg");
    if(art.GetLastStatus()!=Ok || art.GetWidth()!=2048 || art.GetHeight()!=2048) {
        fputs("Expected the 2048px GameShark artwork in assets/gameshark.jpeg\n",stderr);
        return 1;
    }
    static uint32_t bgra[256*256];
    static uint8_t rgba[256*256*4];
    Bitmap tile(256,256,256*4,PixelFormat32bppARGB,(BYTE*)bgra);
    {
        Graphics g(&tile);
        g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
        g.SetPixelOffsetMode(PixelOffsetModeHalf);
        constexpr int inset=42, side=2048-2*inset;
        if(g.DrawImage(&art,Rect(0,0,256,256),inset,inset,side,side,UnitPixel)!=Ok) return 2;
    }
    for(int y=0;y<256;++y) for(int x=0;x<256;++x) {
        int i=y*256+x;
        float a=128.25f-std::hypot(x-127.5f,y-127.5f);
        unsigned alpha=(unsigned)(255*(a<0?0:a>1?1:a));
        uint32_t p=alpha ? bgra[i]&0xffffff : 0;
        bgra[i]=p|(alpha<<24);
        rgba[4*i]=(uint8_t)(p>>16);
        rgba[4*i+1]=(uint8_t)(p>>8);
        rgba[4*i+2]=(uint8_t)p;
        rgba[4*i+3]=(uint8_t)alpha;
    }
    if(!png(tile,L"build/GameShark.png"))return 3;
    return write_texture(output,rgba,sizeof rgba) ? 0 : 4;
}

// Scale the full-bleed scene once at build time. Mirrored edge sampling keeps
// the left and right edges opaque while the bicubic filter downsamples.
static int export_banner(const char* output) {
    Bitmap source(L"assets/hero.png");
    constexpr int w=864,h=360;
    if(source.GetLastStatus()!=Ok || !source.GetHeight() ||
       std::abs(double(source.GetWidth())/source.GetHeight()-double(w)/h)>0.01) {
        fputs("Expected a panoramic 12:5 banner in assets/hero.png\n",stderr);
        return 5;
    }
    static uint32_t pixels[w*h];
    Bitmap banner(w,h,w*4,PixelFormat32bppARGB,(BYTE*)pixels);
    {
        Graphics g(&banner);
        g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
        g.SetPixelOffsetMode(PixelOffsetModeHalf);
        ImageAttributes edges;
        edges.SetWrapMode(WrapModeTileFlipXY);
        if(g.DrawImage(&source,Rect(0,0,w,h),0,0,(int)source.GetWidth(),
                       (int)source.GetHeight(),UnitPixel,&edges)!=Ok)return 6;
    }
    return write_texture(output,pixels,sizeof pixels) ? 0 : 7;
}

int main(int argc,char**argv) {
    if(argc!=3) return 1;
    ULONG_PTR token=0; GdiplusStartupInput start;
    if(GdiplusStartup(&token,&start,nullptr)!=Ok) return 1;
    int status=export_tile(argv[1]);
    if(!status)status=export_banner(argv[2]);
    GdiplusShutdown(token);
    return status;
}
