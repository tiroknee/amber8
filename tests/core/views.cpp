#include <amber8/amber8.hpp>
#include <cstdio>
#include <cstdlib>
#include <type_traits>
#include <utility>

using namespace amber8;

static_assert(!std::is_copy_constructible_v<Canvas> && !std::is_copy_assignable_v<Canvas>);
static_assert(std::is_nothrow_move_constructible_v<Canvas> && std::is_nothrow_move_assignable_v<Canvas>);
static_assert(std::is_copy_constructible_v<CanvasView> && std::is_copy_assignable_v<CanvasView>);

#define CHECK(...) do { if (!(__VA_ARGS__)) { \
    std::fprintf(stderr, "views.cpp:%d: %s\n", __LINE__, #__VA_ARGS__); std::abort(); \
} } while (false)

static void checkOne(const DirtyRegions& regions, Rect expected) {
    CHECK(regions.size() == 1);
    Rect r = *regions.begin();
    CHECK(r.x == expected.x && r.y == expected.y);
    CHECK(r.width == expected.width && r.height == expected.height);
}

static void flush(Canvas& canvas) {
    CHECK(canvas.present([](const std::uint32_t*, const DirtyRegions&) { return true; }));
    CHECK(canvas.pending().empty());
}

static void ownership() {
    Canvas original{20, 16};
    CHECK(original.consumeRepaint().full());
    flush(original);
    original.pixel({3,4});
    auto copy = original.clone();
    CHECK(copy.data() != original.data() && copy.data()[83] == ink);
    CHECK(copy.pending().full() && copy.needsRepaint());
    copy.clear(Color{});
    CHECK(original.data()[83] == ink);

    auto pixels = original.data();
    Canvas moved{std::move(original)};
    CHECK(original.bounds().empty() && original.pending().empty());
    CHECK(moved.data() == pixels && !moved.needsRepaint());
    Canvas target{2, 1};
    target = std::move(moved);
    CHECK(moved.bounds().empty() && target.data() == pixels);
    checkOne(target.pending(), {3, 4, 1, 1});
    target.region({0, 0, 10, 10}).pixel({3,4}, Color{});
    CHECK(target.data()[83] == 0);
    flush(target);
}

static void views() {
    Canvas c{20, 16};
    c.consumeRepaint();
    flush(c);
    auto parent = c.region({3, 4, 10, 9});
    auto child = parent.region({-2, 2, 9, 12});
    CHECK(child.width() == 9 && child.height() == 12);
    auto alias = child;
    alias.clear(Color{});
    checkOne(c.pending(), {3, 6, 7, 7});
    for (int y=0; y<c.height(); ++y)
        for (int x=0; x<c.width(); ++x)
            CHECK(c.data()[20*y+x] == (x>=3 && x<10 && y>=6 && y<13 ? 0 : background.value()));
    flush(c);
    child.pixel({1,0});
    child.pixel({2,0}, ink, Opacity{0});
    parent.region({INT32_MAX, 0, 1, 1}).region({-INT32_MAX, 0, 1, 1}).clear();
    c.region({0, 0, 0, 8}).invalidate();
    CHECK(c.pending().empty());
    child.pixel({2,0});
    CHECK(c.data()[123] == ink);
    checkOne(c.pending(), {3, 6, 1, 1});
    flush(c);
    child.line({INT32_MAX,1}, {INT32_MIN,1});
    checkOne(c.pending(), {3, 7, 7, 1});
    flush(c);
    auto huge = c.region({-INT32_MAX+5, 0, INT32_MAX, 10});
    huge.line({0,0}, {INT32_MAX,0});
    checkOne(c.pending(), {0, 0, 5, 1});
    flush(c);
    CHECK(!c.needsRepaint());
    alias.invalidate({0, 1, 4, 2});
    checkOne(c.consumeRepaint(), {3, 7, 2, 2});
    checkOne(c.pending(), {3, 7, 2, 2});
    flush(c);
    child.invalidate();
    checkOne(c.consumeRepaint(), {3, 6, 7, 7});
    flush(c);

    // A view must match a cropped rendering even for text, sprites and widgets.
    Canvas reference{20, 16};
    auto draw = [](Surface& s) {
        s.clear();
        s.text("08", Point{-2, -2}, TextStyle{Scale{2}, ink, font::Weight::Bold});
        s.line({10,-3}, {-5,10}, Color{}, StrokeWidth{2});
        Sprite<2, 1, 2>{{0x0b}}.draw(s, {0,3}, ramp(ink), SpriteStyle{Scale{3}});
        Widgets{s, amber}.meter({4,5,9,10}, 70);
    };
    draw(reference);
    draw(child);
    for (int y=0; y<c.height(); ++y)
        for (int x=0; x<c.width(); ++x) {
            auto expected = x>=3 && x<10 && y>=6 && y<13 ? reference.data()[(y-6)*20+x-1]
                          : y==0 && x<5 ? ink.value() : background.value();
            CHECK(c.data()[20*y+x] == expected);
        }
}

static void updates() {
    Canvas c{100, 32};
    CHECK(c.needsRepaint() && c.consumeRepaint().full());
    CHECK(!c.needsRepaint() && c.pending().full());
    flush(c);
    CHECK(c.present([](auto, const auto&) { return false; })); // Idle skips submission.
    Sprite<16,16,2> station;
    auto panel = c.region({80, 20, 12, 12});
    station.draw(panel, {-2,0}, ramp(ink), {});
    checkOne(c.pending(), {80, 20, 12, 12});
    flush(c);
    Sprite<16,16,2,true> transparent;
    transparent.draw(panel, {0,0}, ramp(ink), {});
    CHECK(c.pending().empty());
    panel.text("A", Point{1,1});
    checkOne(c.pending(), {81, 21, 5, 7});
    flush(c);
    c.rect({1,1,3,3});
    c.rect({6,1,3,3});
    c.rect({3,1,4,3});
    checkOne(c.pending(), {1, 1, 8, 3});
    CHECK(!c.present([](auto, const auto&) { return false; })); // Upload failed.
    checkOne(c.pending(), {1, 1, 8, 3});
    CHECK(!c.present([&](auto pixels, const auto& batch) {
        CHECK(pixels == c.data() && batch.size() == 1);
        c.pixel({50,10});
        return false; // Present failed after upload.
    }));
    CHECK(c.pending().size() == 2);
    CHECK(c.present([&](auto, const auto& batch) {
        CHECK(batch.size() == 2);
        c.pixel({2,2}); // New work inside the submitted bounds must survive.
        return true;
    }));
    checkOne(c.pending(), {2, 2, 1, 1});
#ifdef __cpp_exceptions
    try {
        c.present([](auto, const auto&) -> bool { throw 1; });
        CHECK(false);
    } catch (int) {
        checkOne(c.pending(), {2, 2, 1, 1});
    }
#endif
    flush(c);
    for (unsigned i=0; i<DirtyRegions::capacity; ++i) c.pixel({int(2*i),0});
    CHECK(!c.pending().full() && c.pending().size() == DirtyRegions::capacity);
    c.pixel({99,31});
    CHECK(c.pending().full());
    checkOne(c.pending(), c.bounds());
    flush(c);
    CHECK(!c.needsRepaint());
    c.data()[0] = ink.value();
    c.invalidate({-1, -1, 2, 2});
    checkOne(c.consumeRepaint(), {0, 0, 1, 1});
    checkOne(c.pending(), {0, 0, 1, 1});
    flush(c);
}

int main() {
    ownership();
    views();
    updates();
    std::puts("Canvas ownership, views, clipping, damage and retry checks passed");
}
