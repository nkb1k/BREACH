#pragma once
#include <cstdint>
#include <algorithm>

namespace breach {
// Only deliberate input is evidence. Scores are bounded and can change direction.
struct Memory {
    enum Event : unsigned { Nuzzle=1, Chase=2, Scare=4, Stroke=8, Invite=16 };
    uint32_t interactions=0;
    uint8_t bond=0,play=0,caution=0;
    uint8_t likes[8]{};

    bool valid() const {
        if(bond>100 || play>100 || caution>100)return false;
        for(auto v:likes)if(v>100)return false;
        return true;
    }
    static void adjust(uint8_t &v,int delta){v=uint8_t(std::clamp(int(v)+delta,0,100));}
    void count(){if(interactions<999999)++interactions;}
    void notice(Event e){
        switch(e){
        case Stroke:adjust(bond,5);adjust(caution,-6);adjust(play,-1);break;
        case Nuzzle:adjust(bond,4);adjust(caution,-3);break;
        case Chase:adjust(play,6);adjust(caution,-2);break;
        case Scare:adjust(caution,6);adjust(bond,-2);adjust(play,-2);break;
        case Invite:adjust(bond,2);adjust(caution,-1);break;
        }
        count();
    }
    void enjoy(unsigned kind){
        if(!kind||kind>8)return;
        for(unsigned i=0;i<8;i++)adjust(likes[i],i+1==kind?8:-3);
        if(kind==6 || kind==2 || kind==5)adjust(play,3);
        if(kind==4 || kind==7)adjust(play,-2);
        count();
    }
    unsigned favourite() const {
        unsigned top=0,best=0,runner=0;
        for(unsigned i=0;i<8;i++){
            if(likes[i]>best){runner=best;best=likes[i];top=i+1;}
            else if(likes[i]>runner)runner=likes[i];
        }
        return best>=20 && best>=runner+4?top:0;
    }
    float trustBase() const {return .36f+bond*.0045f-caution*.0026f;}
    unsigned summary() const {return (favourite()<<24)|(caution<<16)|(play<<8)|bond;}
};
}
