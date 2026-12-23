#include "../../examples/radio/styles.hpp"
#include "../../examples/showroom/spectrum.hpp"
#include <cassert>
#include <vector>

int main() {
    for (auto theme:{demo::phosphor,demo::ice,demo::amber,demo::eink}) {
        amber8::Canvas ref,canvas;
        demo::spectrum(canvas,theme,0,5,true);
        std::vector<std::uint32_t> texture(canvas.data(),canvas.data()+640*360);
        canvas.present([](auto, const auto&) { return true; });
        unsigned prev=0;
        int fps=5;
        for (unsigned ms=1;ms<demo::scanDuration;ms+=37) {
            int rate=5+int(ms/510);
            demo::updateSpectrum(canvas,theme,prev,ms,fps,rate);
            demo::spectrum(ref,theme,ms,rate,true);
            canvas.present([&](auto pixels, const amber8::DirtyRegions& regions) {
                assert(!regions.full());
                for (auto r : regions) {
                    assert(r.x>=0 && r.y>=0 && r.x+r.width<=640 && r.y+r.height<=360);
                    for (int y=r.y;y<r.y+r.height;++y) {
                        int start=y*640+r.x;
                        std::copy_n(pixels+start,r.width,texture.data()+start);
                    }
                }
                return true;
            });
            assert(std::equal(texture.begin(),texture.end(),ref.data()));
            prev=ms;
            fps=rate;
        }
    }
}
