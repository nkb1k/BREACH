#include "breach.h"
#include <cstdio>
#include <cassert>
using namespace breach;
int main(){
    for(int mode:{0,1,2}){
        Life s(805);
        s.loot.shelf=0x5d4e6a38;
        s.studio.restore(0x174e6a38);
        s.studio.notice(1);
        s.home.keeps.motif=0x6a;
        s.mic=s.speakerLevel=1;
        s.home.time.receive((1<<11)+(mode==1?720:1245));
        s.home.time.observe(LocalTime::pack(0,mode==1,300));
        s.lampOn=true;
        if(mode==2){
            s.step(.05f,{92,false,25});
            for(int i=0;i<70;i++)s.step(.05f);
            assert(s.playing()&&s.object()==0x6a);
        }
        Frame f{};render(f,s);
        assert(s.loot.shelf==0x5d4e6a38&&s.studio.pieces[Studio::Desk]==0x6a);
        fwrite(&f,sizeof f,1,stdout);
    }
}
