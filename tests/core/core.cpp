#include <amber8/amber8.hpp>
#include <amber8/effects.hpp>
#include "../../examples/pixelart/pixel_editor.hpp"
#include "../../examples/radio/receiver.hpp"
#include "../../examples/radio/rnet.hpp"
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
    constexpr Color ink{0xffffff}, background{};
    PixelEditor editor;
    using Edit=PixelEditor::Command;
    auto cell=[](int n){return n*PixelEditor::cell+9;};
    auto col=[&](int n){return PixelEditor::left+cell(n);};
    auto row=[&](int n){return PixelEditor::top+cell(n);};
    for (int y=0;y<16;++y) {
        editor.apply(Edit::lighter);
        editor.press(col(0),row(y));
        CHECK(editor.drag(col(15),row(y)));
        editor.endStroke();
    }
    for (int y=0;y<16;++y) for (int x=0;x<16;++x)
        CHECK(editor.sprite().at(x,y)==y%8);
    auto painted=editor.sprite();
    editor.press(col(0),row(0),true);
    CHECK(editor.drag(col(15),row(15)));
    for (int i=0;i<16;++i) CHECK(editor.sprite().at(i,i)==-1);
    editor.apply(Edit::undo);
    CHECK(editor.sprite().data==painted.data);
    editor.apply(Edit::clear);
    CHECK(editor.sprite().at(15,15)==-1);
    editor.apply(Edit::undo);
    CHECK(editor.sprite().data==painted.data);
    editor.press(col(0),row(0),true);
    CHECK(!editor.drag(-1,-1));
    CHECK(editor.drag(col(15),row(0)));
    CHECK(editor.sprite().at(8,0)==0);
    editor.endStroke();
    CHECK(!editor.drag(col(8),row(0)));
    constexpr auto colors=ramp(Color{0xffb43e});
    static_assert(colors[0]==0 && colors[7]==0xffb43e);
    constexpr artwork::Packed<4,1,2> packed{{0xe4}};
    static_assert(packed.shade(0)==0 && packed.shade(1)==2 && packed.shade(2)==5 && packed.shade(3)==7);
    constexpr auto four=packed.expand(colors);
    constexpr auto eight=artwork::Packed<4,2,3,true>{{0x88,0xc6,0xfa,0xfd}}.expand(colors);
    static_assert(eight.at(0,0)==0 && eight.at(1,0)==-1 && eight.at(2,0)==int(colors[2].value()));
    static_assert(eight.at(1,1)==int(colors[5].value()) && eight.at(3,1)==0xffb43e && eight.at(4,1)==-1);
    static_assert(sizeof(Sprite<640,360>)==691200);
    Canvas spriteTest(8,4);
    spriteTest.clear(Color{0x123456});
    eight.draw(spriteTest,{0,0},SpriteStyle{Scale{2}});
    CHECK(spriteTest.data()[0]==0 && spriteTest.data()[2]==0x123456);
    CHECK(spriteTest.data()[31]==colors[7]);
    four.draw(spriteTest,{-1,0});
    CHECK(spriteTest.data()[0]==colors[2] && spriteTest.data()[2]==colors[7]);
    constexpr artwork::Packed<3,2,1> mono{{0x2a}};
    CHECK(mono.at(0,1)==1 && mono.at(1,1)==0);
    using font::Weight;
    CHECK(font::chars.size() == 95);
    CHECK(font::chars.size() + std::size(font::symbols) == 260);
    for (char32_t c : std::u32string_view(U"📻📶✉💬🔔🔋⚡📍"))
        CHECK(font::lookup(c));
    CHECK(font::width("©A😁")==27);
    CHECK(font::width("❤️")==8);
    CHECK(font::width("┌─┐")==18);
    CHECK(font::fit("é😁X",19)=="é😁");
    CHECK(font::fit("é😁X",18)=="é😁");
    CHECK(font::height("🙂")==12);
    for (std::string_view invalid : {"\x80","\xe0\x80\x80","\xf0\x9f","\xed\xa0\x80","\xf4\x90\x80\x80"})
        CHECK(font::decode(invalid)==0xfffd);
    for (char32_t c : std::u32string_view(U"😭🤣😂❤🙏😘🥰👍😍😁🙂😉👎😢😡😎"))
        CHECK(font::lookup(c));
    CHECK(!font::lookup(U'😀') && !font::lookup(U'🔥'));
    Canvas fallback(12,12), question(12,12);
    fallback.text("🦄", Point{0, 0});
    question.text("?", Point{0, 0});
    CHECK(std::equal(fallback.data(),fallback.data()+144,question.data()));
    for (std::size_t i=0; i<std::size(font::symbols); ++i) {
        auto& s=font::symbols[i];
        std::string_view utf=font::catalog[i];
        CHECK(font::lookup(font::decode(utf))==&s && utf.empty());
        Canvas tile(12,12);
        tile.text(font::catalog[i], Point{0, 0});
        int area=0;
        for(int r=0;r<s.height;++r)area+=__builtin_popcount(font::rows[s.offset+r]);
        CHECK(area>0 && std::count(tile.data(),tile.data()+144,ink)==area);
    }
    for (int ch = 32; ch <= 126; ++ch) {
        auto index = font::chars.find(char(ch));
        CHECK(index != std::string_view::npos);
        auto bits = font::glyph[index];
        CHECK((bits == 0) == (ch == ' '));
        CHECK(!(bits & 0xffe0e0e0e0e0e0e0ULL));
        for (std::size_t i = 0; i < index; ++i) CHECK(font::glyph[i] != bits);
        for (int scale = 1; scale <= 4; ++scale) {
            Canvas tile(6*scale, 8*scale);
            tile.text(font::chars.substr(index,1), Point{0, 0}, TextStyle{Scale{scale}});
            auto end = tile.data()+tile.width()*tile.height();
            auto count = std::count(tile.data(),end,ink);
            CHECK(count == __builtin_popcountll(bits)*scale*scale);
            Canvas heavy(6*scale,8*scale), faded(6*scale,8*scale);
            auto letter=font::chars.substr(index,1);
            heavy.text(letter, Point{0, 0}, TextStyle{Scale{scale}, ink, Weight::Bold});
            faded.text(letter, Point{0, 0}, TextStyle{Scale{scale}, ink, Weight::Bold, Opacity{.5}});
            for (int i=0;i<tile.width()*tile.height();++i) {
                auto v=heavy.data()[i];
                if (tile.data()[i]==ink) CHECK(v==ink);
                if (i%tile.width()==tile.width()-1 || ch==' ') CHECK(v==background);
                CHECK(faded.data()[i]==blend(background,Color{v},.5));
            }
        }
    }
    Canvas sample(48,32), clipped(30,24);
    sample.text("M", Point{0, 0}, TextStyle{Scale{1}, ink, Weight::Bold});
    CHECK(sample.data()[1]==ramp(ink)[2]); // custom M shoulder
    sample.clear();
    sample.text("H", Point{0, 0}, TextStyle{Scale{2}, ink, Weight::Bold});
    CHECK(sample.data()[2]==ramp(ink)[5]); // right edge
    CHECK(sample.data()[8*48+4]==ramp(ink)[4]); // crossbar
    sample.clear();
    TextStyle centered{Scale{4}, ink, Weight::Bold};
    centered.horizontal = HorizontalAlign::Center;
    sample.text("éy", Point{(font::width("éy",centered)+1)/2, 0}, centered);
    clipped.text("éy", Point{-3, -5}, TextStyle{Scale{4}, ink, Weight::Bold});
    for (int i=0;i<24;++i)
        CHECK(std::equal(clipped.data()+30*i,clipped.data()+30*(i+1),sample.data()+48*(i+5)+3));
    sample.clear();
    sample.text("H", Point{0, 0}, TextStyle{Scale{4}, ink, Weight::Bold, Opacity{1}, Spacing{0}});
    CHECK(sample.data()[20]==background);
    sample.clear();
    sample.text("─😁", Point{0, 0}, TextStyle{Scale{2}, ink, Weight::Bold});
    clipped.clear();
    clipped.text("─😁", Point{0, 0}, TextStyle{Scale{2}, ink, Weight::Regular});
    for (int i=0;i<24;++i)
        CHECK(std::equal(clipped.data()+30*i,clipped.data()+30*(i+1),sample.data()+48*i));
    Canvas canvas;
    canvas.clear(demo::phosphor.background);
    constexpr auto green=demo::phosphor.foreground;
    lake::Frame oracle;
    for (double a : {-.1, 0., .35, .5, .99, 1., 2.}) {
        canvas.rect({-3,351,700,40}, Color{0x124589}, Opacity{std::clamp(a,0.,1.)});
        oracle.box(-3, 351, 700, 40, a, 0x124589);
        canvas.pixel({639,0}, green, Opacity{std::clamp(a,0.,1.)});
        oracle.box(639, 0, 1, 1, a);
        for (int z : {1, 2, 4}) {
            std::string label = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ:>-. /%()+A";
            TextStyle style{Scale{z},green};
            style.opacity = Opacity{std::clamp(a,0.,1.)};
            style.spacing = Spacing{0};
            style.horizontal = HorizontalAlign::Center;
            // Match Phosphor's rightward rounding on odd widths.
            canvas.text(label, Point{320 + font::width(label,style)%2, z*30}, style);
            oracle.text(label, 320, z*30, z, a, true, green.value(), 0);
            CHECK(std::equal(oracle.pixels.begin(), oracle.pixels.end(), canvas.data()));
        }
    }
    rescue::coast::Coast coast;
    Canvas lines(rescue::coast::stride, 360);
    lines.clear(Color{});
    for (int x : {-10, 100, 421, 3000})
        for (int y : {-50, 100, 370}) {
            lines.line({100,100}, {x,y}, green, StrokeWidth{2});
            coast.line(100, 100, x, y, green.value(), 2);
        }
    CHECK(std::equal(coast.pixels.begin(), coast.pixels.end(), lines.data()));
    Canvas tiny(3, 2);
    tiny.line({INT_MIN,1}, {INT_MAX,1});
    tiny.rect({INT_MAX,0,3,1});
    tiny.pixel({-1,1});
    for (int i = 0; i < 6; ++i) CHECK(tiny.data()[i] == (i < 3 ? background : ink));

    Radio radio;
    Invalidation dirty;
    CHECK(dirty.consume());
    for (int i = 0; i < 1000; ++i) CHECK(!dirty.consume());
    demo::Receiver receiver;
    Canvas filtered{32,32};
    Effects effects{filtered};
    effects.configure(Opacity{.5},Opacity{.2});
    struct Rows final : ListProvider {
        std::size_t size() const override { return 1000000; }
        std::string_view title(std::size_t) const override { return "A"; }
    } rows;
    ListView results{rows,{0,0,28,26}};
    ScrollView panel{{0,0,32,32},{32,64}};
    char command[32]{};
    TextInput field{command,sizeof command};
    auto face=font::Font::open(font::Face::Next450,21);
    CHECK(face);
    TextStyle reading;
    reading.font=&face.value();
    auto prepared=TextLayout::prepare("North harbor",reading);
    CHECK(prepared);
    auto before = allocations;
    for (int i = 0; i < 100; ++i) {
        auto view=Viewport::fit({640,360},{1366,768});
        auto row=layout::row(view.bounds,i%6,6);
        auto position=view.map(row.x,row.y);
        CHECK(position);
        Event event=PointerEvent{*position,PointerAction::Move};
        CHECK(std::get<PointerEvent>(event).position.y==(i%6)*60);
        prepared.value().draw(filtered,Point{1,1});
        field.selectAll();
        CHECK(field.handle(TextEvent{"Café"}));
        field.draw({filtered},filtered.bounds(),i);
        results.press(Key::down);
        panel.scrollTo({0,i%2});
        auto content=panel.content(filtered);
        Widgets compact{content};
        compact.metrics={Scale{1},14,6,2,24,12,1};
        compact.style.weight=font::Weight::Bold;
        results.draw(compact);
        compact.toggle(Rect{0,16,24,12},true);
        CHECK(compact.buttonSize("A").height==14);
        results.scrollbar().draw({filtered},{28,0,4,32});
        filtered.circle({12,12},8,ramp(ink)[4],Opacity{.5});
        filtered.triangle({1,1},{12,3},{5,24},ink,StrokeWidth{2});
        filtered.roundRect(filtered.bounds(),CornerRadius{4},ramp(ink)[2]);
        filtered.ellipse(filtered.bounds(),ramp(ink)[7]);
        CHECK(effects.present([](auto, const auto&) { return true; }));
        dirty.invalidate();
        dirty.invalidate();
        CHECK(dirty.consume() && !dirty.consume());
        radio.draw(canvas);
        TextStyle body{Scale{2}, ink};
        body.horizontal = HorizontalAlign::Center;
        canvas.text("Café © 📻 😁", Point{0,0}, body);
        body.wrap = TextWrap::Word;
        body.overflow = TextOverflow::Ellipsis;
        body.weight = Weight::Bold;
        CHECK(font::measure("Café 123456789",Size{75,24},body).height>0);
        canvas.text("Café 123456789",Rect{10,10,75,24},body);
        canvas.text("MWm8@0Be", Point{0, 0}, TextStyle{Scale{1}, ink, Weight::Bold});
        canvas.text("Café 08", Point{0, 0}, TextStyle{Scale{3}, ink, Weight::Bold});
        std::uint8_t binary[8+eight.data.size()];
        CHECK(eight.view().writeTo(binary,sizeof binary));
        auto sprite=SpriteView::fromBytes(binary,sizeof binary);
        CHECK(sprite);
        canvas.blit(eight,{1,0,3,2},{8,8});
        canvas.blit(spriteTest,spriteTest.bounds(),{12,12});
        auto pixels=PixelView::fromRaw(spriteTest.data(),32,{8,4},8);
        CHECK(pixels);
        canvas.blit(pixels.value(),{0,1,8,2},{16,12});
        canvas.sprite(sprite.value(),{8,10},{Scale{2},Flip::Vertical,Rotation::Deg90});
        receiver.press(amber8::Key::right);
        receiver.press(amber8::Key::enter);
        CHECK(receiver.paint(canvas));
        Result<Point> point = Point{i, 1};
        CHECK(point);
        canvas.line(Point{0,0}, Point{i,2}, ink, StrokeWidth{1});
        canvas.rect(Rect{-2, 0, 3, 1}, ink, Opacity{.5});
        canvas.pixel(point.value());
        CHECK(canvas.data()[640+i] == ink);
        auto panel = canvas.region({10,10,100,60}).region({4,2,50,20});
        panel.invalidate();
        CHECK(!canvas.consumeRepaint().empty());
        panel.text("Panel", Point{0,0});
        CHECK(canvas.present([](auto, const auto& batch) { return !batch.empty(); }));
    }
    canvas.rect({0,37,640,302}, Color{0x071926}, Opacity{.48});
    CHECK(before == allocations);
    std::cout << "Primitive parity, idle and zero allocation checks passed\n";
}
