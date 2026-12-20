#pragma once
#include <SDL3/SDL.h>
#include <amber8/menu.hpp>
#include <memory>
#include <optional>
#include <stdexcept>

namespace amber8::sdl {
inline void require(bool ok) {
    if (!ok) throw std::runtime_error(SDL_GetError());
}

inline std::optional<Key> translate(SDL_Keycode key, SDL_Keymod mods) {
    switch (key) {
    case SDLK_LEFT: return Key::left;
    case SDLK_RIGHT: return Key::right;
    case SDLK_UP: return Key::up;
    case SDLK_DOWN: return Key::down;
    case SDLK_TAB: return (mods & SDL_KMOD_SHIFT) ? Key::backTab : Key::tab;
    case SDLK_HOME: return Key::home;
    case SDLK_END: return Key::end;
    case SDLK_RETURN: case SDLK_KP_ENTER: return Key::enter;
    case SDLK_SPACE: return Key::space;
    case SDLK_ESCAPE: return Key::escape;
    default: return {};
    }
}

// Use display pixels, including on high-DPI hosts. Only shrink for undersized outputs.
inline SDL_Rect viewport(int w,int h,int width,int height) {
    int scale=std::min(w/width,h/height);
    int x=width*scale,y=height*scale;
    if (!scale) {
        double ratio=std::min(double(w)/width,double(h)/height);
        x=int(width*ratio); y=int(height*ratio);
    }
    return {(w-x)/2,(h-y)/2,x,y};
}

class Display {
    int width,height;
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window;
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer;
    std::unique_ptr<SDL_Texture,decltype(&SDL_DestroyTexture)> texture{nullptr,SDL_DestroyTexture};
public:
    unsigned uploads=0, presents=0;
    Display(const char* name,int w,int h,int scale,bool fullscreen,bool sync)
        : width(w),height(h),
          window(SDL_CreateWindow(name,w*scale,h*scale,SDL_WINDOW_RESIZABLE |
                 SDL_WINDOW_HIGH_PIXEL_DENSITY | (fullscreen?SDL_WINDOW_FULLSCREEN:0)),SDL_DestroyWindow),
          renderer(window ? SDL_CreateRenderer(window.get(),nullptr) : nullptr,SDL_DestroyRenderer) {
        require(window && renderer);
        require(SDL_SetWindowMinimumSize(window.get(),width,height));
        if (!SDL_SetRenderVSync(renderer.get(),sync?1:0))
            SDL_Log("VSync request unsupported: %s",SDL_GetError());
        reset();
    }
    SDL_Window* handle() const { return window.get(); }
    SDL_Renderer* output() const { return renderer.get(); }
    void reset() {
        texture.reset(SDL_CreateTexture(output(),SDL_PIXELFORMAT_XRGB8888,
                      SDL_TEXTUREACCESS_STREAMING,width,height));
        require(texture && SDL_SetTextureScaleMode(texture.get(),SDL_SCALEMODE_NEAREST)
                && SDL_SetTextureBlendMode(texture.get(),SDL_BLENDMODE_NONE));
    }
    std::uint64_t uploadedPixels=0;
    void upload(const Color* pixels,const SDL_Rect* area=nullptr) {
        if (area) pixels+=area->y*width+area->x;
        require(SDL_UpdateTexture(texture.get(),area,pixels,width*sizeof(Color)));
        uploadedPixels+=area ? area->w*area->h : width*height;
        ++uploads;
    }
    void clear() {
        require(SDL_SetRenderDrawColor(output(),0,0,0,255) && SDL_RenderClear(output()));
    }
    void compose(const SDL_Point* cursor=nullptr) {
        int w,h;
        require(SDL_GetRenderOutputSize(output(),&w,&h));
        auto v=viewport(w,h,width,height);
        SDL_FRect dst{float(v.x),float(v.y),float(v.w),float(v.h)};
        clear();
        require(SDL_RenderTexture(output(),texture.get(),nullptr,&dst));
        if (cursor) {
            float x=dst.x+cursor->x*dst.w/width, y=dst.y+cursor->y*dst.h/height;
            require(SDL_SetRenderDrawColor(output(),255,255,255,255) &&
                    SDL_RenderLine(output(),x-5,y,x+5,y) && SDL_RenderLine(output(),x,y-5,x,y+5));
        }
    }
    void present() {
        require(SDL_RenderPresent(output()));
        ++presents;
    }
};
}
