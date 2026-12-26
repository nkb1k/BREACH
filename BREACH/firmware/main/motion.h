#pragma once
#include "view.h"

namespace breach {
struct Axes {float x=0,y=0,z=0;};
// Require a contiguous quiet interval. A moving power-up can retry while
// rendering, without delaying USB, the display or the voice task.
struct Calibration {
    Axes anchor{},rate{},sum{},acc{};
    unsigned n=0;
    static float delta(Axes a,Axes b){
        return std::max({std::abs(a.x-b.x),std::abs(a.y-b.y),std::abs(a.z-b.z)});
    }
    bool add(Axes a,Axes w){
        if(!n||delta(a,anchor)>.045f||delta(w,rate)>1.8f){
            n=0;anchor=a;rate=w;sum={};acc={};
        }
        if(delta(w,{})>12.f){n=0;return false;}
        acc.x+=a.x;acc.y+=a.y;acc.z+=a.z;
        sum.x+=w.x;sum.y+=w.y;sum.z+=w.z;
        return ++n>=32;
    }
    Axes bias() const {return {sum.x/n,sum.y/n,sum.z/n};}
    Axes gravity() const {return {acc.x/n,acc.y/n,acc.z/n};}
};
struct Motion {
    // Native sensor axes -> display right, up, out. A stationary upright
    // hold resolves the in-plane mounting rotation even after a flat boot.
    int up=1,normal=1;
    Axes bias{};
    float ex=0,ey=0,baseline=0,still=0,flat=0,upright=0;
    bool horizontal=false;
    Axes screen(Axes a) const {
        float s=up<0?-1.f:1.f;
        return {normal*s*(std::abs(up)==2?a.x:-a.y),s*(std::abs(up)==2?a.y:a.x),normal*a.z};
    }
    static Axes unit(Axes a){
        float k=1.f/std::sqrt(std::max(.01f,a.x*a.x+a.y*a.y+a.z*a.z));
        return {a.x*k,a.y*k,a.z*k};
    }
    void center(Axes a){
        a=unit(a);
        if(std::abs(a.z)>.55f)normal=a.z>0?1:-1;
        horizontal=std::abs(a.z)>.94f;
        if(!horizontal){
            if(std::abs(a.x)>std::abs(a.y))up=a.x>0?1:-1;
            else up=a.y>0?2:-2;
        }
        Axes g=screen(a);
        baseline=std::atan2(g.y,g.z);
        ex=ey=flat=still=upright=0;
    }
    void step(Axes a,Axes w,float dt){
        dt=std::clamp(dt,0.f,.08f);
        float norm=a.x*a.x+a.y*a.y+a.z*a.z;
        bool gravity=norm>.76f&&norm<1.3f;
        a=unit(a);
        auto dead=[](float v){return std::abs(v)<.42f?0.f:v;};
        Axes r=screen({dead(w.x-bias.x),dead(w.y-bias.y),dead(w.z-bias.z)});
        still=gravity && std::abs(r.x)+std::abs(r.y)+std::abs(r.z)<1.2f?still+dt:0;
        if(still>.4f){
            bias.x+=dt*(w.x-bias.x);bias.y+=dt*(w.y-bias.y);bias.z+=dt*(w.z-bias.z);
        }
        flat=gravity&&std::abs(a.z)>.965f&&a.x*a.x+a.y*a.y<.0064f?flat+dt:0;
        upright=gravity&&std::abs(a.z)<.66f?upright+dt:0;
        if((!horizontal&&flat>.3f)||(horizontal&&upright>.35f&&still>.1f)){
            center(a);return;
        }
        // Inverse rotation of the eye ray. Gravity fixes pitch, but gives no
        // absolute yaw when held upright, so only that component decays.
        float d=.01745329252f*dt,z=std::sqrt(std::max(0.f,1-ex*ex-ey*ey));
        float x=ex+d*(r.z*ey-r.y*z),y=ey+d*(r.x*z-r.z*ex);
        Axes g=screen(a);
        if(horizontal&&gravity&&g.z>.65f){
            float k=dt*5;
            x+=(g.x-x)*k;y+=(g.y-y)*k;
            if(flat>.16f){x*=1-12*dt;y*=1-12*dt;}
        }else{
            x*=1-dt*(still>.25f?.025f:.12f);
            if(gravity&&!horizontal&&g.y>.25f){
                float pitch=std::sin(std::atan2(g.y,g.z)-baseline);
                y+=(pitch-y)*dt*2.6f;
            }else y*=1-dt*.15f;
        }
        float k=.64f/std::sqrt(std::max(.64f*.64f,x*x+y*y));
        ex=x*k;ey=y*k;
    }
    View view()const{
        auto soft=[](float x){return std::copysign(std::max(0.f,std::abs(x)-.018f)*2.55f,x);};
        return View::project(soft(ex),soft(-ey));
    }
};
}
