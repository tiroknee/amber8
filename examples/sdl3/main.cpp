#include <amber8/amber8.hpp>
#include <sdl3/display.hpp>
#include <sdl3/input_wait.hpp>

int main() {
    using namespace amber8;
    if (!SDL_Init(SDL_INIT_VIDEO)) return 1;
    int result = 1;
    try {
        sdl::Display display{"Amber8", 192, 80, 3, false, false};
        Canvas screen{192, 80};
        screen.clear(Color{0x09131e});
        screen.text("READY", Point{16, 24}, TextStyle{Scale{3}, Color{0x30c060}});
        if (screen.present([&](const std::uint32_t* pixels, const DirtyRegions&) {
            display.upload(pixels);
            display.compose();
            display.present();
            return true;
        }) && display.uploads == 1 && display.presents == 1) result = 0;
    } catch (const std::exception& error) {
        SDL_Log("%s", error.what());
    }
    SDL_Quit();
    return result;
}
