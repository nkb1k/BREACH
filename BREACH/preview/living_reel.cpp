#include "breach.h"
#include <cstdio>
#include <cmath>
#include <vector>
using namespace breach;
int main(){
    using S=Scene;
    S scenes[]={S::Fish,S::Water,S::Fridge,S::Sofa,S::Paint,S::Dress,
                S::Secret,S::Decor,S::Knock,S::Spy,S::Blush,S::Show,
                S::Snow,S::Sulk,S::Loss,S::Reunion,S::Curtain,S::Explain};
    for(int page=0;page<3;page++){
        std::vector<Life> rooms;
        for(int i=0;i<6;i++){
            rooms.emplace_back(135+i*507);
            Life &s=rooms.back();S a=scenes[page*6+i];
            s.loot.shelf=0x5d4e6a38;s.studio.restore(0x174e6a38);
            s.studio.notice(1);s.home.keeps.motif=0x6a;
            s.home.time.receive(470|(20500u<<11)|(1u<<29));
            s.home.time.observe(LocalTime::pack(a==S::Snow?73:3,true,300));
            s.mic=1;s.speakerLevel=2;s.memory.interactions=32;s.home.play.shown=0x6a;
            if(a==S::Water)s.home.play.saved.growth=3;
            s.perform(a);
            for(int j=0;j<160&&s.arrived==0;j++)s.step(.05f);
        }
        Frame f[6];
        for(int n=0;n<108;n++){
            for(int i=0;i<6;i++){
                auto &s=rooms[i];
                float tilt=i==0&&page==0?.5f*sinf(n*.095f):0;
                s.home.gesture.lean=tilt;s.step(.05f);
                render(f[i],s,0,false,View::project(tilt*.3f,0));
            }
            for(int row=0;row<2;row++)for(int y=0;y<H;y++)for(int col=0;col<3;col++)
                fwrite(f[row*3+col].pixels[y],2,W,stdout);
        }
    }
}
