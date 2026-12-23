#include <amber8/amber8.hpp>
#include <cstdio>
#include <cstdlib>
#include <type_traits>
#include <utility>

using namespace amber8;
constexpr Color ink{0xffffff}, background{};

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
    alias.clear(Color{0x123456});
    checkOne(c.pending(), {3, 6, 7, 7});
    for (int y=0; y<c.height(); ++y)
        for (int x=0; x<c.width(); ++x)
            CHECK(c.data()[20*y+x] == (x>=3 && x<10 && y>=6 && y<13 ? 0x123456 : background.value()));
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
        Sprite<2,1>{{137,255,173,98,182,124}}.draw(s, {0,3}, SpriteStyle{Scale{3}});
        Widgets{s, WidgetStyle{}}.meter({4,5,9,10}, 70);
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
    Sprite<16,16> station;
    auto panel = c.region({80, 20, 12, 12});
    station.draw(panel, {-2,0});
    checkOne(c.pending(), {80, 20, 12, 12});
    flush(c);
    Sprite<16,16,Mask::Binary> transparent;
    transparent.draw(panel, {0,0});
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

static void blits() {
    // Three pixels per row, two padding words, no padding on the final row.
    constexpr std::uint32_t rows[]{1,2,3,99,99,4,5,6,99,99,7,8,9};
    auto source=PixelView::fromRaw(rows,13,{3,3},5);
    CHECK(source && source.value().size().width==3);
    CHECK(PixelView::fromRaw(rows,12,{3,3},5).error()==Error::IncompleteData);
    CHECK(PixelView::fromRaw(nullptr,13,{3,3},5).error()==Error::IncompleteData);
    CHECK(PixelView::fromRaw(rows,13,{3,3},2).error()==Error::InvalidDimensions);
    CHECK(PixelView::fromRaw(rows,13,{3,0},5).error()==Error::InvalidDimensions);
    CHECK(!PixelView::fromRaw(rows,13,{1,INT32_MAX},INT32_MAX));

    Canvas c{7,6};
    c.consumeRepaint();
    auto target=c.region({1,1,4,4}).region({-1,-1,6,6});
    for (int sx=-3;sx<=3;++sx) for (int sy=-3;sy<=3;++sy)
    for (int dx=-2;dx<=5;++dx) for (int dy=-2;dy<=5;++dy) {
        c.clear(Color{});
        flush(c);
        target.blit(source.value(),{sx,sy,4,4},{dx,dy});
        int left=7, top=6, right=0, bottom=0;
        for (int y=0;y<6;++y) for (int x=0;x<7;++x) {
            int u=x-dx, v=y-dy;
            bool hit=x>=1 && x<5 && y>=1 && y<5 && u>=0 && u<4 && v>=0 && v<4 &&
                     sx+u>=0 && sx+u<3 && sy+v>=0 && sy+v<3;
            CHECK(c.data()[7*y+x]==(hit ? rows[5*(sy+v)+sx+u] : 0));
            if (!hit) continue;
            left=std::min(left,x); top=std::min(top,y);
            right=std::max(right,x+1); bottom=std::max(bottom,y+1);
        }
        if (right) checkOne(c.pending(),{left,top,right-left,bottom-top});
        else CHECK(c.pending().empty());
        CHECK(!c.needsRepaint());
    }
    flush(c);
    c.blit(source.value(),{INT32_MIN,0,INT32_MAX,1},{0,0});
    c.blit(source.value(),{0,0,INT32_MAX,INT32_MAX},{INT32_MAX,INT32_MIN});
    c.blit(source.value(),{0,0,0,3},{0,0});
    CHECK(c.pending().empty());

    // The source view has an invisible border. Compare overlapping moves
    // in every direction against a snapshot taken before each copy.
    auto panel=c.region({1,1,4,3}).region({-1,-1,6,5});
    for (int dy=-1;dy<=1;++dy) for (int dx=-1;dx<=1;++dx) {
        for (int i=0;i<42;++i) c.data()[i]=unsigned(i+1);
        c.invalidate();
        c.consumeRepaint();
        flush(c);
        const auto original=c.clone();
        c.blit(panel,panel.bounds(),{dx,dy});
        checkOne(c.pending(),{1+dx,1+dy,4,3});
        for (int y=0;y<6;++y) for (int x=0;x<7;++x) {
            bool inside=x-dx>=1 && x-dx<5 && y-dy>=1 && y-dy<4;
            int index=7*y+x;
            CHECK(c.data()[index]==original.data()[inside ? index-7*dy-dx : index]);
        }
    }
    Canvas other{7,6};
    other.blit(c,c.bounds(),{0,0});
    CHECK(std::equal(c.data(),c.data()+42,other.data()));
}

int main() {
    blits();
    ownership();
    views();
    updates();
    std::puts("Canvas ownership, views, blitting, clipping, damage and retry checks passed");
}
