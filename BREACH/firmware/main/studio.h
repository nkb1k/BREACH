#pragma once
#include "keepsake.h"
#include <algorithm>

namespace breach {
// One blueprint per physical place, independent of the four rotating toys.
// The only other retained information is a decaying preference for eight hues.
struct Studio {
    enum Place { Lamp, Bed, Desk, Storage, None };
    uint8_t pieces[4]{};
    uint8_t likes[8]{};
    uint8_t hue=0, dusk=0;
    static int place(unsigned code){
        constexpr int places[]={-1,Lamp,Bed,Storage,Bed,Storage,Desk,Desk,Lamp};
        return Keepsakes::valid(code)?places[code>>4]:-1;
    }
    void furnish(unsigned code){
        int i=place(code);
        if(i>=0)pieces[i]=code;
    }
    void restore(uint32_t shelf){
        for(int i=3;i>=0;--i)furnish((shelf>>(8*i))&255);
    }
    bool valid()const{
        for(int i=0;i<4;i++)if(pieces[i]&&place(pieces[i])!=i)return false;
        for(auto n:likes)if(n>12)return false;
        return hue<=8&&dusk<=1;
    }
    static bool swatch(unsigned value){
        // Low nibble: wallpaper. Second nibble: chosen icon. Bit 8: dusk.
        return value&&value<512&&(value&15)<=8&&((value>>4)&15)<=8&&(value&255);
    }
    void notice(unsigned value){
        if(!swatch(value))return;
        unsigned sky=value&15,icon=(value>>4)&15;
        for(unsigned i=1;i<=8;i++){
            int score=int(likes[i-1])-1+(sky==i?3:0)+(icon==i?4:0);
            likes[i-1]=uint8_t(std::clamp(score,0,12));
        }
        // Ties favour the established colour, not packet order.
        if(!hue)hue=icon?icon:sky;
        for(unsigned i=1;i<=8;i++)if(likes[i-1]>likes[hue-1])hue=i;
        dusk=(value>>8)&1;
    }
    unsigned summary()const{return hue|(dusk<<8);}
};
}
