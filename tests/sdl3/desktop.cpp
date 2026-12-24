// Run explicitly on a windowed desktop. This briefly enters fullscreen.
#include <amber8/sdl3.hpp>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>

using namespace amber8;
using namespace amber8::sdl;

static void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

int main() try {
    DisplayOptions options;
    options.allowDownscale=true;
    options.scaleMode=ScaleMode::Proportional;
    options.windowSize=Size{640,400};
    Display display("Amber8 display verification",{640,360},options);
    Canvas canvas;
    canvas.clear(Color{0x0b2028});
    canvas.text("AMBER8",Point{180,145},TextStyle{Scale{7},Color{0xffae36}});

    auto draw=[&] {
        check(SDL_SyncWindow(display.handle()),"Window synchronization failed");
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            check(event.type!=SDL_EVENT_QUIT,"Test cancelled");
            check(bool(display.handleEvent(event)),"Event failed");
        }
        auto result=display.present(canvas);
        check(result.status()==DisplayStatus::Presented,"Expected a presentation after a window change");
        auto info=display.info();
        auto v=info.viewport;
        std::printf("%s %s window %dx%d output %dx%d viewport %d,%d %dx%d fullscreen=%d uploads=%u\n",
            info.videoDriver.c_str(),info.actualRenderer.c_str(),info.window.width,info.window.height,
            info.output.width,info.output.height,v.x,v.y,v.width,v.height,display.fullscreen(),display.uploads);
        SDL_Event click{};
        click.type=SDL_EVENT_MOUSE_BUTTON_DOWN;
        click.button.windowID=SDL_GetWindowID(display.handle());
        click.button.x=info.window.width/2.f;
        click.button.y=info.window.height/2.f;
        auto input=display.translate(click);
        check(input.has_value(),"Missing pointer event");
        auto p=std::get<PointerEvent>(*input).position;
        check(std::abs(p.x-320)<=1 && std::abs(p.y-180)<=1,"Incorrect logical center");
        SDL_Delay(100);
        return info.window;
    };
    draw();
    check(SDL_SetWindowSize(display.handle(),280,170),"Resize failed");
    auto small=draw();
    check(small.width==280 && small.height==170,"Window did not shrink");
    for (bool full : {true,false}) {
        auto result=display.setFullscreen(full);
        check(bool(result),result.message().c_str());
        auto window=draw();
        check(display.fullscreen()==full,"Fullscreen state mismatch");
        if (!full) check(window.width==small.width && window.height==small.height,"Restore failed");
    }
    check(display.uploads==1+display.stats().recoveries,"Unexpected clean upload");
    return 0;
} catch (const std::exception& e) {
    std::fprintf(stderr,"%s (%s)\n",e.what(),SDL_GetError());
    return 1;
}
