#include "crossing.h"
#include "../mac/walk.h"
#include <cassert>
#include <cstdio>
using namespace breach;
int main(int argc,char**){
    Life s(25);
    Crossing link(12345);
    Frame frame{};
    link.receive(61,0,'P');
    link.gift(s,61,link.trip,'S',0xABCDEF);
    assert(!s.loot.shelf);
    unsigned expected=0;
    for(int item=1;item<=8;item++){
        link.receive(61,link.trip,'G');
        for(int i=0;i<110&&!link.away();i++){
            link.receive(61,link.trip,'P');
            link.tick(s,.05,{});
        }
        assert(link.phase=='M');
        Walk walk;
        walk.begin(link.trip,2560,68,20,22);
        unsigned code=item*16+item;
        walk.plan(code,2300,900,true);
        bool picked=false;
        for(int i=0;i<760&&!walk.finished;i++){
            walk.tick(.05,false);
            link.receive(61,link.trip,'P');
            link.tick(s,.05,{});
            if(walk.mode==Walk::M::Lift)picked=true;
        }
        assert(walk.finished&&picked&&walk.pose.loot.carry==code);
        link.gift(s,62,link.trip,'D',code);
        link.gift(s,61,link.trip-1,'D',code);
        link.gift(s,61,link.trip,'D',255);
        assert(link.phase=='M'&&!s.loot.carry);
        link.gift(s,61,link.trip,'D',code);
        link.gift(s,61,link.trip,'D',16);
        assert(link.phase=='I'&&s.loot.carry==code);
        for(int i=0;i<66;i++){
            link.receive(61,link.trip,'P');
            link.tick(s,.05,{});
            render(frame,s,link.opening,link.away());
            if(argc>1 && item==4)fwrite(&frame,sizeof frame,1,stdout);
        }
        expected=expected*256+code;
        assert(s.loot.shelf==expected&&link.phase=='H'&&!s.loot.carry);
        assert(frame.pixels[32][80]!=0);
    }
    Life after(42);
    link.gift(after,61,link.trip,'S',expected);
    link.gift(after,61,link.trip,'S',0x45);
    assert(after.loot.shelf==expected);
    Walk recall;recall.begin(45,1920,65,0,0);recall.plan(35,1800,400,true);
    for(int i=0;i<400&&!recall.finished;i++)recall.tick(.05,i==48);
    assert(recall.finished&&!recall.pose.loot.carry);
    fprintf(stderr,"8 gifts, duplicate/stale messages, recall, shelf rotation and restore OK\n");
}
