#include "../examples/receiver.hpp"
#include "../examples/rnet.hpp"
#include <amber8/invalidation.hpp>
#include "rescue_coast.hpp"
#include <cstdlib>
#include <climits>
#include <iostream>
#include <new>

static std::size_t allocations;
void* operator new(std::size_t size) {
    ++allocations;
    if (auto p = std::malloc(size ? size : 1)) return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void* operator new[](std::size_t n) { return ::operator new(n); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }

#define CHECK(expr) do { if (!(expr)) { std::cerr << #expr << " failed\n"; return 1; } } while (0)

int main() {
    using namespace amber8;
    Canvas canvas;
    lake::Frame oracle;
    for (double a : {-.1, 0., .35, .5, .99, 1., 2.}) {
        canvas.rect(-3, 351, 700, 40, 0x124589, a);
        oracle.box(-3, 351, 700, 40, a, 0x124589);
        canvas.pixel(639, 0, ink, a);
        oracle.box(639, 0, 1, 1, a);
        for (int z : {1, 2, 4}) {
            std::string label = std::string(font::chars) + "?A";
            canvas.text(label, 320, z*30, z, ink, a, true, 0);
            oracle.text(label, 320, z*30, z, a, true, ink, 0);
            CHECK(std::equal(oracle.pixels.begin(), oracle.pixels.end(), canvas.data()));
        }
    }
    rescue::coast::Coast coast;
    Canvas lines(rescue::coast::stride, 360);
    lines.clear(0);
    for (int x : {-10, 100, 421, 3000})
        for (int y : {-50, 100, 370}) {
            lines.line(100, 100, x, y, ink, 2);
            coast.line(100, 100, x, y, ink, 2);
        }
    CHECK(std::equal(coast.pixels.begin(), coast.pixels.end(), lines.data()));
    Canvas tiny(3, 2);
    tiny.line(INT_MIN, 1, INT_MAX, 1);
    tiny.rect(INT_MAX, 0, 3, 1);
    tiny.pixel(-1, 1);
    for (int i = 0; i < 6; ++i) CHECK(tiny.data()[i] == (i < 3 ? background : ink));

    Radio radio;
    Invalidation dirty;
    CHECK(dirty.consume());
    for (int i = 0; i < 1000; ++i) CHECK(!dirty.consume());
    demo::Receiver receiver;
    auto before = allocations;
    for (int i = 0; i < 100; ++i) {
        dirty.invalidate();
        dirty.invalidate();
        CHECK(dirty.consume() && !dirty.consume());
        radio.draw(canvas);
        receiver.press(amber8::Key::right);
        receiver.press(amber8::Key::enter);
        CHECK(receiver.paint(canvas));
        canvas.line(0, 0, i, 2);
        canvas.rect(-2, 0, 3, 1, ink, .5);
        canvas.pixel(i, 1);
        CHECK(canvas.data()[640+i] == ink);
    }
    CHECK(before == allocations);
    std::cout << "Primitive parity, idle and zero allocation checks passed\n";
}
