// Isolated test binary. Interpose SDL calls without adding hooks to Display.
#include <SDL3/SDL.h>
#include <amber8/canvas.hpp>
#include <cassert>
static int calls,failAt,clocks,failPresent;
static bool unavailable;
static bool size(SDL_Renderer* r,int* w,int* h) {
    if (unavailable) { *w=*h=0; return true; }
    return SDL_GetRenderOutputSize(r,w,h);
}
static amber8::Canvas* during=nullptr;
static bool upload(SDL_Texture* t,const SDL_Rect* r,const void* data,int pitch) {
    if (during) {
        during->rect({15,1,1,1},amber8::Color{123});
        during=nullptr;
    }
    if (++calls>=failAt && failAt) return SDL_SetError("injected upload failure");
    return SDL_UpdateTexture(t,r,data,pitch);
}
static bool show(SDL_Renderer* r) {
    if (failPresent>0) { --failPresent; return SDL_SetError("injected presentation failure"); }
    return SDL_RenderPresent(r);
}
static Uint64 tick() { ++clocks; return SDL_GetTicksNS(); }
#define SDL_GetRenderOutputSize ::size
#define SDL_UpdateTexture ::upload
#define SDL_RenderPresent ::show
#define SDL_GetTicksNS ::tick
#include <amber8/sdl3.hpp>
#undef SDL_GetTicksNS
#undef SDL_RenderPresent
#undef SDL_UpdateTexture
#undef SDL_GetRenderOutputSize

int main() {
    using namespace amber8;
    using namespace amber8::sdl;
    Canvas c(100,50);
    Display d("recovery",{100,50});
    unavailable=true;
    assert(d.present(c).status()==DisplayStatus::Deferred && c.pending().full());
    unavailable=false;
    assert(d.present(c));
    c.invalidate({0,0,1,1});
    c.invalidate({99,49,1,1});
    calls=0;
    failAt=2;
    auto failure=d.present(c);
    SDL_ClearError();
    assert(!failure && failure.error()==DisplayError::Upload && failure.message()=="injected upload failure");
    assert(calls==3 && d.presents==1 && d.stats().partialUploads==1 && c.pending().full());
    failAt=0;
    assert(d.present(c) && c.pending().empty() && d.stats().fullUploads==2);
    c.invalidate({1,2,3,4});
    during=&c;
    assert(d.present(c) && !c.pending().empty());
    failPresent=1;
    auto previous=d.stats();
    assert(d.present(c) && d.stats().recoveries==previous.recoveries+1 && c.pending().empty());
    failPresent=2;
    c.invalidate();
    assert(d.present(c).error()==DisplayError::Presentation && c.pending().full());
    assert(d.present(c) && !d.needsRedraw() && !clocks);
}
