// SDL3 submission costs only. Synthetic frame generation and readback are untimed.
#include <sdl3/display.hpp>
#include <algorithm>
#include <array>
#include <cstdio>
#include <ctime>
#include <string_view>
#include <vector>
#include <sys/resource.h>

namespace {
using amber8::sdl::require;
constexpr int W=640, H=360;
using Texture=std::unique_ptr<SDL_Texture,decltype(&SDL_DestroyTexture)>;
using Surface=std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)>;
using Image=std::vector<Uint32>;
struct Config {
    SDL_PixelFormat format;
    SDL_TextureAccess access;
    SDL_BlendMode blend=SDL_BLENDMODE_NONE;
    bool opaque=false;
};
struct Sample { Uint64 update, compose, present; };

void check(bool ok,const char* message) {
    if (!ok) throw std::runtime_error(message);
}

Texture texture(SDL_Renderer* renderer, Config c) {
    Texture t{SDL_CreateTexture(renderer,c.format,c.access,W,H),SDL_DestroyTexture};
    require(t && SDL_SetTextureBlendMode(t.get(),c.blend) &&
            SDL_SetTextureScaleMode(t.get(),SDL_SCALEMODE_NEAREST));
    auto props=SDL_GetTextureProperties(t.get());
    SDL_BlendMode blend;
    SDL_ScaleMode scale;
    require(props && SDL_GetTextureBlendMode(t.get(),&blend) && SDL_GetTextureScaleMode(t.get(),&scale));
    check(c.format==SDL_GetNumberProperty(props,SDL_PROP_TEXTURE_FORMAT_NUMBER,-1) &&
          c.access==SDL_GetNumberProperty(props,SDL_PROP_TEXTURE_ACCESS_NUMBER,-1) &&
          c.blend==blend && scale==SDL_SCALEMODE_NEAREST,"texture settings differ");
    return t;
}

void compose(SDL_Renderer* r, SDL_Texture* t) {
    int w,h;
    require(SDL_GetRenderOutputSize(r,&w,&h));
    auto v=amber8::sdl::viewport(w,h,W,H);
    SDL_FRect dst{float(v.x),float(v.y),float(v.w),float(v.h)};
    require(SDL_SetRenderDrawColor(r,0,0,0,255) && SDL_RenderClear(r) &&
            SDL_RenderTexture(r,t,nullptr,&dst));
}

void verify(SDL_Renderer* r,const Image& expected) {
    Surface raw{SDL_RenderReadPixels(r,nullptr),SDL_DestroySurface};
    require(bool(raw));
    Surface image{SDL_ConvertSurface(raw.get(),SDL_PIXELFORMAT_XRGB8888),SDL_DestroySurface};
    require(bool(image));
    auto v=amber8::sdl::viewport(image->w,image->h,W,H);
    int scale=v.w/W;
    check(scale>0,"requires at least 640x360");
    for (int y=0;y<image->h;++y) {
        auto row=reinterpret_cast<const Uint32*>(static_cast<Uint8*>(image->pixels)+image->pitch*y);
        for (int x=0;x<image->w;++x) {
            bool inside=x>=v.x && x<v.x+v.w && y>=v.y && y<v.y+v.h;
            auto color=inside ? expected[(y-v.y)/scale*W+(x-v.x)/scale] : 0u;
            check(((row[x]^color)&0xffffff)==0,"RGB readback mismatch");
        }
    }
}

void measure(SDL_Renderer* r,Config c,int parts,int trial,int frames) {
    auto t=texture(r,c);
    Image image(W*H);
    for (unsigned i=0;i<image.size();++i)
        image[i]=(i*2654435761u & 0xffffffu) | (c.opaque ? 0xff000000u : 0);
    require(SDL_UpdateTexture(t.get(),nullptr,image.data(),W*4));
    std::array<SDL_Rect,16> areas{};
    for (int i=0;i<parts;++i)
        areas[i]=parts==1 ? SDL_Rect{37,53,256,88} : SDL_Rect{37+64*(i%4),53+22*(i/4),64,22};
    std::array<Sample,300> samples;
    std::clock_t cpu=0;
    Uint64 start=0;
    for (int n=-(frames==300 ? 30 : 1);n<frames;++n) {
        if (!n) { cpu=std::clock(); start=SDL_GetTicksNS(); }
        // Mutate a different pixel in each region on every frame.
        for (int i=0;i<std::max(1,parts);++i) {
            SDL_Rect a=parts ? areas[i] : SDL_Rect{0,0,W,H};
            image[(a.y+(n+30)%a.h)*W+a.x+(n+30)%a.w]^=0xffffff;
        }
        SDL_PumpEvents();
        auto begin=SDL_GetTicksNS();
        if (!parts) require(SDL_UpdateTexture(t.get(),nullptr,image.data(),W*4));
        for (int i=0;i<parts;++i) {
            auto a=areas[i];
            require(SDL_UpdateTexture(t.get(),&a,image.data()+a.y*W+a.x,W*4));
        }
        auto updated=SDL_GetTicksNS();
        compose(r,t.get());
        auto composed=SDL_GetTicksNS();
        require(SDL_RenderPresent(r));
        auto end=SDL_GetTicksNS();
        if (n>=0) samples[n]={updated-begin,composed-updated,end-composed};
    }
    double elapsed=(SDL_GetTicksNS()-start)*1e-9;
    double percent=100.*(std::clock()-cpu)/CLOCKS_PER_SEC/elapsed;
    rusage usage{};
    require(getrusage(RUSAGE_SELF,&usage)==0);
#ifdef __APPLE__
    usage.ru_maxrss/=1024;
#endif
    compose(r,t.get());
    verify(r,image);
    t.reset();
    t=texture(r,c);
    require(SDL_UpdateTexture(t.get(),nullptr,image.data(),W*4));
    compose(r,t.get());
    verify(r,image);
    require(SDL_RenderPresent(r));
    std::printf("%d %s %s %d %d %d %.3f %ld",trial,c.format==SDL_PIXELFORMAT_XRGB8888?"X":"A",
        c.access==SDL_TEXTUREACCESS_STATIC?"static":"stream",parts,int(c.opaque),int(c.blend),percent,usage.ru_maxrss);
    for (int n=0;n<frames;++n) {
        auto s=samples[n];
        std::printf(" %llu,%llu,%llu",(unsigned long long)s.update,(unsigned long long)s.compose,
                    (unsigned long long)s.present);
    }
    std::puts("");
    std::fflush(stdout);
}

void run(const char* driver,int trial,SDL_WindowFlags flags) {
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window{
        SDL_CreateWindow("Amber8 renderer trials",1280,720,flags),
        SDL_DestroyWindow};
    require(bool(window));
    bool automatic=std::string_view(driver)=="default";
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer{
        SDL_CreateRenderer(window.get(),automatic ? nullptr : driver),SDL_DestroyRenderer};
    auto r=renderer.get();
    require(r && SDL_GetRendererName(r));
    check(automatic || std::string_view(SDL_GetRendererName(r))==driver,"driver mismatch");
    int sync=0,w=0,h=0;
    SDL_SetRenderVSync(r,0);
    require(SDL_GetRenderVSync(r,&sync) && SDL_GetRenderOutputSize(r,&w,&h));
    check(sync==0,"VSync still enabled");
    auto mode=SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window.get()));
    std::printf("# %s %s %d %d %.2f %d %d\n",SDL_GetCurrentVideoDriver(),SDL_GetRendererName(r),
                w,h,mode?mode->refresh_rate:0.,sync,SDL_GetVersion());
    std::fflush(stdout);
    for (int i=0;i<4;++i) {
        int id=(i+trial)%4;
        Config c{id&1 ? SDL_PIXELFORMAT_ARGB8888 : SDL_PIXELFORMAT_XRGB8888,
                 id&2 ? SDL_TEXTUREACCESS_STATIC : SDL_TEXTUREACCESS_STREAMING};
        for (int parts : {0,1,16}) measure(r,c,parts,trial,trial ? 300 : 2);
    }
    // Equal opaque input for the blending control. Real Canvas words have zero alpha.
    for (int i=0;i<2;++i) measure(r,{SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,
        (i+trial)%2 ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE,true},0,trial,trial ? 300 : 2);
}
}

int main(int argc,char** argv) {
    if ((argc!=3 && argc!=4) || argv[2][0]<'0' || argv[2][0]>'3' || argv[2][1]) return 2;
    SDL_WindowFlags flags=SDL_WINDOW_RESIZABLE;
    if (argc==4) {
        std::string_view mode=argv[3];
        if (mode=="hidden") flags|=SDL_WINDOW_HIDDEN;
        else if (mode=="fullscreen") flags=SDL_WINDOW_FULLSCREEN|SDL_WINDOW_HIGH_PIXEL_DENSITY;
        else return 2;
    }
    try {
        require(SDL_Init(SDL_INIT_VIDEO));
        run(argv[1],argv[2][0]-'0',flags);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"%s\n",e.what());
        SDL_Quit();
        return 1;
    }
    SDL_Quit();
}
