#include <amber8/amber8.hpp>
#include <amber8/effects.hpp>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <type_traits>

using namespace amber8;
#define CHECK(...) do { if (!(__VA_ARGS__)) { \
    std::fprintf(stderr,"graphics.cpp:%d: %s\n",__LINE__,#__VA_ARGS__); std::abort(); \
} } while (false)
static_assert(!std::is_convertible_v<unsigned, Color>);
static_assert(Color{0xffabcdef}.value() == 0xabcdef);

constexpr Color black{}, white{0xffffff}, red{0xff0000};
constexpr Opacity half{0.5};

static void flush(Canvas& canvas) {
    canvas.consumeRepaint();
    CHECK(canvas.present([](auto, const auto&) { return true; }));
}

static void widgetStyles() {
    Canvas canvas{32,16};
    auto view = canvas.region({2,2,24,12});
    Widgets controls{view};
    CHECK(canvas.data()[0]==black);
    CHECK(controls.style.foreground==white && controls.style.background==black);
    CHECK(controls.style.accent==0x3399ff && controls.style.muted==0x888888);
    CHECK(controls.style.track==0x333333);
    canvas.clear(red);
    flush(canvas);
    WidgetStyle custom{Color{0x0b0101},Color{0xffcccc},red,Color{0xaa5555},Color{0x330000}};
    Widgets alerts{view,custom};
    custom.accent=white;
    CHECK(alerts.style.accent==red && controls.style.accent==0x3399ff);
    CHECK(!canvas.needsRepaint() && canvas.pending().empty());
    controls.meter({0,0,8,10},50);
    alerts.meter({8,0,8,10},50);
    CHECK(canvas.data()[66]==0x3399ff && canvas.data()[70]==0x333333);
    CHECK(canvas.data()[74]==red && canvas.data()[78]==custom.track);
    flush(canvas);
    alerts.style=custom;
    CHECK(!canvas.needsRepaint() && canvas.pending().empty());
    CHECK(canvas.data()[74]==red);
    view.invalidate();
    CHECK(canvas.needsRepaint());
    alerts.meter({8,0,8,10},50);
    CHECK(canvas.data()[74]==white);
    canvas.clear();
    CHECK(canvas.data()[0]==black);
    view.pixel({0,0});
    CHECK(canvas.data()[66]==white);
    Widgets faded{view,custom,half};
    faded.meter({0,0,8,10},50);
    CHECK(canvas.data()[70]==blend(black,custom.track,.5));
    canvas.clear(black);
    Sprite<4,1,Mask::Binary> icon{{0,0,0,0x23,0x67,0xef,0,0,0,255,255,255,0x0b}};
    icon.draw(view,Point{0,0},Scale{1},half);
    CHECK(canvas.data()[67]==blend(black,Color{0x2367ef},.5));
    CHECK(canvas.data()[68]==black && canvas.data()[69]==Color{0x808080});
    canvas.text("A",Point{0,0},TextStyle{Scale{1},white,font::Weight::Regular,half});
    CHECK(canvas.data()[2]==Color{0x808080});
}

static void draw(Surface& c) {
    c.clear(black);
    c.roundRect({-2,-1,12,9},CornerRadius{4},white,half);
    c.circle({13,8},6,white,StrokeWidth{2},half);
    c.ellipse({-4,10,14,8},ramp(white)[4],half);
    c.triangle({13,4},{3,18},{19,14},red,StrokeWidth{2},half);
    c.outline({2,1,15,12},white,StrokeWidth{1},half);
}

// Text encoding preserves every pixel through Node's stdout.
static void report(const std::uint32_t* pixels, int count) {
    for (int i=0; i<count; ++i) std::printf("%06x", unsigned(pixels[i]));
    std::puts("");
}

static void translucentFills() {
    // Every source/destination channel pair, including both sides of half steps.
    Canvas ramp{256,16};
    for (double alpha : {std::nextafter(.5,0.), .5, std::nextafter(.5,1.),
                         1./6, .29, .48, .37, std::nextafter(1.,0.)}) {
        for (unsigned y=0;y<256;++y) {
            Color target{(y<<16)|((255-y)<<8)|((y*37)&255)};
            for (unsigned x=0;x<4096;++x) ramp.data()[x]=(x&255)*0x010101u;
            ramp.clear(target,Opacity{alpha});
            for (unsigned x=0;x<256;++x)
                CHECK(ramp.data()[x]==blend(Color{x*0x010101u},target,alpha));
        }
    }
    // Oversized requests clipped through two views with a padded row stride.
    Canvas frame{2112,7};
    for (int width : {1,511,512,1023,1024,2047,2048,2049}) {
        auto view=frame.region({11,2,width,2}).region({-5,-1,width+10,2});
        for (double alpha : {0.,.29,.5,1.}) {
            flush(frame);
            for (unsigned i=0;i<2112*7;++i) frame.data()[i]=i*2654435761u;
            Color target{0xe01b47};
            view.rect({-11,-12,4096,4096},target,Opacity{alpha});
            CHECK(!frame.needsRepaint());
            CHECK(frame.pending().size()==(alpha>0 ? 1u : 0u));
            if (alpha>0) {
                auto r=*frame.pending().begin();
                CHECK(r.x==11 && r.y==2 && r.width==width && r.height==1);
            }
            for (int y=0;y<7;++y) for (int x=0;x<2112;++x) {
                unsigned i=y*2112+x;
                auto expected=i*2654435761u;
                if (alpha>0 && y==2 && x>=11 && x<11+width)
                    expected=blend(Color{expected},target,alpha).value();
                CHECK(frame.data()[i]==expected);
            }
        }
    }
    // Wide coverage in a narrow, non-contiguous view. Round after each pass.
    Canvas narrow{13,600};
    narrow.clear(Color{0x23f7a8});
    flush(narrow);
    auto band=narrow.region({5,17,4,512});
    band.clear(Color{0x071926},Opacity{.48});
    band.clear(Color{0xd8f7ff},Opacity{.37});
    CHECK(narrow.pending().size()==1);
    auto r=*narrow.pending().begin();
    CHECK(r.x==5 && r.y==17 && r.width==4 && r.height==512);
    report(narrow.data(),13*600);
}

static void shapes() {
    Canvas c{19,17};
    auto pixel = [&](int x,int y) { return c.data()[y*19+x]; };
    auto covered = [&] {
        int count=0;
        for (int i=0;i<19*17;++i) {
            CHECK(c.data()[i]==0 || c.data()[i]==0x808080);
            if (c.data()[i]) ++count;
        }
        return count;
    };
    c.clear(black);
    c.circle({8,8},2,white,half);
    CHECK(covered()==13);
    c.clear(black);
    c.circle({8,8},2,white,StrokeWidth{1},half);
    CHECK(covered()==8 && !pixel(8,8));
    c.clear(black);
    c.outline({1,1,8,7},white,StrokeWidth{2},half);
    CHECK(covered()==44 && !pixel(3,3));
    c.clear(black);
    c.ellipse({0,0,8,4},white,half);
    CHECK(covered()==28 && !pixel(0,0) && pixel(3,0));
    c.clear(black);
    c.ellipse({0,0,8,4},white,StrokeWidth{1},half);
    CHECK(covered()>0 && !pixel(3,2));
    c.clear(black);
    c.roundRect({0,0,10,10},CornerRadius{4},white,StrokeWidth{2},half);
    CHECK(covered()>0 && !pixel(0,0) && pixel(4,0) && !pixel(4,4));
    c.clear(black);
    c.triangle({1,1},{5,1},{1,5},white,half);
    CHECK(covered()==15 && pixel(1,5));
    c.clear(black);
    c.triangle({1,1},{5,1},{3,1},white,half);
    CHECK(covered()==5);
    for (Point end : {Point{15,12},Point{1,2},Point{13,0},Point{0,13}}) {
        c.clear(black);
        c.line({8,8},end,white,StrokeWidth{4},half);
        CHECK(covered()>0);
    }
    c.clear(black);
    flush(c);
    c.circle({2,2},1,white,Opacity{0});
    c.ellipse({INT32_MIN,INT32_MAX,INT32_MAX,4});
    c.roundRect({INT32_MAX,0,4,4},CornerRadius{2});
    CHECK(c.pending().empty());
    c.triangle({INT32_MIN,INT32_MIN},{INT32_MAX,INT32_MAX},{INT32_MAX,INT32_MIN},white);
    CHECK(pixel(0,0) && !pixel(0,1));
    c.circle({INT32_MAX,0},INT32_MAX,red);
    CHECK(pixel(0,0)==red);
    draw(c);
    Canvas crop{19,17};
    auto v = crop.region({4,3,10,11}).region({-4,-3,19,17});
    draw(v);
    for (int y=0;y<17;++y) for (int x=0;x<19;++x)
        CHECK(crop.data()[y*19+x]==(x>=4 && x<14 && y>=3 && y<14 ? pixel(x,y) : black.value()));
    report(c.data(),19*17);
}

static void effects() {
    Canvas c{5,5};
    Effects fx{c};
    c.clear(black);
    c.pixel({2,2},white);
    auto unchanged = [&](auto pixels, const auto& regions) {
        CHECK(pixels==c.data() && regions.full());
        return true;
    };
    CHECK(fx.present(unchanged));
    fx.configure(Opacity{1},Opacity{0});
    CHECK(fx.present([&](auto p, const auto& r) {
        CHECK(r.full() && p[12]==white && p[7]==0x404040 && p[6]==0);
        CHECK(c.data()[7]==0);
        return true;
    }));
    c.pixel({2,2},black);
    CHECK(!fx.present([](auto, const auto&) { return false; }));
    CHECK(fx.present([](auto p, const auto& r) {
        auto a = *r.begin();
        CHECK(r.size()==1 && a.x==1 && a.y==1 && a.width==3 && a.height==3);
        CHECK(p[7]==0);
        return true;
    }));
    c.clear(white);
    fx.configure(Opacity{0},half);
    CHECK(fx.present([](auto p, const auto&) {
        CHECK(p[0]==white && p[5]==0x808080 && p[10]==white);
        return true;
    }));
    c.clear(black);
    c.pixel({0,0},white);
    fx.configure(Opacity{1},half);
    CHECK(fx.present([](auto p, const auto&) {
        CHECK(p[1]==0x404040 && p[5]==0x202020 && p[4]==0);
        report(p,25);
        return true;
    }));
    fx.configure(Opacity{0},Opacity{0});
    CHECK(fx.present(unchanged));
    CHECK(fx.present([](auto, const auto&) { return false; }));
}

int main() {
    translucentFills();
    widgetStyles();
    shapes();
    effects();
}
