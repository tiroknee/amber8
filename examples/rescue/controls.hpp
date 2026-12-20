#pragma once
// Adapted from Phosphor lakeside.hpp a2bdb4f, copyright 2026 tiroknee (MIT, see LICENSE and REVISION).
#include "rescue.hpp"

namespace rescue {
enum Command { Enter=256, Escape, Tab, Erase, Up, Down };

inline bool press(Game& game,HighScores& scores,int k,uint32_t seed) {
    if(game.stage==Stage::Complete){
        if(k==Enter)game.continueShift();
        else if(k==Escape)game.stage=Stage::Over;
    }else if(game.showScores){
        if(game.stage==Stage::Over&&k==Enter)game.start(game.mode,false,seed);
        else if(game.stage==Stage::Over&&k=='M')game.start(game.mode,true,seed);
        else if(k==Escape||k==Tab||k==Enter)game.showScores=false;
    }else if(game.entering(scores)){
        if(k>='A'&&k<='Z'&&game.initials.size()<3)game.initials+=char(k);
        else if(k==Erase&&!game.initials.empty())game.initials.pop_back();
        else if(k==Escape)game.entryDone=true;
        else if(k==Enter&&game.initials.size()==3){
            game.scoreRank=scores.insert(game.initials,game.score);
            scores.saveFailed=!scores.save();
            game.entryDone=game.showScores=true;
        }
    }else if(k==Tab&&(game.stage==Stage::Select||game.stage==Stage::Over)){
        game.showScores=true;
    }else if(game.stage==Stage::Select){
        if(k==Escape)return false;
        else if(k==Enter)game.start(game.mode,false,seed);
        else if(k=='1')game.mode=Mode::Free;
        else if(k=='2')game.mode=Mode::Arcade;
        else if(k=='W'||k=='S'||k==Up||k==Down)
            game.mode=game.mode==Mode::Free?Mode::Arcade:Mode::Free;
    }else if(game.stage==Stage::Play&&k>='0'&&k<='6'){
        game.skyPreview=k-'0';
        if(k=='0')game.weatherPreview=-1;
    }else if(game.stage==Stage::Play&&k=='V'){
        game.cycleWeather();
    }else if(game.stage==Stage::Over||game.paused){
        if(k==Escape)return false;
        else if(k=='M')game.start(game.mode,true,seed);
        else if(k==Enter){
            if(game.paused){game.paused=false;game.idle=0;}
            else game.start(game.mode,false,seed);
        }
    }else if(k==Escape)game.pause();
    else game.key(k,true);
    return true;
}

// Subdivide elapsed time before the original 100 ms physics guard. A slow
// presentation should not slow the mission clock or skip a rescue.
inline void advance(Game& game, uint64_t ms) {
    while (ms && game.active()) {
        auto step=std::min<uint64_t>(ms,100);
        game.advance(step/1000.);
        ms-=step;
    }
}
}
