#pragma once
#include "breach.h"
#include "controls.h"
namespace breach {
inline void feedback(Frame &frame,const Controls &c){
    if(!c.feedback||c.locked)return;
    bool sound=c.volumeBar();
    auto box=[&](int x,int y,int w,int h,Color color){
        for(int j=y;j<y+h;++j)for(int i=x;i<x+w;++i)frame.pixels[j][i]=color;
    };
    box(42,6,76,14,0x08a4);box(43,7,74,12,0x212a);
    if(sound){
        box(46,12,3,3,0xffff);
        for(int i=0;i<4;i++)box(48+i,12-i,1,3+2*i,0xffff);
        if(!c.volume)for(int i=0;i<4;i++){box(53+i,11+i,1,1,0xfa49);box(53+i,14-i,1,1,0xfa49);}
        else box(54,11,1,5,0xffff);
    }else{
        box(49,11,4,4,0xff29);
        for(int i:{-1,1}){
            box(50+4*i,12,2,2,0xff29);box(50,12+4*i,2,2,0xff29);
            for(int j:{-1,1})box(50+3*i,12+3*j,2,2,0xff29);
        }
    }
    for(unsigned i=0;i<(sound?5u:10u);++i){
        int width=sound?10:5;
        box(61+i*width,11,width-1,4,i<(sound?c.volume:c.brightness)?(sound?0x7fdf:0xff29):0x426d);
    }
}
}
