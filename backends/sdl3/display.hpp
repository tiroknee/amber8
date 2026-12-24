#pragma once
#include <SDL3/SDL.h>
#include "input.hpp"
#include "options.hpp"
#include <limits>
#include <type_traits>
#include <cstdio>
#include <memory>
#include <string_view>
#include <utility>
#include <optional>
#include <stdexcept>

namespace amber8 {
class Effects;
namespace detail {
// Access the caller's dirty queue without generating application repaint requests.
struct Submission {
    static void refresh(Canvas& c) { c.requestFullUpload(); }
    template<class Filter> static Canvas& canvas(Filter& f) { return f.source_; }
};
}
}

namespace amber8::sdl {
inline void require(bool ok) {
    if (!ok) throw std::runtime_error(SDL_GetError());
}

// Use display pixels, including on high-DPI hosts. Only shrink for undersized outputs.
inline SDL_Rect viewport(int w,int h,int width,int height) {
    auto r=Viewport::fit({width,height},{w,h}).bounds;
    return {r.x,r.y,r.width,r.height};
}



namespace detail {
using RendererPtr=std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)>;
using TexturePtr=std::unique_ptr<SDL_Texture,decltype(&SDL_DestroyTexture)>;

// A missing or unknown board identifier always leaves selection to SDL.
inline bool preferGLES(std::string_view video, std::string_view model) {
    return video=="kmsdrm" && model=="Raspberry Pi Zero W Rev 1.1";
}

inline bool preferGLES() {
#if defined(__linux__)
    auto video=SDL_GetCurrentVideoDriver();
    if (!video || std::string_view(video)!="kmsdrm") return false;
    char model[128]{};
    auto file=std::fopen("/proc/device-tree/model","rb");
    if (!file) return false;
    auto n=std::fread(model,1,sizeof(model)-1,file);
    std::fclose(file);
    return n && preferGLES(video,model);
#else
    return false;
#endif
}

inline TexturePtr createTexture(SDL_Renderer* renderer,int width,int height) {
    TexturePtr texture{SDL_CreateTexture(renderer,SDL_PIXELFORMAT_XRGB8888,
                        SDL_TEXTUREACCESS_STREAMING,width,height),SDL_DestroyTexture};
    require(texture && SDL_SetTextureScaleMode(texture.get(),SDL_SCALEMODE_NEAREST)
            && SDL_SetTextureBlendMode(texture.get(),SDL_BLENDMODE_NONE));
    return texture;
}

struct Output {
    RendererPtr renderer;
    TexturePtr texture;
    bool fallback=false;
};

// Destroy a failed renderer and its texture before retrying on the same window.
template<class Create>
Output selectOutput(Renderer request,bool prefer,Create create) {
    switch (request) {
    case Renderer::Automatic:
        if (prefer) {
            try { return create("opengles2"); }
            catch (const std::runtime_error&) {
                auto output=create(nullptr);
                output.fallback=true;
                return output;
            }
        }
        return create(nullptr);
    case Renderer::SystemDefault: return create(nullptr);
    case Renderer::OpenGLES2: return create("opengles2");
    case Renderer::OpenGL: return create("opengl");
    case Renderer::Software: return create("software");
    }
    throw std::invalid_argument("Unknown SDL renderer");
}

inline Output createOutput(SDL_Window* window,int width,int height,Renderer request) {
    require(window!=nullptr);
    return selectOutput(request,request==Renderer::Automatic && preferGLES(),
        [&](const char* name) {
            RendererPtr renderer{SDL_CreateRenderer(window,name),SDL_DestroyRenderer};
            require(bool(renderer));
            auto actual=SDL_GetRendererName(renderer.get());
            require(actual!=nullptr);
            if (name && std::string_view(actual)!=name)
                throw std::runtime_error("SDL selected an unexpected renderer");
            auto texture=createTexture(renderer.get(),width,height);
            return Output{std::move(renderer),std::move(texture)};
        });
}
} // namespace detail

class Display {
    using Status=DisplayStatus;
    using Error=DisplayError;
    struct Video {
        Video() { require(SDL_InitSubSystem(SDL_INIT_VIDEO)); }
        Video(const Video&)=delete;
        ~Video() { SDL_QuitSubSystem(SDL_INIT_VIDEO); }
    };
    struct Timer {
        std::optional<std::uint64_t>& total;
        Uint64 start;
        explicit Timer(std::optional<std::uint64_t>& t) : total(t),start(t ? SDL_GetTicksNS() : 0) {}
        ~Timer() { if (total) *total+=SDL_GetTicksNS()-start; }
    };
    Size logical;
    DisplayOptions options;
    // Moving a Display must also release the old resources in reverse order.
    struct Resources {
        Video video;
        std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window;
        detail::Output device;
        Resources(const char* title,Size size,Size initial,const DisplayOptions& o)
            : window(open(title,initial,o),SDL_DestroyWindow),
              device(detail::createOutput(window.get(),size.width,size.height,o.renderer)) {}
    };
    std::unique_ptr<Resources> resources;
    DisplayStats totals;
    bool redraw=true, hidden=false, resetPending=false, lost=false;
    const void* resident=nullptr; // Identity only. Never dereferenced.
    bool filtered=false;
    Size lastOutput{};
    int callCost=0;

    static Size checked(Size size) {
        if (size.width<=0 || size.height<=0) throw std::invalid_argument("Invalid display size");
        return size;
    }
    static Size checkedLogical(Size size) {
        if (size.width>std::numeric_limits<int>::max()/int(sizeof(std::uint32_t)))
            throw std::invalid_argument("Texture pitch exceeds SDL limits");
        return checked(size);
    }
    static DisplayOptions legacyOptions(int w,int h,int scale,bool full,bool sync) {
        checked({w,h});
        if (scale<=0 || std::max(w,h)>std::numeric_limits<int>::max()/scale)
            throw std::invalid_argument("Invalid display scale");
        DisplayOptions o;
        o.windowSize=Size{w*scale,h*scale};
        o.fullscreen=full;
        o.vsync=sync ? VSync::Enabled : VSync::Disabled;
        o.renderer=Renderer::SystemDefault;
        return o;
    }
    static SDL_Window* open(const char* title,Size size,const DisplayOptions& o) {
        SDL_WindowFlags flags=SDL_WINDOW_RESIZABLE;
        if (o.highDPI) flags|=SDL_WINDOW_HIGH_PIXEL_DENSITY;
        if (o.fullscreen) flags|=SDL_WINDOW_FULLSCREEN;
        return SDL_CreateWindow(title,size.width,size.height,flags);
    }
    Display(const char* title,Size size,DisplayOptions o,bool legacy)
        : logical(checkedLogical(size)),options(o),
          resources(std::make_unique<Resources>(title,size,checked(o.windowSize.value_or(size)),o)) {
        if (!o.allowDownscale) require(SDL_SetWindowMinimumSize(handle(),size.width,size.height));
        if (o.collectTimings) totals.uploadNs=totals.composeNs=totals.presentNs=0;
        if (legacy) {
            if (!SDL_SetRenderVSync(output(),o.vsync==VSync::Enabled ? 1 : 0))
                SDL_Log("VSync request unsupported: %s",SDL_GetError());
        } else {
            if (o.fullscreen && !fullscreen() && (!SDL_SyncWindow(handle()) || !fullscreen()))
                throw std::runtime_error("Fullscreen startup was not confirmed");
            auto result=setVSync(o.vsync);
            if (!result) throw std::runtime_error(result.message());
        }
        configureCost();
    }
    void configureCost() {
        // M4 KMSDRM fragmentation costs were higher than software copies.
        callCost=std::string_view(SDL_GetCurrentVideoDriver())=="kmsdrm" ? 1024 : 32;
    }
    Size dimensions() const {
        Size s{};
        if (!output() || !SDL_GetRenderOutputSize(output(),&s.width,&s.height)) return {};
        return s;
    }
    Size windowSize() const {
        Size s{};
        SDL_GetWindowSize(handle(),&s.width,&s.height);
        return s;
    }
    Viewport view(Size s) const { return detail::fit(logical,s,options.scaleMode); }
    std::optional<int> interval() const {
        int value;
        if (!output() || !SDL_GetRenderVSync(output(),&value)) return {};
        return value;
    }

    void update(const std::uint32_t* pixels,const SDL_Rect* area) {
        Timer timer(totals.uploadNs);
        auto w=logical.width,h=logical.height;
        if (area) pixels+=std::size_t(area->y)*w+area->x;
        require(SDL_UpdateTexture(resources->device.texture.get(),area,pixels,w*sizeof(std::uint32_t)));
        const auto n=area ? std::uint64_t(area->w)*area->h : std::uint64_t(w)*h;
        uploadedPixels+=n;
        ++uploads;
        ++totals.uploads;
        totals.uploadedPixels+=n;
        if (n==std::uint64_t(w)*h) ++totals.fullUploads;
        else ++totals.partialUploads;
    }
    void draw(Rect r,const SDL_Point* cursor) {
        Timer timer(totals.composeNs);
        SDL_FRect dst{float(r.x),float(r.y),float(r.width),float(r.height)};
        clear();
        require(SDL_RenderTexture(output(),resources->device.texture.get(),nullptr,&dst));
        if (cursor) {
            float x=dst.x+cursor->x*dst.w/logical.width, y=dst.y+cursor->y*dst.h/logical.height;
            require(SDL_SetRenderDrawColor(output(),255,255,255,255) &&
                    SDL_RenderLine(output(),x-5,y,x+5,y) && SDL_RenderLine(output(),x,y-5,x,y+5));
        }
    }
    void restoreDevice() {
        if (lost) {
            resources->device.texture.reset();
            resources->device.renderer.reset();
            resources->device=detail::createOutput(handle(),logical.width,logical.height,options.renderer);
            auto result=setVSync(options.vsync);
            if (!result) throw std::runtime_error(result.message());
            configureCost();
        } else {
            resources->device.texture=detail::createTexture(output(),logical.width,logical.height);
        }
        resident=nullptr;
        lost=resetPending=false;
    }

    template<class Source>
    DisplayResult submit(Source& source,Canvas& canvas) {
        if (canvas.width()!=logical.width || canvas.height()!=logical.height)
            return {Error::InvalidSize,"Source and logical sizes differ"};
        if (minimized()) { redraw=true; return Status::Deferred; }
        constexpr bool effects=!std::is_same_v<Source,Canvas>;
        Error stage=Error::Texture;
        for (int attempt=0;attempt<2;++attempt) {
            try {
                if (lost || resetPending) {
                    stage=lost ? Error::Renderer : Error::Texture;
                    restoreDevice();
                    ++totals.recoveries;
                }
                const auto size=dimensions();
                if (size.empty()) { redraw=true; return Status::Deferred; }
                if (resident!=&source || filtered!=effects) amber8::detail::Submission::refresh(canvas);
                if (canvas.pending().empty() && !redraw &&
                    size.width==lastOutput.width && size.height==lastOutput.height)
                    return Status::Unchanged;

                auto show=[&] {
                    stage=Error::Presentation;
                    draw(view(size).bounds,nullptr);
                    present();
                };
                if (canvas.pending().empty()) show();
                else if (!source.present([&](const std::uint32_t* data,const DirtyRegions& dirty) {
                    stage=Error::Upload;
                    detail::UploadPlan plan(dirty,canvas.bounds(),callCost);
                    for (std::size_t i=0;i<plan.count;++i) {
                        auto r=plan.areas[i];
                        SDL_Rect area{r.x,r.y,r.width,r.height};
                        update(data,&area);
                    }
                    show(); // Commit the batch only after successful presentation.
                    return true;
                })) return {Error::InvalidSize,"Effects buffer does not match the source"};
                resident=&source;
                filtered=effects;
                lastOutput=size;
                redraw=false;
                return Status::Presented;
            } catch (const std::runtime_error& e) {
                resident=nullptr;
                resetPending=redraw=true;
                if (attempt) return {stage,e.what()};
            }
        }
        return {stage,"Display recovery failed"};
    }

public:
    unsigned uploads=0, presents=0;
    std::uint64_t uploadedPixels=0;
    Display(const char* title,Size size,DisplayOptions o={}) : Display(title,size,o,false) {}
    Display(const char* title,int w,int h,int scale,bool full,bool sync)
        : Display(title,{w,h},legacyOptions(w,h,scale,full,sync),true) {}
    SDL_Window* handle() const { return resources->window.get(); }
    SDL_Renderer* output() const { return resources->device.renderer.get(); }
    void reset() {
        resident=nullptr;
        redraw=true;
        resources->device.texture=detail::createTexture(output(),logical.width,logical.height);
        resetPending=false;
    }
    void upload(const std::uint32_t* pixels,const SDL_Rect* area=nullptr) {
        resident=nullptr;
        redraw=true;
        update(pixels,area);
    }
    void clear() {
        require(SDL_SetRenderDrawColor(output(),0,0,0,255) && SDL_RenderClear(output()));
    }
    void compose(const SDL_Point* cursor=nullptr) {
        Size size;
        require(SDL_GetRenderOutputSize(output(),&size.width,&size.height));
        draw(view(size).bounds,cursor);
    }
    void present() {
        Timer timer(totals.presentNs);
        require(SDL_RenderPresent(output()));
        ++presents;
        ++totals.presents;
    }
    DisplayResult present(Canvas& canvas) { return submit(canvas,canvas); }
    template<class T,std::enable_if_t<std::is_same_v<T,Effects>,int> = 0>
    DisplayResult present(T& effects) {
        return submit(effects,amber8::detail::Submission::canvas(effects));
    }

    DisplayResult setTitle(const char* title) {
        if (!title) return {Error::Window,"Missing window title"};
        if (auto current=SDL_GetWindowTitle(handle()); current && std::string_view(current)==title)
            return Status::Unchanged;
        if (!SDL_SetWindowTitle(handle(),title)) return {Error::Window,SDL_GetError()};
        return Status::Applied;
    }
    bool fullscreen() const { return SDL_GetWindowFlags(handle())&SDL_WINDOW_FULLSCREEN; }
    bool minimized() const { return hidden || (SDL_GetWindowFlags(handle())&SDL_WINDOW_MINIMIZED); }
    bool needsRedraw() const { return redraw; }
    DisplayResult setFullscreen(bool full) {
        if (fullscreen()==full) return Status::Unchanged;
        if (!SDL_SetWindowFullscreen(handle(),full)) return {Error::Window,SDL_GetError()};
        redraw=true;
        if (!SDL_SyncWindow(handle())) return {Error::Window,SDL_GetError()};
        if (fullscreen()!=full) return {Error::Unsupported,"Window manager rejected fullscreen change"};
        return Status::Applied;
    }
    DisplayResult toggleFullscreen() { return setFullscreen(!fullscreen()); }
    DisplayResult setVSync(VSync mode) {
        const int wanted=mode==VSync::Adaptive ? -1 : mode==VSync::Enabled ? 1 : 0;
        if (!output()) return {Error::Renderer,"Renderer unavailable"};
        if (interval()==wanted) { options.vsync=mode; return Status::Unchanged; }
        if (!SDL_SetRenderVSync(output(),wanted)) return {Error::Unsupported,SDL_GetError()};
        if (interval()!=wanted) return {Error::Unsupported,"Requested VSync was not confirmed"};
        options.vsync=mode;
        return Status::Applied;
    }
    DisplayResult handleEvent(const SDL_Event& e) {
        if (e.type>=SDL_EVENT_WINDOW_FIRST && e.type<=SDL_EVENT_WINDOW_LAST) {
            if (e.window.windowID!=SDL_GetWindowID(handle())) return Status::Unchanged;
            switch (e.type) {
            case SDL_EVENT_WINDOW_MINIMIZED: hidden=true; break;
            case SDL_EVENT_WINDOW_RESTORED: case SDL_EVENT_WINDOW_MAXIMIZED: hidden=false; break;
            case SDL_EVENT_WINDOW_EXPOSED: case SDL_EVENT_WINDOW_RESIZED:
            case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED: case SDL_EVENT_WINDOW_DISPLAY_CHANGED:
            case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED: case SDL_EVENT_WINDOW_ENTER_FULLSCREEN:
            case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN: break;
            default: return Status::Unchanged;
            }
        } else if (e.type==SDL_EVENT_RENDER_TARGETS_RESET || e.type==SDL_EVENT_RENDER_DEVICE_RESET ||
                   e.type==SDL_EVENT_RENDER_DEVICE_LOST) {
            if (e.render.windowID && e.render.windowID!=SDL_GetWindowID(handle())) return Status::Unchanged;
            if (e.type==SDL_EVENT_RENDER_DEVICE_LOST) lost=true;
            resetPending=true;
        } else return Status::Unchanged;
        redraw=true;
        return Status::Applied;
    }
    std::optional<Event> translate(const SDL_Event& event) const {
        if (SDL_GetWindowFromEvent(&event)!=handle()) return {};
        const auto size=dimensions();
        return detail::mappedInput(event,view(size),size,windowSize(),SDL_GetModState());
    }
    DisplayStats stats() const { return totals; }
    DisplayInfo info() const {
        DisplayInfo i;
        i.videoDriver=SDL_GetCurrentVideoDriver();
        if (output()) {
            if (auto name=SDL_GetRendererName(output())) i.actualRenderer=name;
        }
        i.requestedRenderer=options.renderer;
        i.fallback=resources->device.fallback;
        if (resources->device.texture) {
            auto props=SDL_GetTextureProperties(resources->device.texture.get());
            i.textureFormat=SDL_PixelFormat(SDL_GetNumberProperty(props,SDL_PROP_TEXTURE_FORMAT_NUMBER,0));
            i.textureAccess=SDL_TextureAccess(SDL_GetNumberProperty(props,SDL_PROP_TEXTURE_ACCESS_NUMBER,0));
        }
        i.logical=logical;
        i.window=windowSize();
        i.output=dimensions();
        i.viewport=view(i.output).bounds;
        i.scale=double(i.viewport.width)/logical.width;
        i.vsync=interval();
        return i;
    }
};
}
