#pragma once
#include "home.h"
struct ActivityClock {
    double since=-1;
    breach::Presence read(double now,double idle,bool enable){
        using P=breach::Presence;
        if(!enable||!std::isfinite(idle)||idle<0){since=-1;return P::Private;}
        if(idle>=300){since=-1;return P::Away;}
        if(since<0||idle>120)since=now;
        return now-since>=1200&&idle<120?P::Working:P::Active;
    }
    static unsigned packet(unsigned minute,unsigned day,unsigned weather,breach::Presence p){
        return minute|((day&65535)<<11)|(weather<<27)|(unsigned(p)<<29);
    }
};
