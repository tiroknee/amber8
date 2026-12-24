#include <amber8/sdl3.hpp>
#include <amber8/effects.hpp>
#include <cassert>
using namespace amber8;
using namespace amber8::sdl;
using S=DisplayStatus;
DisplayStats snapshot(const Display&);
DisplayResult filtered(Display&,Effects&);

static SDL_Event event(Display& d,SDL_EventType type) {
    SDL_Event e{};
    e.type=type;
    e.window.windowID=SDL_GetWindowID(d.handle());
    return e;
}

static void pixels(Display& d,const std::uint32_t* expected) {
    d.compose();
    SDL_Surface* original=SDL_RenderReadPixels(d.output(),nullptr);
    assert(original);
    auto image=SDL_ConvertSurface(original,SDL_PIXELFORMAT_XRGB8888);
    assert(image);
    for (int y=0;y<image->h;++y) {
        auto row=reinterpret_cast<Uint32*>(static_cast<Uint8*>(image->pixels)+y*image->pitch);
        for (int x=0;x<image->w;++x) assert((row[x]&0xffffff)==expected[y*image->w+x]);
    }
    SDL_DestroySurface(image);
    SDL_DestroySurface(original);
}

static void frames() {
    DisplayOptions o;
    o.collectTimings=true;
    Display d("frames",{80,50},o);
    auto info=d.info();
    assert(info.requestedRenderer==Renderer::Automatic && info.actualRenderer=="software");
    assert(info.vsync==0 && info.textureFormat==SDL_PIXELFORMAT_XRGB8888 &&
           info.textureAccess==SDL_TEXTUREACCESS_STREAMING);
    Canvas c(80,50), other(80,50);
    c.clear(Color{0x13579b});
    c.present([](auto,auto&){return true;});
    c.consumeRepaint();
    assert(d.present(c).status()==S::Presented && !c.needsRepaint());
    assert(d.present(c).status()==S::Unchanged && !d.needsRedraw());
    pixels(d,c.data());
    assert(d.handleEvent(event(d,SDL_EVENT_WINDOW_EXPOSED)) && d.needsRedraw());
    assert(d.present(c).status()==S::Presented && d.uploads==1 && d.presents==2);
    d.handleEvent(event(d,SDL_EVENT_WINDOW_MINIMIZED));
    c.rect({2,4,1,2},Color{0xabcdef});
    assert(d.minimized() && d.present(c).status()==S::Deferred && !c.pending().empty());
    Canvas wrong(1,1);
    assert(d.present(wrong).error()==DisplayError::InvalidSize);
    d.handleEvent(event(d,SDL_EVENT_WINDOW_RESTORED));
    assert(d.present(c) && d.stats().partialUploads==1);
    pixels(d,c.data());
    assert(d.present(other) && d.present(c) && d.present(other));
    pixels(d,other.data());
    d.upload(c.data());
    assert(d.present(other).status()==S::Presented);
    pixels(d,other.data());
    d.reset();
    assert(d.present(other).status()==S::Presented);
    Effects f(c);
    f.configure(Opacity{.4},Opacity{.33});
    assert(filtered(d,f));
    auto before=d.stats();
    c.rect({3,7,1,1},Color{0xff00});
    c.rect({9,7,1,1},Color{0x990000});
    assert(d.present(f) && d.uploads==before.uploads+1 && d.uploadedPixels==before.uploadedPixels+27);
    auto copy=c.clone();
    Effects oracle(copy);
    oracle.configure(Opacity{.4},Opacity{.33});
    assert(oracle.present([&](auto data,const auto&){pixels(d,data);return true;}));
    for (auto type : {SDL_EVENT_RENDER_DEVICE_RESET,SDL_EVENT_RENDER_TARGETS_RESET,SDL_EVENT_RENDER_DEVICE_LOST}) {
        SDL_Event e{};
        e.type=type;
        e.render.windowID=SDL_GetWindowID(d.handle());
        auto old=d.stats();
        assert(d.handleEvent(e) && d.needsRedraw());
        assert(d.present(f) && d.stats().recoveries==old.recoveries+1);
        assert(d.stats().fullUploads==old.fullUploads+1);
        copy.invalidate();
        assert(oracle.present([&](auto data,const auto&){pixels(d,data);return true;}));
    }
    f.configure(Opacity{0},Opacity{0});
    assert(d.present(f));
    pixels(d,c.data());
    auto stats=snapshot(d);
    assert(stats.uploads==d.uploads && stats.uploadedPixels==d.uploadedPixels);
    assert(stats.presents==d.presents && *stats.uploadNs && *stats.composeNs && *stats.presentNs);
}

static void windows() {
    DisplayOptions o;
    o.windowSize=Size{1024,768};
    o.scaleMode=ScaleMode::Proportional;
    o.allowDownscale=true;
    o.highDPI=false;
    Display a("A",{640,360},o);
    Display b("B",640,360,1,false,false);
    assert(!b.stats().uploadNs && b.info().requestedRenderer==Renderer::SystemDefault);
    assert(a.setTitle("Updated") && a.setTitle("Updated").status()==S::Unchanged);
    auto v=a.info().viewport;
    assert(v.x==0 && v.y==96 && v.width==1024 && v.height==576);
    auto iv=Viewport::fit({640,360},{1024,768}).bounds;
    assert(iv.x==192 && iv.y==204 && iv.width==640);
    Canvas screen;
    assert(a.present(screen));
    assert(a.handleEvent(event(b,SDL_EVENT_WINDOW_EXPOSED)).status()==S::Unchanged && !a.needsRedraw());
    SDL_Event e{};
    e.type=SDL_EVENT_MOUSE_BUTTON_DOWN;
    e.button.windowID=SDL_GetWindowID(a.handle());
    e.button.x=512; e.button.y=384;
    e.button.which=42;
    auto p=std::get<PointerEvent>(a.translate(e).value());
    assert(p.position.x==320 && p.position.y==180 && p.id==42 && !b.translate(e));
    e.button.y=95.9f;
    assert(!a.translate(e));
    e.type=SDL_EVENT_MOUSE_BUTTON_UP;
    assert(std::get<PointerEvent>(a.translate(e).value()).action==PointerAction::Cancel);
    e.button.which=SDL_TOUCH_MOUSEID;
    assert(!a.translate(e));
    e={};
    e.type=SDL_EVENT_FINGER_DOWN;
    e.tfinger.windowID=SDL_GetWindowID(a.handle());
    e.tfinger.x=.5f; e.tfinger.y=.5f; e.tfinger.fingerID=33;
    auto finger=std::get<PointerEvent>(a.translate(e).value());
    assert(finger.position.y==180 && finger.id==33);
    e.type=SDL_EVENT_FINGER_UP;
    e.tfinger.y=.9f;
    assert(std::get<PointerEvent>(a.translate(e).value()).action==PointerAction::Cancel);
    e={};
    e.type=SDL_EVENT_MOUSE_WHEEL;
    e.wheel.windowID=SDL_GetWindowID(a.handle());
    e.wheel.mouse_x=512; e.wheel.mouse_y=384;
    assert(std::get<WheelEvent>(a.translate(e).value()).position.x==320);
    e={};
    e.type=SDL_EVENT_KEY_DOWN;
    e.key.windowID=SDL_GetWindowID(a.handle());
    e.key.key=SDLK_TAB; e.key.mod=SDL_KMOD_SHIFT; e.key.repeat=true;
    auto key=std::get<KeyEvent>(a.translate(e).value());
    assert(key.key==Key::backTab && key.repeat && key.modifiers.shift);
    e={};
    e.type=SDL_EVENT_TEXT_INPUT;
    e.text.windowID=SDL_GetWindowID(a.handle());
    e.text.text="hello";
    assert(std::get<TextEvent>(a.translate(e).value()).text.data()==e.text.text);
    assert(SDL_SetWindowSize(a.handle(),320,180) && SDL_SyncWindow(a.handle()));
    a.handleEvent(event(a,SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED));
    assert(a.present(screen).status()==S::Presented && a.uploads==1);
    assert(a.info().viewport.width==320 && a.info().scale==.5);
    assert(a.toggleFullscreen() && a.fullscreen() && a.setFullscreen(false) && !a.fullscreen());
    assert(a.info().window.width==320);
    // Simulate a 2x backing scale, sharing the same mapping as the display.
    e={};
    e.type=SDL_EVENT_MOUSE_MOTION;
    e.motion.x=256; e.motion.y=192;
    auto high=sdl::detail::mappedInput(e,{{640,360},v},{1024,768},{512,384},SDL_KMOD_NONE);
    assert(std::get<PointerEvent>(high.value()).position.x==320);
    e.motion.y=47;
    assert(!sdl::detail::mappedInput(e,{{640,360},v},{1024,768},{512,384},SDL_KMOD_NONE));
    auto sync=a.setVSync(VSync::Adaptive);
    if (sync) assert(a.info().vsync==-1);
    else assert(sync.error()==DisplayError::Unsupported && !sync.message().empty());
    assert(a.setVSync(VSync::Disabled) && a.info().vsync==0);
    b=std::move(a);
    assert(b.present(screen).status()==S::Presented);
    DisplayOptions full;
    full.fullscreen=true;
    Display desktop("desktop",{80,50},full);
    assert(desktop.fullscreen());
}

int main() {
    assert(!SDL_WasInit(SDL_INIT_VIDEO));
    for (int i=0;i<3;++i) {
        DisplayOptions o;
        if (i==1) o.windowSize=Size{1,-1};
        if (i==2) o.renderer=Renderer::OpenGL;
        try { Display bad("bad",{i ? 80 : 0,50},o); assert(false); }
        catch (const std::exception&) {}
        assert(!SDL_WasInit(SDL_INIT_VIDEO));
    }
    frames();
    assert(!SDL_WasInit(SDL_INIT_VIDEO));
    assert(SDL_InitSubSystem(SDL_INIT_VIDEO));
    windows();
    assert(SDL_WasInit(SDL_INIT_VIDEO));
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    assert(!SDL_WasInit(SDL_INIT_VIDEO));
}
