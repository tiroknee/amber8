#include <amber8/amber8.hpp>
#include <cassert>
#include <cstdio>
#include <string>
#include <fstream>
using namespace amber8;
int main() {
    using font::Face;
    using font::Font;
    assert(font::warmup());
    for (auto& symbol:font::symbols) {
        auto& cell=font::detail::cell(symbol.code);
        for (int r=0;r<symbol.height;++r)
            assert(cell.rows[r]==font::rows[symbol.offset+r]);
    }
    assert(!Font::open(Face::Pixel,0));
    assert(!Font::open(Face::Next450,1025));
    assert(!Font::fromBytes(nullptr,8,12));
    assert(!Font::fromBytes("not a valid font",16,16));
    auto pixel=Font::open(Face::Pixel,8);
    auto mono=Font::open(Face::Mono520,19);
    auto next=Font::open(Face::Next450,21);
    assert(pixel && mono && next);
    assert(mono.value().metrics().monospace && !next.value().metrics().monospace);
    assert(next.value().contains(U'é') && next.value().contains(U'🙂'));
    auto chain=Font::open(Face::Pixel,16,&next.value());
    assert(chain && chain.value().contains(U'é') && chain.value().contains(U'🙂'));
    assert(!pixel.value().contains(U'火'));
    TextStyle style;
    style.font=&pixel.value();
    Canvas old(600,32),newer(600,32);
    std::string all;
    for (int i=32;i<127;++i) all+=char(i);
    old.text(all,Point{0,0});
    newer.text(all,Point{0,0},style);
    assert(std::equal(old.data(),old.data()+600*32,newer.data()));
    style.font=&next.value();
    const std::string label="Café 07:30";
    auto prepared=TextLayout::prepare(label,style);
    assert(prepared);
    auto& line=prepared.value();
    assert(line.size().width==font::width(label,style));
    assert(line.size().height==font::height(label,style));
    assert(line.baseline()==next.value().metrics().ascent);
    assert(line.caret(3).x==line.caret(4).x);
    assert(line.caret(5).x>line.caret(3).x);
    assert(line.hitTest(line.caret(5))==5);
    assert(line.caret(label.size()).x==line.size().width);
    assert(font::fit(label,line.size().width,style)==label);
    for(int x=0;x<line.size().width;++x) {
        auto prefix=font::fit(label,x,style);
        assert(prefix.size()!=4 && prefix.size()<label.size());
    }
    auto fallback=TextLayout::prepare("火",style);
    assert(fallback && fallback.value().size().width==font::width("?",style));
    assert(font::width("a\x80",style)==font::width("a?",style));
    assert(font::width(std::string_view("A\0B",3),style)==font::width("A?B",style));
    TextRun runs[]={{"Meet at ",next.value(),Color{0xffffff}},{"12:30",mono.value(),Color{0xffaa44}}};
    auto mixed=TextLayout::compose(runs,2);
    assert(mixed && mixed.value().baseline()>=line.baseline());
    assert(mixed.value().caret(8).x==font::width("Meet at ",style));
    assert(mixed.value().hitTest(mixed.value().caret(9))==9);
    auto field=TextLayout::prepare("A\r\nB",style);
    assert(field && field.value().caret(3).y>0);
    for (auto wrap:{TextWrap::Word,TextWrap::Character}) {
        style.wrap=wrap;
        style.lineSpacing=LineSpacing{3};
        auto p=TextLayout::prepare("Several words in a small box",style,{90,200});
        assert(p && p.value().size().height>line.size().height);
        auto tight=TextLayout::prepare("Wé",style,{1,100});
        assert(tight && tight.value().size().height>line.size().height);
    }
    style.overflow=TextOverflow::Ellipsis;
    auto clipped=TextLayout::prepare("Hello world",style,{70,32});
    assert(clipped && clipped.value().size().width<=70);
    Canvas canvas(240,100);
    auto sub=canvas.region({5,10,150,31});
    line.draw(sub,{-2,-3},Color{0xeeeeee});
    for (int i=0;i<240*100;++i)
        if (i%240<5 || i%240>=155 || i/240<10 || i/240>=41) assert(canvas.data()[i]==0);
    Widgets ui{canvas};
    ui.style.font=&next.value();
    assert(ui.buttonSize(label).width==line.size().width+26);
    ui.button({0,0,190,40},label,true);
    char buffer[64]="Météo 18:30";
    TextInput input{buffer,sizeof buffer};
    input.selectAll();
    input.draw(ui,{0,50,60,42},0);
    assert(input.scrollX()>0);
    // Output a real software frame for native/WASM comparison.
    for (int i=0;i<240*100;++i) std::printf("%06x",unsigned(canvas.data()[i]));
    std::puts("");
}
