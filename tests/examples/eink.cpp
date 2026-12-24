#include "../../examples/showroom/show.hpp"
#include "../../examples/radio/styles.hpp"
#include "../../examples/pixelart/pixel_editor.hpp"
#include "../../examples/pixelart/art.hpp"
#include "../../examples/showroom/reading.hpp"
#include "../../examples/showroom/reading/terminal_glyphs.hpp"
#include "../../examples/showroom/reading/glyphs.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>

using namespace amber8;
static void verify(const std::uint32_t* frame) {
    assert(frame);
    for (unsigned i=0;i<640*360;++i) {
        auto p=frame[i];
        auto gray=p&255;
        assert(p==gray*0x010101u && gray%17==0);
    }
}
int main(int argc,char** argv) {
    constexpr auto paper=demo::themeTones(demo::eink);
    static_assert(paper.size()==16 && paper[0]==Color{0xffffff} && paper[15]==Color{});
    for (int i=0;i<16;++i) assert(paper[i]==Color{unsigned(255-17*i)*0x010101u});
    for (auto t:{demo::phosphor,demo::amber,demo::ice}) {
        auto tones=demo::themeTones(t);
        assert(tones.front()==Color{} && tones.back()==t.accent);
        for (int i=1;i<16;++i) assert(tones[i]!=tones[i-1]);
    }
    // Native terminal glyphs are true 8x12 cells, with exact integer scaling.
    static_assert(sizeof(demo::reading::terminalGlyphs)==95*12);
    Canvas native{8,12}, doubled{16,24};
    native.clear(Color{0xffffff}); doubled.clear(Color{0xffffff});
    demo::reading::terminalText(native,0,0,"Hg",1,Color{});
    demo::reading::terminalText(doubled,0,0,"Hg",2,Color{});
    unsigned foreground=0;
    for(int y=0;y<12;++y) for(int x=0;x<8;++x) {
        auto p=native.data()[y*8+x];
        foreground+=p==0;
        assert(p==0 || p==0xffffff);
        for(int dy=0;dy<2;++dy) for(int dx=0;dx<2;++dx)
            assert(doubled.data()[(2*y+dy)*16+2*x+dx]==p);
    }
    assert(foreground>0 && foreground<96);
    assert(demo::reading::glyphs['x'-32].height==10);
    // Compare every native cell to the independently retained BDF master.
    Canvas cells(760,12);
    std::string ascii;
    for (int c=32;c<127;++c) ascii+=char(c);
    demo::reading::terminalText(cells,0,0,ascii,1,Color{0xffffff});
    for (int i=0;i<95;++i) for (int y=0;y<12;++y) for (int x=0;x<8;++x)
        assert(cells.data()[y*760+i*8+x]==((demo::reading::terminalGlyphs[i][y]&(128>>x))?0xffffff:0));
    auto xRows=demo::reading::terminalGlyphs['x'-32];
    int xHeight=0; for(int i=0;i<12;++i) xHeight+=xRows[i]!=0;
    assert(2*xHeight==demo::reading::glyphs['x'-32].height);
    // Exercise the same portable showroom used by both native and browser.
    for (int scene:{0,1,5,6,7,8,9,10}) {
        auto frame=step(scene,-1,3);
        assert(palette()==3);
        verify(frame);
        if (argc>1) {
            std::ofstream image(std::string(argv[1])+"-"+std::to_string(scene)+".ppm",std::ios::binary);
            image<<"P6\n640 360\n255\n";
            for(unsigned i=0;i<640*360;++i) {
                auto gray=char(frame[i]&255);
                for(int j=0;j<3;++j) image.put(gray);
            }
        }
        assert(!step(scene,-1,-1));
    }
    // The bottom-right 4-bit panel must show each distinct tone, and actual
    // source artwork (not just the swatches) must include all 16 indices.
    auto comparison=step(7,-1,3);
    verify(comparison);
    for (unsigned i=0;i<16;++i)
        assert(comparison[204*640+324+i*19]==paper[i].value());
    bool used[16]{};
    for (unsigned y=0;y<64;++y) for (unsigned x=0;x<96;++x) {
        int v=artwork::radio4.at(x,y);
        if(v>=0) used[v]=true;
    }
    for (unsigned y=0;y<48;++y) for (unsigned x=0;x<96;++x) {
        int v=artwork::lake4.at(x,y);
        if(v>=0) used[v]=true;
    }
    for (bool included:used) assert(included);
    PixelEditor editor{artwork::star3};
    verify(drawEditor(editor,3,""));
    for (int i=0;i<8;++i) assert(swatch(i)==demo::artworkRamp(demo::eink)[i].value());
    assert(step(0,-1,0) && palette()==0);
    std::puts("E Ink preview: 16-tone ramps, neutral palette, shared scenes, editor, and idle passed");
}
