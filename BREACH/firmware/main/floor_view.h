#pragma once
#include "view.h"

namespace breach {
// Feet and hit tests use the same perspective lines between floor edges.
// Quantize edges only after projection so adjacent painted spans stay joined.
struct FloorView {
    float scale,center,feet;
    static float depth(float z){return 95-z*(z>=0?19:18);}
    FloorView(const View &v,float z){
        float d=depth(z);
        // Keep the character's exaggerated silhouette, but put its feet on the tiles.
        scale=1-.34f*z;
        center=v.floorX(80,d);
        feet=v.floorY(d);
    }
    float x(float world) const {return center+(world-80)*scale;}
    float y(float world) const {return feet+(world-95)*scale;}
    static float depthAt(const View &v,int y){
        float delta=(v.floorY(95)-y)*36/(36-v.back.y);
        return std::clamp(delta/(delta>=0?19:18),-.42f,1.f);
    }
};
}
