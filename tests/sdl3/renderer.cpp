#include <sdl3/display.hpp>
#include <cstdio>
#include <vector>

namespace host=amber8::sdl;
namespace backend=amber8::sdl::detail;
using host::Renderer;
using host::require;

static void check(bool ok,const char* message) {
    if (!ok) throw std::runtime_error(message);
}

static void selection() {
    check(backend::preferGLES("kmsdrm","Raspberry Pi Zero W Rev 1.1"),"missing Zero W preference");
    check(!backend::preferGLES("dummy","Raspberry Pi Zero W Rev 1.1"),"wrong video driver");
    for (auto model : {"","Raspberry Pi Zero 2 W Rev 1.0","Raspberry Pi 3 Model B Rev 1.2"})
        check(!backend::preferGLES("kmsdrm",model),"unvalidated preference");

    int calls=0;
    auto attempt=[&](const char* name) -> backend::Output {
        ++calls;
        if (name) throw std::runtime_error("simulated renderer or texture failure");
        return {{nullptr,SDL_DestroyRenderer},{nullptr,SDL_DestroyTexture}};
    };
    auto result=backend::selectOutput(Renderer::Automatic,true,attempt);
    check(result.fallback && calls==2,"automatic fallback");
    calls=0;
    check(!backend::selectOutput(Renderer::Automatic,false,attempt).fallback && calls==1,"automatic default");
    calls=0;
    check(!backend::selectOutput(Renderer::SystemDefault,true,attempt).fallback && calls==1,"system default");
    for (auto choice : {Renderer::OpenGLES2,Renderer::OpenGL,Renderer::Software}) {
        calls=0;
        bool failed=false;
        try { backend::selectOutput(choice,true,attempt); }
        catch (const std::runtime_error&) { failed=true; }
        check(failed && calls==1,"explicit selection silently fell back");
    }
}

static void automatic() {
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window{
        SDL_CreateWindow("Automatic",1280,720,SDL_WINDOW_RESIZABLE),SDL_DestroyWindow};
    require(bool(window));
    if (std::string_view(SDL_GetCurrentVideoDriver())=="dummy") {
        for (auto choice : {Renderer::OpenGL,Renderer::OpenGLES2}) {
            bool failed=false;
            try { backend::createOutput(window.get(),640,360,choice); }
            catch (const std::runtime_error&) { failed=true; }
            check(failed && !SDL_GetRenderer(window.get()),"unavailable driver left a renderer");
        }
        auto software=backend::createOutput(window.get(),640,360,Renderer::Software);
        check(!software.fallback,"software selection");
    }
    auto device=backend::createOutput(window.get(),640,360,Renderer::Automatic);
    auto renderer=device.renderer.get();
    auto name=SDL_GetRendererName(renderer);
    std::printf("Automatic %s %s fallback=%d\n",SDL_GetCurrentVideoDriver(),name,device.fallback);
    if (backend::preferGLES()) check(device.fallback || std::string_view(name)=="opengles2","preference");
    SDL_ScaleMode scale;
    SDL_BlendMode blend;
    auto t=device.texture.get();
    require(SDL_GetTextureScaleMode(t,&scale) && SDL_GetTextureBlendMode(t,&blend));
    check(scale==SDL_SCALEMODE_NEAREST && blend==SDL_BLENDMODE_NONE,"sampling or blend");
    std::vector<Uint32> image(640*360,0x185ac3);
    require(SDL_UpdateTexture(t,nullptr,image.data(),640*4));
    SDL_Rect rect{17,25,3,2};
    image[25*640+17]=0xf35701;
    image[26*640+19]=0x12ae68;
    require(SDL_UpdateTexture(t,&rect,image.data()+25*640+17,640*4));
    for (int pass=0;pass<2;++pass) {
        if (pass) {
            device.texture=backend::createTexture(renderer,640,360);
            t=device.texture.get();
            require(SDL_UpdateTexture(t,nullptr,image.data(),640*4));
        }
        int w=0,h=0;
        require(SDL_GetRenderOutputSize(renderer,&w,&h));
        auto v=host::viewport(w,h,640,360);
        int factor=v.w/640;
        check(factor>0,"requires at least 640x360");
        SDL_FRect dst{float(v.x),float(v.y),float(v.w),float(v.h)};
        require(SDL_SetRenderDrawColor(renderer,0,0,0,255) && SDL_RenderClear(renderer) &&
                SDL_RenderTexture(renderer,t,nullptr,&dst));
        using Surface=std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)>;
        Surface raw{SDL_RenderReadPixels(renderer,nullptr),SDL_DestroySurface};
        require(bool(raw));
        Surface out{SDL_ConvertSurface(raw.get(),SDL_PIXELFORMAT_XRGB8888),SDL_DestroySurface};
        require(out && out->w==w && out->h==h);
        for (int y=0;y<h;++y) {
            auto row=reinterpret_cast<const Uint32*>(static_cast<Uint8*>(out->pixels)+out->pitch*y);
            for (int x=0;x<w;++x) {
                bool in=x>=v.x && x<v.x+v.w && y>=v.y && y<v.y+v.h;
                Uint32 expected=in ? image[(y-v.y)/factor*640+(x-v.x)/factor] : 0;
                check((row[x]&0xffffff)==expected,"partial or reset readback");
            }
        }
        require(SDL_RenderPresent(renderer));
    }
}

int main() {
    try {
        selection();
        require(SDL_Init(SDL_INIT_VIDEO));
        automatic();
        host::Display legacy("Legacy",640,360,2,false,false);
        std::printf("Legacy %s\n",SDL_GetRendererName(legacy.output()));
        legacy.reset();
    } catch (const std::exception& e) {
        std::fprintf(stderr,"%s\n",e.what());
        SDL_Quit();
        return 1;
    }
    SDL_Quit();
}
