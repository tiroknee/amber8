#include <amber8/amber8.hpp>
#include <amber8/sdl3.hpp>

int main() {
    using namespace amber8;
    try {
        sdl::DisplayOptions options;
        options.windowSize=Size{576,240};
        sdl::Display display{"Amber8",{192,80},options};
        Canvas screen{192,80};
        screen.clear(Color{0x09131e});
        screen.text("READY",Point{16,24},TextStyle{Scale{3},Color{0x30c060}});
        auto result=display.present(screen);
        if (!result) SDL_Log("%s",result.message().c_str());
        return result.status()==sdl::DisplayStatus::Presented ? 0 : 1;
    } catch (const std::exception& error) {
        std::fprintf(stderr,"%s\n",error.what());
        return 1;
    }
}
