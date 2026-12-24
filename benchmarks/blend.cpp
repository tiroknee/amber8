// Isolate candidate kernels from presentation and the public Canvas dispatcher.
#include <amber8/canvas.hpp>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>

using namespace amber8;
using Word = std::uint32_t;
constexpr Color tint{0x071926}, flash{0xd8f7ff};
struct Area { int w, h, pitch; };

template<class T, bool combined = false>
static void table(Word* pixels, Area a, Color color, double alpha) {
    T red[256], green[256], blue[256];
    for (unsigned i=0; i<256; ++i) {
        auto c=blend(Color{i*0x010101u},color,alpha);
        if constexpr (combined) c=blend(c,flash,.37);
        if constexpr (sizeof(T)==1) {
            red[i]=c.value()>>16;
            green[i]=c.value()>>8;
        } else {
            red[i]=c.value()&0xff0000;
            green[i]=c.value()&0xff00;
        }
        blue[i]=c.value()&255;
    }
    for (int y=0; y<a.h; ++y) {
        auto p=pixels+y*a.pitch;
        for (int x=0; x<a.w; ++x) {
            Word c=p[x];
            Word r=red[(c>>16)&255], g=green[(c>>8)&255], b=blue[c&255];
            if constexpr (sizeof(T)==1) p[x]=(r<<16)|(g<<8)|b;
            else p[x]=r|g|b;
        }
    }
}

template<bool reuse>
static void scalar(Word* pixels, Area a, Color color, double alpha) {
    Word previous=0xffffffffu, result=0;
    for (int y=0; y<a.h; ++y) {
        auto p=pixels+y*a.pitch;
        for (int x=0; x<a.w; ++x) {
            if (!reuse || p[x]!=previous) {
                previous=p[x];
                result=blend(Color{previous},color,alpha).value();
            }
            p[x]=result;
        }
    }
}

using Kernel=void(*)(Word*,Area,Color,double);
static void twice(Word* pixels, Area a, Color color, double alpha) {
    table<std::uint8_t>(pixels,a,color,alpha);
    table<std::uint8_t>(pixels,a,flash,.37);
}

static void measure(Area a, bool flat, bool pair, int trial, bool canvasOnly) {
    const int count=std::max(1,1024/(a.w*a.h));
    Canvas source(a.pitch,a.h*count);
    const int size=a.pitch*a.h*count;
    for (int i=0;i<size;++i) source.data()[i]=flat ? 0x89ffad : (i*2654435761u)&0xffffff;
    auto work=source.clone();
    const char* names[]={"scalar","byte","word","reuse","twice","combined","canvas"};
    Kernel fns[]={scalar<false>,table<std::uint8_t>,table<Word>,scalar<true>,twice,
                  table<std::uint8_t,true>,nullptr};
    int first=canvasOnly ? 6 : pair ? 4 : 0;
    int methods=canvasOnly ? 1 : pair ? 2 : (flat || a.w==4) ? 4 : 3;
    std::array<std::array<double,300>,7> times{};
    std::array<unsigned,7> hashes{};
    for (int sample=-30;sample<300;++sample) {
        for (int k=0;k<methods;++k) {
            int m=first+(sample+30+trial+k)%methods;
            std::copy_n(source.data(),size,work.data());
            auto fn=fns[m];
            auto start=std::chrono::steady_clock::now();
            for (int j=0;j<count;++j) {
                double alpha=(sample+j)%2 ? .29 : .48;
                if (fn) fn(work.data()+j*a.h*a.pitch,a,tint,alpha);
                else work.rect({0,j*a.h,a.w,a.h},tint,Opacity{alpha});
            }
            auto end=std::chrono::steady_clock::now();
            if (sample>=0)
                times[m][sample]=std::chrono::duration<double,std::nano>(end-start).count()/count;
            // Compare both opacity patterns including untouched padding, outside timing.
            if (sample< -28) {
                for (int i=0;i<size;++i) {
                    Color c{source.data()[i]};
                    if (i%a.pitch<a.w) {
                        c=blend(c,tint,(sample+i/(a.pitch*a.h))%2 ? .29 : .48);
                        if (pair) c=blend(c,flash,.37);
                    }
                    if (work.data()[i]!=c.value()) std::abort();
                }
            }
            hashes[m]=hashes[m]*131+work.data()[(sample+30)%a.w];
        }
    }
    for (int m=first;m<first+methods;++m) {
        if (hashes[m]!=hashes[first]) std::abort();
        std::printf("%d,%d,%d,%d,%d,%s,%08x",trial,a.w,a.h,a.pitch,int(flat),names[m],hashes[m]);
        for (auto ns:times[m]) std::printf(",%.2f",ns);
        std::puts("");
    }
}

int main(int argc,char**) {
    bool canvasOnly=argc>1;
    for (int trial=1;trial<=3;++trial) {
        for (Area a : {Area{4,4,4}, {16,16,16}, {32,16,32}, {640,1,640},
                       {32,32,32}, {64,32,80}, {4,512,16}, {64,64,64}, {640,302,640}})
            measure(a,false,false,trial,canvasOnly);
        if (!canvasOnly) {
            measure({4,4,4},true,false,trial,false);
            measure({640,302,640},false,true,trial,false);
        }
        std::fflush(stdout);
    }
}
