#pragma once
#include <SDL3/SDL.h>
#include <amber8/canvas.hpp>
#include <amber8/viewport.hpp>
#include <optional>
#include <string>

namespace amber8::sdl {
enum class Renderer { Automatic, SystemDefault, OpenGLES2, OpenGL, Software };
enum class ScaleMode { Integer, Proportional };
enum class VSync { Disabled, Enabled, Adaptive };
enum class DisplayStatus { Applied, Presented, Unchanged, Deferred, Failed };
enum class DisplayError { None, InvalidSize, Unsupported, Window, Renderer, Texture, Upload, Presentation };

struct DisplayOptions {
    std::optional<Size> windowSize{};
    ScaleMode scaleMode=ScaleMode::Integer;
    bool allowDownscale=false, highDPI=true, fullscreen=false;
    Renderer renderer=Renderer::Automatic;
    VSync vsync=VSync::Disabled;
    bool collectTimings=false;
};

class DisplayResult {
    DisplayStatus status_;
    DisplayError error_=DisplayError::None;
    std::string message_;
public:
    DisplayResult(DisplayStatus status) : status_(status) {}
    DisplayResult(DisplayError error,const char* message)
        : status_(DisplayStatus::Failed),error_(error),
          message_(message && *message ? message : "SDL operation failed") {}
    explicit operator bool() const { return status_!=DisplayStatus::Failed; }
    DisplayStatus status() const { return status_; }
    DisplayError error() const { return error_; }
    const std::string& message() const { return message_; }
};

struct DisplayInfo {
    std::string videoDriver, actualRenderer;
    Renderer requestedRenderer=Renderer::Automatic;
    bool fallback=false;
    SDL_PixelFormat textureFormat=SDL_PIXELFORMAT_UNKNOWN;
    SDL_TextureAccess textureAccess=SDL_TEXTUREACCESS_STREAMING;
    Size logical{}, window{}, output{};
    Rect viewport{};
    double scale=0;
    std::optional<int> vsync; // SDL interval, including -1 for adaptive
};

struct DisplayStats {
    std::uint64_t presents=0, uploads=0, uploadedPixels=0;
    std::uint64_t fullUploads=0, partialUploads=0, recoveries=0;
    std::optional<std::uint64_t> uploadNs, composeNs, presentNs;
};

namespace detail {
inline Viewport fit(Size logical,Size output,ScaleMode mode) {
    if (mode==ScaleMode::Integer || output.empty()) return Viewport::fit(logical,output);
    using Wide=std::int64_t;
    Size scaled{
        int(std::max<Wide>(1,std::min<Wide>(output.width,Wide(output.height)*logical.width/logical.height))),
        int(std::max<Wide>(1,std::min<Wide>(output.height,Wide(output.width)*logical.height/logical.width)))
    };
    return {logical,layout::align({0,0,output.width,output.height},scaled)};
}

// Price one extra update in equivalent pixels. Only bridge small gaps.
// The caller always supplies a complete image, including filtered gaps.
struct UploadPlan {
    std::array<Rect,DirtyRegions::capacity> areas{};
    std::size_t count=0;

    static std::int64_t pixels(Rect r) { return std::int64_t(r.width)*r.height; }
    UploadPlan(const DirtyRegions& dirty,Rect frame,int callCost) {
        std::int64_t cost=0;
        for (auto r : dirty) {
            for (std::size_t i=0;i<count;) {
                auto box=amber8::detail::enclosing(areas[i],r);
                if (pixels(box)>pixels(areas[i])+pixels(r)+callCost) { ++i; continue; }
                cost-=pixels(areas[i])+callCost;
                areas[i]=areas[--count];
                r=box;
                i=0;
            }
            areas[count++]=r;
            cost+=pixels(r)+callCost;
        }
        if (cost>=pixels(frame)+callCost) {
            areas[0]=frame;
            count=1;
        }
    }
};
}
}
