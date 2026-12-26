#include "crossing.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using namespace breach;
int main(int argc,char**){
    unsigned seen[7]{};
    unsigned cuddles=0;
    for(int familiar:{0,1}){
        for(unsigned seed=1;seed<=1000;seed++){
            Life s(seed);s.memory.bond=familiar*85;s.energy=.51f;
            s.answer();
            if(familiar)cuddles+=s.reply==Reply::Cuddle;
            else assert(s.reply==Reply::Listen);
        }
    }
    assert(cuddles>650 && cuddles<880);
    for(int n=1;n<=6;n++){
        for(int seed=1;seed<100;seed++){
            Life s(seed);
            s.mic=1;s.loot.shelf=0x175d4e6a;
            if(n==1){s.act=Act::Sleep;s.nap=1;s.energy=.12f;}
            if(n==2){s.act=Act::Flee;s.fear=.9f;}
            if(n==3)s.energy=.48f;
            if(n==4)s.act=Act::Hunt;
            if(n==5){s.memory.bond=83;s.act=Act::Purr;}
            if(n==6){
                s.step(.05f,{75,false,25});
                for(int i=0;i<60;i++)s.step(.05f);
            }
            auto before=s.memory.interactions;
            s.answer();
            if(int(s.reply)!=n)continue;
            seen[n]++;
            auto response=s.reply;
            s.answer();assert(response==s.reply);
            Frame f{};
            for(int i=0;i<64;i++){
                s.step(.05f);render(f,s);
                if(argc>1)fwrite(&f,sizeof f,1,stdout);
            }
            assert(!s.reaction && s.reply==Reply::None && s.loot.shelf==0x175d4e6a);
            assert(s.memory.interactions==before);
            break;
        }
        assert(seen[n]);
    }
    Life pet(1);
    Crossing link(7);
    link.receive(1,7,'P');link.receive(1,7,'G');
    for(int i=0;i<100&&!link.away();i++){link.receive(1,link.trip,'P');link.tick(pet,.05f,{});}
    assert(link.phase=='M');
    link.call();link.tick(pet,.05f,{});assert(link.phase=='C');
    link.gift(pet,1,link.trip,'D',0x62);
    for(int i=0;i<65;i++){link.receive(1,link.trip,'P');link.tick(pet,.05f,{});}
    assert(link.phase=='H'&&pet.loot.shelf==0x62&&pet.reaction>0);
    fprintf(stderr,"All 6 replies, desktop recall with cargo, no self-training, %u/1000 familiar cuddles OK\n",cuddles);
}
