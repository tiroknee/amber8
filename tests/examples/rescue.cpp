// Compare independent game builds with identical synthetic inputs and seeds.
#define rescue original
#include <rescue.hpp>
#undef rescue
#include "../../examples/rescue/controls.hpp"
#include <cassert>
#include <iostream>

int main() {
    rescue::HighScores scores;
    rescue::Game flight;
    flight.start(rescue::Mode::Free,true,8);
    auto input=[&](int k){return rescue::press(flight,scores,k,8);};
    assert(input('2') && flight.mode==rescue::Mode::Arcade);
    assert(input(rescue::Enter) && flight.active());
    input('W');
    rescue::advance(flight,900);
    flight.key('W',false);
    assert(!flight.landed && flight.y<150 && flight.time>.89);
    input(' ');
    rescue::advance(flight,500);
    assert(flight.lower && flight.length>0);
    input(rescue::Escape);
    double paused=flight.time;
    rescue::advance(flight,2000);
    assert(!flight.active() && !flight.lower && flight.time==paused);
    input(rescue::Enter);
    assert(flight.active());
    input(rescue::Escape);
    input('M');
    assert(flight.stage==rescue::Stage::Select && !input(rescue::Escape));
    original::Game old;
    rescue::Game game;
    old.start(original::Mode::Free);
    old.birds.seed=1984;
    game.start(rescue::Mode::Free,false,1984);
    lake::Frame reference;
    rescue::gfx::Frame frame;
    int frames=0;
    auto compare=[&] {
        assert(old.x==game.x && old.y==game.y && old.time==game.time);
        original::draw(reference,old,{});
        rescue::draw(frame,game,{});
        for (int i=0;i<640*360;++i) if(reference.pixels[i]!=frame.data()[i]){
            std::cerr<<"rescue frame "<<frames<<" at "<<i%640<<","<<i/640
                     <<" expected "<<std::hex<<reference.pixels[i]<<" got "<<frame.data()[i]<<"\n";
            std::exit(1);
        }
        ++frames;
    };
    for (int i=0;i<900;++i) {
        auto key=[&](int k,bool down){ old.key(k,down); game.key(k,down); };
        if (i==0) key('W',true);
        if (i==28) { key('W',false); key('A',true); }
        if (i==50) key(' ',true);
        if (i==95) key(' ',false);
        if (i==130) old.boost=game.boost=true;
        old.advance(1./30);
        game.advance(1./30);
        if (i%45==0) compare();
    }
    for (int i=0;i<6;++i) {
        old.skyPreview=game.skyPreview=i+1;
        old.weatherPreview=game.weatherPreview=i;
        compare();
    }
    std::cout<<"Sound Rescue parity passed for "<<frames<<" frames\n";
}
