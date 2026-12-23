#include <amber8/amber8.hpp>
#include <cstdio>
#include <cstdlib>

using namespace amber8;
constexpr Color ink{0xffffff}, background{};
#define CHECK(...) do { if (!(__VA_ARGS__)) { \
    std::fprintf(stderr,"typography.cpp:%d: %s\n", __LINE__, #__VA_ARGS__); std::abort(); \
} } while (false)

static void same(const Canvas& a, const Canvas& b) {
    CHECK(a.width()==b.width() && a.height()==b.height());
    CHECK(std::equal(a.data(),a.data()+a.width()*a.height(),b.data()));
}

// Preserve every pixel through Node stdout for native/WASM comparison.
static void report(const Canvas& c) {
    for (int i=0;i<c.width()*c.height();++i) std::printf("%06x",unsigned(c.data()[i]));
    std::puts("");
}

static void metrics() {
    CHECK(font::width("AB")==11 && font::fit("AB",11)=="AB" && font::fit("AB",10)=="A");
    CHECK(font::fit("é😁X",17)=="é" && font::fit("é😁X",18)=="é😁");
    CHECK(font::fit("❤️A",8)=="❤️");
    CHECK(font::fit("A\nB",99)=="A");
    CHECK(font::measure("").height==0);
    CHECK(font::height("A\r\nB")==14 && font::height("A\n\n")==21);
    CHECK(font::height("g")==8 && font::height("🙂")==12);
    CHECK(font::width("─┼─",TextStyle{Scale{2}})==36);
    CHECK(font::width("🦄")==font::width("?"));
    CHECK(font::width("\xff")==font::width("?"));
    Canvas c{200,80};
    for (auto weight : {font::Weight::Regular,font::Weight::Bold})
        for (int scale : {1,2,3,5})
            for (int spacing : {0,1,3}) {
                TextStyle style{Scale{scale},ink,weight};
                style.spacing = Spacing{spacing};
                for (std::string_view s : {"AB","gH","é","😁","©","─┼","A❤️","🦄","MWm"}) {
                    auto extent = font::measure(s,style);
                    CHECK(font::fit(s,extent.width-1,style)!=s);
                    CHECK(font::fit(s,extent.width,style)==s);
                    CHECK(font::fit(s,extent.width+1,style)==s);
                    c.clear();
                    c.text(s,Point{1,1},style);
                    bool inkFound=false;
                    for (int y=0;y<c.height();++y)
                        for (int x=0;x<c.width();++x)
                            if (c.data()[y*c.width()+x]!=background.value()) {
                                CHECK(x>=1 && x<=extent.width && y>=1 && y<=extent.height);
                                inkFound=true;
                            }
                    CHECK(inkFound);
                }
            }
    TextStyle bold{Scale{4},ink,font::Weight::Bold};
    CHECK(font::width("H",bold)==22 && font::height("H",bold)==29);
    bold.spacing=Spacing{0};
    CHECK(font::width("H",bold)==20);
}

static void boldBounds() {
    // Compare the inexpensive metrics with the actual painted pixels for every glyph.
    Canvas tile{128,128};
    for (int z : {1,2,3,4,7,9}) {
        TextStyle style{Scale{z},ink,font::Weight::Bold};
        auto check = [&](std::string_view label) {
            tile.clear();
            tile.present([](auto, const auto&) { return true; });
            tile.text(label,Point{0,0},style);
            auto measured = font::measure(label,style);
            auto nominal = font::measure(label,TextStyle{Scale{z}});
            for (Rect r : tile.pending()) {
                nominal.width = std::max(nominal.width,r.x+r.width);
                nominal.height = std::max(nominal.height,r.y+r.height);
            }
            CHECK(nominal.width==measured.width && nominal.height==measured.height);
        };
        for (std::size_t i=0;i<font::chars.size();++i) check(font::chars.substr(i,1));
        for (auto label : font::catalog) check(label);
    }
}

static void anchors() {
    Canvas actual{40,24}, expected{40,24};
    for (auto h : {HorizontalAlign::Left,HorizontalAlign::Center,HorizontalAlign::Right})
        for (auto v : {VerticalAlign::Top,VerticalAlign::Middle,VerticalAlign::Bottom}) {
            TextStyle style;
            style.horizontal=h;
            style.vertical=v;
            actual.clear();
            expected.clear();
            actual.text("AB",Point{20,12},style);
            int x = h==HorizontalAlign::Left ? 20 : h==HorizontalAlign::Center ? 14 : 9;
            int y = v==VerticalAlign::Top ? 12 : v==VerticalAlign::Middle ? 8 : 5;
            expected.text("AB",Point{x,y});
            same(actual,expected);
            actual.clear();
            expected.clear();
            actual.text("AB",Rect{2,2,36,20},style);
            x = h==HorizontalAlign::Left ? 2 : h==HorizontalAlign::Center ? 14 : 27;
            y = v==VerticalAlign::Top ? 2 : v==VerticalAlign::Middle ? 8 : 15;
            expected.text("AB",Point{x,y});
            same(actual,expected);
        }
    TextStyle style;
    style.horizontal=HorizontalAlign::Center;
    actual.clear();
    expected.clear();
    actual.text("AB",Point{-1,0},style);
    expected.text("AB",Point{-7,0});
    same(actual,expected);
    actual.text("AB",Point{INT32_MIN,INT32_MAX},style);
    same(actual,expected);
}

static void wrapping() {
    Canvas c{64,48}, expected{64,48};
    TextStyle style;
    style.wrap=TextWrap::Word;
    style.lineSpacing=LineSpacing{2};
    CHECK(font::measure("AB  \r\nC",Size{11,40},style).height==16);
    auto size=font::measure("AB CDE",Size{11,40},style);
    CHECK(size.width==11 && size.height==25);
    c.text("AB CDE",Rect{4,5,11,40},style);
    expected.text("AB",Point{4,5});
    expected.text("CD",Point{4,14});
    expected.text("E",Point{4,23});
    same(c,expected);
    style.wrap=TextWrap::Character;
    c.clear(); expected.clear();
    c.text("é😁X",Rect{2,3,18,40},style);
    expected.text("é😁",Point{2,3});
    expected.text("X",Point{2,17});
    same(c,expected);
    style.wrap=TextWrap::None;
    style.overflow=TextOverflow::Ellipsis;
    c.clear(); expected.clear();
    c.text("ABCDEF",Rect{0,0,29,7},style);
    expected.text("AB...",Point{0,0});
    same(c,expected);
    c.clear(); expected.clear();
    c.text("ABCDEF",Rect{0,0,16,7},style);
    same(c,expected);
    c.text("A\nB\nC",Rect{0,0,29,16},style);
    expected.text("A",Point{0,0});
    expected.text("B...",Point{0,9});
    same(c,expected);
    style.wrap=TextWrap::Word;
    style.overflow=TextOverflow::Clip;
    c.clear(); expected.clear();
    c.text("AB",Rect{3,2,2,16},style);
    expected.region({3,2,2,16}).text("A\nB",Point{0,0},style);
    same(c,expected);
    c.clear();
    style.overflow=TextOverflow::Ellipsis;
    style.weight=font::Weight::Bold;
    style.scale=Scale{2};
    style.horizontal=HorizontalAlign::Center;
    c.region({5,5,50,38}).text("Café AB\nRADIO",Rect{-2,-1,54,41},style);
    for (int y=0;y<48;++y) for (int x=0;x<64;++x)
        if (x<5 || x>=55 || y<5 || y>=43) CHECK(c.data()[y*64+x]==background);
    report(c);
}

int main() {
    metrics();
    boldBounds();
    anchors();
    wrapping();
}
