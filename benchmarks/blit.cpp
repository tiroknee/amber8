// Synthetic scrolling panorama. Compare only rendering, excluding presentation.
#include <amber8/canvas.hpp>
#include <array>
#include <chrono>
#include <cstdio>

int main() {
    constexpr int stride=2986, width=640, height=360, samples=300;
    std::vector<std::uint32_t> source(stride*height);
    for (unsigned i=0;i<source.size();++i) source[i]=(i*7919u)&0xffffff;
    auto pixels=amber8::PixelView::fromRaw(source.data(),source.size(),{stride,height},stride);
    if (!pixels) return 1;
    amber8::Canvas manual{width,height}, clipped{width,height};
    std::array<double,samples> before{}, after{};
    auto measure=[](auto draw) {
        auto start=std::chrono::steady_clock::now();
        draw();
        return std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();
    };
    for (int i=-30;i<samples;++i) {
        const int x=(i+30)*(stride-width)/(samples+29);
        auto rows=[&] {
            for (int y=0;y<height;++y)
                std::copy_n(source.data()+stride*y+x,width,manual.data()+width*y);
        };
        auto blit=[&] { clipped.blit(pixels.value(),{x,0,width,height},{0,0}); };
        if (i<0) { rows(); blit(); }
        else if (i%2) { before[i]=measure(rows); after[i]=measure(blit); }
        else { after[i]=measure(blit); before[i]=measure(rows); }
        if (!clipped.pending().full() ||
            !std::equal(manual.data(),manual.data()+width*height,clipped.data())) return 1;
        clipped.present([](auto,const auto&){return true;});
    }
    auto report=[](const char* method,auto& times) {
        std::sort(times.begin(),times.end());
        std::printf("%s median %.3f us, p95 %.3f us\n",method,(times[149]+times[150])/2,times[284]);
    };
    report("Row copies",before);
    report("Surface::blit",after);
}
