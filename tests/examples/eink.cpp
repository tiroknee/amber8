#include "../../examples/showroom/show.hpp"
#include "../../examples/radio/styles.hpp"
#include "../../examples/pixelart/pixel_editor.hpp"
#include "../../examples/pixelart/art.hpp"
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
    // Exercise the same portable showroom used by both native and browser.
    for (int scene:{0,1,5,6,7,8,9}) {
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
    PixelEditor editor{artwork::star3};
    verify(drawEditor(editor,3,""));
    for (int i=0;i<8;++i) assert(swatch(i)==demo::artworkRamp(demo::eink)[i].value());
    assert(step(0,-1,0) && palette()==0);
    std::puts("E Ink preview: 16-tone ramps, neutral palette, shared scenes, editor, and idle passed");
}
