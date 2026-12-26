#pragma once
#include <algorithm>
#include <cmath>

namespace breach {
struct Offset { int x=0,y=0; };
struct View {
    Offset sky,back,rack{0,7},pet,near;
    Offset window() const {return {back.x+13,back.y};}
    // X and depth are measured in pixels of the level floor. The rear edge
    // (72) follows the back wall, the front edge (108) stays on the bezel.
    // In projected depth coordinates, both magnification and parallax are linear.
    static constexpr float rear=72,lip=108;
    static float magnification(float depth){return 1.f+(depth-95.f)*.0066f;}
    float parallax(float depth) const {return (lip-depth)/(lip-rear);}
    float floorY(float depth) const {return depth+back.y*parallax(depth);}
    float floorX(float x,float depth) const {
        return 80+(x-80)*magnification(depth)+back.x*parallax(depth);
    }
    Offset point(float x,float depth,float height=0) const {
        return {int(std::floor(floorX(x,depth)+.5f)),
                int(std::floor(floorY(depth)-height*magnification(depth)+.5f))};
    }
    Offset walk() const {auto p=point(80,95);return {p.x-80,p.y-95};}
    Offset desk() const {return point(104,82);}
    Offset keyboard() const {return point(104,87,16);}
    static constexpr int cabinetX=135;
    Offset chest() const {return point(cabinetX,94);}
    Offset drawer(float open) const {return point(cabinetX,94+open*6,13);}
    Offset lamp() const {return point(20,93,27);}
    Offset mattress() const {return point(46,90,10);}
    Offset seat(float slide) const {return point(102-26*slide,89+3*slide,11);}
    // Off-axis projection through a fixed opening. All planes share one eye
    // position and one radial travel limit, including diagonals.
    static View project(float x,float y){
        float a=std::tan(.265f*std::clamp(x,-1.f,1.f));
        float b=std::tan(.265f*std::clamp(y,-1.f,1.f));
        float scale=1.f/std::max(1.f,std::sqrt(a*a+b*b)/.27f);
        auto plane=[=](float z){
            float k=scale*1080.f*z/(1080.f+z);
            return Offset{int(std::round(a*k)),int(std::round(b*k))};
        };
        auto rack=plane(58);
        rack.y+=7;
        return {plane(126),plane(95),rack,plane(18),plane(3)};
    }
};
}
