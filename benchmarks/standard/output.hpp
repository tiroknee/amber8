#pragma once
#include <sdl3/display.hpp>

// The same texture format, dirty rectangles and viewport as the native showroom.
struct Output {
    struct Video {
        Video() { amber8::sdl::require(SDL_Init(SDL_INIT_VIDEO)); }
        ~Video() { SDL_Quit(); }
    } video;
    amber8::sdl::Display display;
    double upload = 0, compose = 0, present = 0;
    std::uint64_t pixels = 0;
    int vsync = 0;

    explicit Output(bool sync) : display("Amber8 benchmark",640,360,1,true,sync) {
        amber8::sdl::require(SDL_GetRenderVSync(display.output(),&vsync));
        if (vsync != int(sync)) throw std::runtime_error("Unexpected VSync mode");
    }

    void submit(amber8::Canvas& canvas) {
        if (canvas.pending().empty()) throw std::runtime_error("Missing frame");
        canvas.present([&](const std::uint32_t* data, const amber8::DirtyRegions& regions) {
            auto a = Clock::now();
            for (auto r : regions) {
                SDL_Rect area{r.x,r.y,r.width,r.height};
                display.upload(data,&area);
            }
            auto b = Clock::now();
            display.compose();
            auto c = Clock::now();
            display.present();
            auto d = Clock::now();
            upload += duration<double,std::milli>(b-a).count();
            compose += duration<double,std::milli>(c-b).count();
            present += duration<double,std::milli>(d-c).count();
            return true;
        });
    }

    void reset() {
        upload = compose = present = 0;
        pixels = display.uploadedPixels;
    }

    void report(int count) const {
        int w,h;
        amber8::sdl::require(SDL_GetRenderOutputSize(display.output(),&w,&h));
        auto mode = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(display.handle()));
        amber8::sdl::require(mode != nullptr);
        int divisor = std::max(1,count);
        std::printf("\"driver\":\"%s\",\"renderer\":\"%s\",\"output\":[%d,%d],"
                    "\"hz\":%.3f,\"vsync\":%d,\"upload_pct\":%.3f,\"upload_ms\":%.4f,"
                    "\"compose_ms\":%.4f,\"present_ms\":%.4f,",
                    SDL_GetCurrentVideoDriver(),SDL_GetRendererName(display.output()),w,h,
                    mode->refresh_rate,vsync,(display.uploadedPixels-pixels)*100./(640*360*divisor),
                    upload/divisor,compose/divisor,present/divisor);
    }
};
