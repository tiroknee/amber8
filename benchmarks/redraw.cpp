#include <sdl3/display.hpp>
#include "../examples/radio/receiver.hpp"
#include <ctime>
#include <iostream>
int main(){
    using namespace amber8::sdl;
    require(SDL_Init(SDL_INIT_VIDEO));
    {
    Display d("CPU comparison",640,360,1,false,false);
    demo::Receiver radio;
    amber8::Canvas canvas;
    auto paint=[&](){
      if(radio.paint(canvas)){d.upload(canvas.data());d.compose();d.present();}
    };
    paint(); SDL_Delay(500);
    for(int rate:{60,0,1,0,60}){
      auto before=d.presents;
      auto start=SDL_GetTicksNS();
      auto cpu=std::clock();
      for(int i=0;i<180;++i){
        SDL_PumpEvents();
        if(rate==60 || (rate==1 && i%60==0))radio.dirty.invalidate();
        paint();
        auto target=start+(i+1)*1000000000ull/60;
        auto now=SDL_GetTicksNS();
        if(target>now)SDL_DelayNS(target-now);
      }
      std::cout<<rate<<" Hz, "<<d.presents-before<<" presents, "<<100.*(std::clock()-cpu)/CLOCKS_PER_SEC/((SDL_GetTicksNS()-start)*1e-9)<<"% core"<<std::endl;
    }
    }
    SDL_Quit();
}
