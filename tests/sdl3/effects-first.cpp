#include <amber8/effects.hpp>
#include <amber8/sdl3.hpp>
amber8::sdl::DisplayResult filtered(amber8::sdl::Display& d,amber8::Effects& f) {
    return d.present(f);
}
