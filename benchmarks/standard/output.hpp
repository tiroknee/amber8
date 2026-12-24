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

#ifdef STANDARD_AUTOMATIC
    amber8::sdl::DisplayStats start;
    static amber8::sdl::DisplayOptions options(bool sync) {
        amber8::sdl::DisplayOptions o;
        o.windowSize=amber8::Size{1280,720};
        o.vsync=sync ? amber8::sdl::VSync::Enabled : amber8::sdl::VSync::Disabled;
        o.collectTimings=true;
        return o;
    }
    explicit Output(bool sync) : display("Amber8 benchmark",{640,360},options(sync)) {
#elif defined(STANDARD_HDMI)
    explicit Output(bool sync) : display("Amber8 benchmark",640,360,2,false,sync) {
#else
    explicit Output(bool sync) : display("Amber8 benchmark",640,360,1,true,sync) {
#endif
        amber8::sdl::require(SDL_GetRenderVSync(display.output(),&vsync));
        if (vsync != int(sync)) throw std::runtime_error("Unexpected VSync mode");
    }

    void submit(amber8::Canvas& canvas) {
        if (canvas.pending().empty()) throw std::runtime_error("Missing frame");
#ifdef STANDARD_AUTOMATIC
        auto result=display.present(canvas);
        if (result.status()!=amber8::sdl::DisplayStatus::Presented)
            throw std::runtime_error(result ? "Expected presentation" : result.message());
#else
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
#endif
    }

    void reset() {
        upload = compose = present = 0;
        pixels = display.uploadedPixels;
#ifdef STANDARD_AUTOMATIC
        start=display.stats();
#endif
    }

    void report(int count) const {
        int w,h;
        amber8::sdl::require(SDL_GetRenderOutputSize(display.output(),&w,&h));
        auto mode = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(display.handle()));
        amber8::sdl::require(mode != nullptr);
        int divisor = std::max(1,count);
#ifdef STANDARD_AUTOMATIC
        auto end=display.stats();
        if (end.presents-start.presents!=std::uint64_t(count)) throw std::runtime_error("Wrong frame count");
        double upload=(*end.uploadNs-*start.uploadNs)/1e6;
        double compose=(*end.composeNs-*start.composeNs)/1e6;
        double present=(*end.presentNs-*start.presentNs)/1e6;
#endif
#ifdef STANDARD_HDMI
        std::printf("\"sdl\":%d,\"uploaded_pixels\":%llu,",SDL_GetVersion(),
                    static_cast<unsigned long long>(display.uploadedPixels-pixels));
#endif
        std::printf("\"driver\":\"%s\",\"renderer\":\"%s\",\"output\":[%d,%d],"
                    "\"hz\":%.3f,\"vsync\":%d,\"upload_pct\":%.3f,\"upload_ms\":%.4f,"
                    "\"compose_ms\":%.4f,\"present_ms\":%.4f,",
                    SDL_GetCurrentVideoDriver(),SDL_GetRendererName(display.output()),w,h,
                    mode->refresh_rate,vsync,(display.uploadedPixels-pixels)*100./(640*360*divisor),
                    upload/divisor,compose/divisor,present/divisor);
    }
};
