#pragma once
#include <sdl3/display.hpp>
#include <sdl3/input_wait.hpp>

namespace rescue {
void preview(std::uint32_t* pixels);
// False requests application exit. Escape from the menu returns to the showroom.
bool run(amber8::sdl::Display&,amber8::sdl::InputWait&,int budget,int hz,bool partial,bool benchmark);
}
