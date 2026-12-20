#include "../../examples/showroom/spectrum.hpp"
#include <cassert>
#include <vector>

int main() {
    for (auto theme:{amber8::phosphor,amber8::ice,amber8::amber}) {
        amber8::Canvas ref,canvas;
        demo::spectrum(canvas,theme,0,5,true);
        std::vector<amber8::Color> texture(canvas.data(),canvas.data()+640*360);
        unsigned prev=0;
        int fps=5;
        for (unsigned ms=1;ms<demo::scanDuration;ms+=37) {
            int rate=5+int(ms/510);
            ScanDamage damage{};
            demo::updateSpectrum(canvas,theme,prev,ms,fps,rate,damage);
            demo::spectrum(ref,theme,ms,rate,true);
            for (int i=0;i<damage.count;++i) {
                auto r=damage.regions[i];
                assert(r.x>=0 && r.y>=0 && r.x+r.w<=640 && r.y+r.h<=360);
                for (int y=r.y;y<r.y+r.h;++y) {
                    int start=y*640+r.x;
                    std::copy_n(canvas.data()+start,r.w,texture.data()+start);
                }
            }
            assert(std::equal(texture.begin(),texture.end(),ref.data()));
            prev=ms;
            fps=rate;
        }
    }
}
