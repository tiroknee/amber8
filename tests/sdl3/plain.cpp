#include <amber8/sdl3.hpp>
template<class T,class=void> constexpr bool complete=false;
template<class T> constexpr bool complete<T,std::void_t<decltype(sizeof(T))>> = true;
static_assert(!complete<amber8::Effects>);
amber8::sdl::DisplayStats snapshot(const amber8::sdl::Display& d) { return d.stats(); }
