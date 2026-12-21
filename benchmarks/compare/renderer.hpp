#pragma once
#include <amber8/menu.hpp>
#include <amber8/sprite.hpp>
#include <amber8/invalidation.hpp>
#include <stdexcept>
using Pixel = std::uint32_t;

#if defined(RAW_SDL)
#include <SDL3/SDL.h>
struct Renderer {
    SDL_Surface* surface = SDL_CreateSurface(640,360,SDL_PIXELFORMAT_XRGB8888);
    Renderer() {
        if (!surface || surface->pitch != 2560) throw std::runtime_error(SDL_GetError());
    }
    ~Renderer() { SDL_DestroySurface(surface); }
    const Pixel* data() const { return static_cast<const Pixel*>(surface->pixels); }
    void rect(amber8::Rect box,amber8::Color c) {
        auto [x,y,w,h]=box;
        SDL_Rect r{x,y,w,h};
        if (!SDL_FillSurfaceRect(surface,&r,c.value())) throw std::runtime_error(SDL_GetError());
    }
};
#elif defined(LV_SW)
#include <lvgl.h>
#include <src/draw/lv_draw_private.h>
#include <src/draw/sw/lv_draw_sw.h>
struct Renderer {
    std::vector<Pixel> pixels = std::vector<Pixel>(640*360);
    lv_draw_buf_t buf{};
    lv_layer_t layer{};
    lv_draw_unit_t unit{};
    lv_draw_fill_dsc_t fill{};
    Renderer() {
        lv_init();
        layer.color_format = LV_COLOR_FORMAT_XRGB8888;
        if (lv_draw_buf_init(&buf,640,360,layer.color_format,2560,pixels.data(),921600)!=LV_RESULT_OK)
            throw std::runtime_error("LVGL buffer");
        layer.draw_buf=&buf;
        layer.buf_area={0,0,639,359};
        unit.target_layer=&layer;
        unit.clip_area=&layer.buf_area;
        fill.opa=LV_OPA_COVER;
    }
    const Pixel* data() const { return pixels.data(); }
    void rect(amber8::Rect box,amber8::Color c) {
        auto [x,y,w,h]=box;
        lv_area_t area{x,y,x+w-1,y+h-1};
        fill.color=lv_color_hex(c.value());
        lv_draw_sw_fill(&unit,&fill,&area);
    }
};
#else
using Renderer = amber8::Canvas;
#endif

// Same uppercase Amber8 Font rasterization for all three rectangle backends.
// Font derived from Phosphor a2bdb4f (MIT, include/amber8/LICENSE).
inline void label(Renderer& out,int x,int y,std::string_view s,amber8::Color color) {
#ifdef NATIVE_TEXT
    out.text(s, amber8::Point{x, y}, amber8::TextStyle{amber8::Scale{2}, color});
    return;
#endif
#ifdef RAW_SDL
    SDL_Rect batch[64*7*3];
    int count=0;
    if (s.size()>64) throw std::length_error("label");
#endif
    for (char ch:s) {
        auto bits=amber8::font::glyph[amber8::font::chars.find(ch)];
        for (int row=0;row<7;++row) {
            int start=-1;
            for (int col=0;col<=5;++col) {
                if (col<5 && (bits & (1ULL<<((6-row)*8+4-col)))) {
                    if (start<0) start=col;
                } else if (start>=0) {
#ifdef RAW_SDL
                    batch[count++]={x+2*start,y+2*row,2*(col-start),2};
#else
                    out.rect({x+2*start,y+2*row,2*(col-start),2},color);
#endif
                    start=-1;
                }
            }
        }
        x+=12;
    }
#ifdef RAW_SDL
    if (count && !SDL_FillSurfaceRects(out.surface,batch,count,color.value()))
        throw std::runtime_error(SDL_GetError());
#endif
}
