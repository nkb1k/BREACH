// Run the same local clock and movement loop as the device, with no user input.
#include "crossing.h"
#include "../mac/presence.h"
#include <cstdio>
#include <cstdlib>
using namespace breach;
int main(int argc,char **argv){
    Life s(argc>1?unsigned(std::strtoul(argv[1],nullptr,10)):20261222u);
    FILE *frames=argc>2?std::fopen(argv[2],"wb"):nullptr;
    if(argc>2&&!frames)return 1;
    s.loot.shelf=0x5d4e6a38;
    s.studio.restore(0x175d4e6a);
    s.studio.notice(1);
    s.mic=s.speakerLevel=1;
    Crossing link(7);
    puts("second,action,energy,light,sleep,steps");
    for(int i=0;i<86400*20;i++){
        if(i%4==0)link.receive(11,link.trip,'P');
        if(i%40==0)link.gift(s,11,link.trip,'E',
            ActivityClock::packet(i/1200,20500,1,Presence::Active));
        auto before=s.choices;
        link.tick(s,.05f,{});
        if(i==0||before!=s.choices)printf("%.2f,%s,%.3f,%d,%u,%u\n",
            i/20.,s.name(),s.energy,s.lampOn,s.home.asleep,s.choices);
        if(frames&&i%1200==0){
            Frame f{};
            render(f,s);
            if(std::fwrite(&f,sizeof f,1,frames)!=1)return 1;
        }
    }
    if(frames&&std::fclose(frames))return 1;
    fprintf(stderr,"24h: %u choices, %u sleep starts, %u lamp switches, %u interactions\n",
        s.choices,s.home.asleep,s.switches,s.memory.interactions);
}
