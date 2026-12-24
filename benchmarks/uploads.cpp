// Compare manual dirty regions, automatic submission and full uploads.
// Use a fresh process per trial. Verify the last complete image outside timing.
#include <amber8/sdl3.hpp>
#include <array>
#include <cstdio>
#include <cstdlib>
using namespace amber8;
using sdl::require;

static void paint(Canvas& c,int pattern,int n) {
    Color color{(n%2) ? 0x142536u : 0x789abcu};
    for (int i=0;i<16;++i) {
        switch (pattern) {
        case 0: c.rect({19+i*9,17,8,8},color); break;
        case 1: c.rect({(i%4)*160,(i/4)*90,8,8},color); break;
        case 2: c.rect({(i%4)*64,(i/4)*22,64,22},color); break;
        case 3: c.rect({0,i*22,640,22},color); break;
        }
    }
}
static void verify(sdl::Display& d, Canvas& c) {
    d.compose();
    using SurfacePtr=std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)>;
    SurfacePtr raw{SDL_RenderReadPixels(d.output(),nullptr),SDL_DestroySurface};
    require(bool(raw));
    SurfacePtr image{SDL_ConvertSurface(raw.get(),SDL_PIXELFORMAT_XRGB8888),SDL_DestroySurface};
    require(image && image->w==1280 && image->h==720);
    for (int y=0;y<720;++y) {
        auto row=reinterpret_cast<Uint32*>(static_cast<Uint8*>(image->pixels)+image->pitch*y);
        for (int x=0;x<1280;++x)
            if ((row[x]&0xffffff)!=c.data()[y/2*640+x/2]) throw std::runtime_error("Readback mismatch");
    }
}
int main(int argc,char** argv) {
    if (argc!=2) return 2;
    int trial=std::atoi(argv[1]);
    if (trial<1 || trial>3) return 2;
    sdl::DisplayOptions o;
    o.collectTimings=true;
    o.windowSize=Size{1280,720};
    o.renderer=sdl::Renderer::Software;
    sdl::Display d("Uploads",{640,360},o);
    for (int pattern=0;pattern<4;++pattern) for (int index=0;index<3;++index) {
        int mode=(index+trial)%3;
        Canvas c;
        c.clear(Color{0xabcdef});
        require(bool(d.present(c)));
        std::array<Uint64,300> samples;
        sdl::DisplayStats start;
        for (int n=-30;n<300;++n) {
            paint(c,pattern,n);
            if (n==0) start=d.stats();
            auto begin=SDL_GetTicksNS();
            if (mode==1) {
                if (d.present(c).status()!=sdl::DisplayStatus::Presented) return 1;
            } else c.present([&](auto data, const auto& dirty) {
                if (mode==2) d.upload(data);
                else for (auto r:dirty) {
                    SDL_Rect a{r.x,r.y,r.width,r.height};
                    d.upload(data,&a);
                }
                d.compose();
                d.present();
                return true;
            });
            if (n>=0) samples[n]=SDL_GetTicksNS()-begin;
        }
        auto end=d.stats();
        if (end.presents-start.presents!=300) return 1;
        verify(d,c);
        std::printf("%d %d %d %llu %llu %llu",trial,pattern,mode,
                    (unsigned long long)(end.uploads-start.uploads),
                    (unsigned long long)(end.uploadedPixels-start.uploadedPixels),
                    (unsigned long long)(*end.uploadNs-*start.uploadNs));
        for (auto ns:samples) std::printf(" %llu",(unsigned long long)ns);
        std::puts("");
        std::fflush(stdout);
    }
}
