#pragma once
#include "keepsake.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace breach {
// Only small preferences and dates are persisted. No input trace, file or audio data.
struct Habits {
    uint16_t lastSeen=0, watered=0, midnight=0, painted=0;
    uint8_t station=0, theme=0, costume=0, growth=0, picture=0, treasure=0;
    uint8_t skies[7]{}, latest=0, tucked=0, corner=4;
    bool valid()const{
        return station<=4 && theme<4 && costume<=3 && growth<=6 && picture<=8 &&
            (!treasure||Keepsakes::valid(treasure))&&(!latest||Keepsakes::valid(latest))&&
            tucked<=1 && corner<=8 && *std::max_element(skies,skies+7)<=20;
    }
    void enjoy(unsigned sky){
        if(sky>6)return;
        for(int i=0;i<7;++i)skies[i]=std::clamp(int(skies[i])+(i==int(sky)?3:-1),0,20);
    }
};
enum class Trip : uint8_t { Plain, Ball, Parcel, Sketch };
struct Playroom {
    Habits saved;
    float next=65, calm=0, wake=0, curtain=0, storm=0, cover=0, loss=0, shy=0;
    float ball=83, velocity=0, bounce=0, rise=0, jam=0, pull=0, swing=0, spin=0;
    float favoriteWait=0;
    bool delivered=false, gaming=false, curtains=false, known=false, sneaking=false, reunion=false, seen=false, stormed=false;
    int lastTap=-1,wakes=0, snap=0;
    unsigned shown=0;
    Trip trip=Trip::Plain;
    void roll(float dt,float lean){
        for(float left=dt;left>0;left-=.016f){
            float d=std::min(.016f,left);
            velocity+=(-lean*335-velocity*1.85f)*d;
            ball+=velocity*d;
            if(ball<33||ball>133){
                ball=std::clamp(ball,33.f,133.f);velocity*=-.62f;
            }
            rise-=330*d;bounce+=rise*d;
            if(bounce<0){bounce=0;rise=rise<-24?-rise*.48f:0;}
            spin+=(-lean*18-24*swing-3.3f*spin)*d;
            swing=std::clamp(swing+spin*d,-1.f,1.f);
        }
    }
};
}
