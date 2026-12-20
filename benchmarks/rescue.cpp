// Matched game draw calls. Exclude SDL, file I/O, physics and clock effects.
#define rescue original
#include <rescue.hpp>
#undef rescue
#include "../examples/rescue/rescue.hpp"
#include <chrono>
#include <fstream>
#include <iostream>

int main(int argc,char** argv) {
    lake::Frame old;
    rescue::gfx::Frame port;
    original::Game a;
    rescue::Game b;
    a.start(original::Mode::Free);
    a.birds.seed=1984;
    b.start(rescue::Mode::Free,false,1984);
    original::HighScores first;
    rescue::HighScores second;
    std::array<double,300> before{},after{};
    auto time=[](auto draw){
        auto start=std::chrono::steady_clock::now();
        draw();
        return std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();
    };
    for(int i=-30;i<300;++i) {
        a.w=b.w=i<0;
        a.a=b.a=i>=0;
        a.lower=b.lower=i>=45 && i<100;
        a.advance(1./30);
        b.advance(1./30);
        auto source=[&]{original::draw(old,a,first);};
        auto target=[&]{rescue::draw(port,b,second);};
        if(i<0) { source(); target(); }
        else if(i%2){ before[i]=time(source); after[i]=time(target); }
        else { after[i]=time(target); before[i]=time(source); }
        if(!std::equal(old.pixels.begin(),old.pixels.end(),port.data())) {
            std::cerr<<"Flight frame mismatch at "<<i<<"\n";
            return 1;
        }
        if(i==84 && argc==2) {
            std::ofstream image(argv[1],std::ios::binary);
            image<<"P6\n640 360\n255\n";
            for(int j=0;j<640*360;++j)
                for(int shift:{16,8,0}) image.put(char(port.data()[j]>>shift));
            if(!image) return 1;
        }
    }
    auto report=[](const char* name,auto& samples){
        std::sort(samples.begin(),samples.end());
        std::cout<<"{\"engine\":\""<<name<<"\",\"median_us\":"<<(samples[149]+samples[150])/2
                 <<",\"p95_us\":"<<samples[284]<<",\"frames\":300}"<<std::endl;
    };
    report("phosphor",before);
    report("amber8",after);
}
