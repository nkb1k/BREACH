#include "crossing.h"
#include "../mac/walk.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace breach;
static void advance(Life &s,int n,Input in={}){
    for(int i=0;i<n;i++)s.step(.05f,in);
}
static void choose(Life &s,int slot){
    s.step(.05f,{75+slot*17,false,25});
    assert(s.act==Act::Hobby);
    advance(s,100);
    assert(s.playing());
}
static int readCount(Memory m){
    int reads=0;
    for(int seed=1;seed<=1000;seed++){
        Crossing c(5);
        c.receive(1,5,'P');
        Life s(seed);
        s.memory=m;
        c.gift(s,1,5,'S',0x31216744);
        reads+=s.object()==0x44;
    }
    return reads;
}
int main(){
    Life alone(15);
    alone.loot.shelf=0x31216744;
    advance(alone,20*60*60);
    assert(alone.memory.interactions==0);
    Life s(152);
    s.loot.shelf=0x31216744;
    s.step(.05f,{75,false,25});
    advance(s,6);
    s.step(.05f,{41,false,63});
    advance(s,110);
    assert(!s.memory.favourite() && s.memory.likes[3]==0);
    for(int i=0;i<12;i++){
        choose(s,0);
        assert(s.memory.favourite()==(i<2?0u:4u));
    }
    auto books=s.memory;
    for(int i=0;i<15;i++)choose(s,1);
    assert(s.memory.favourite()==6 && s.memory.play>35);
    int a=readCount(books),b=readCount({}),c=readCount(s.memory);
    printf("Same 1000 seeds, book chosen: neutral %d, 12 shared reads %d, then 15 shared games %d\n",b,a,c);
    assert(a>b+250 && c<b);
    Life pet(17);
    advance(pet,150,{85,false,81});
    assert(pet.memory.interactions==1 && pet.memory.bond==5);
    advance(pet,20);
    pet.step(.05f,{75,false,80});advance(pet,70);
    assert(pet.memory.bond==7);
    advance(pet,110);
    for(int i=0;i<3;i++){pet.step(.05f,{60,false,82});advance(pet,4);}
    assert(pet.memory.caution==6 && pet.memory.interactions==3);
    for(int i=0;i<60;i++){advance(pet,95);advance(pet,20,{75,false,81});}
    assert(pet.memory.bond==100 && pet.memory.caution==0 && pet.memory.valid());
    Memory back{};
    std::memcpy(&back,&pet.memory,sizeof back);
    assert(back.summary()==pet.memory.summary() && back.trustBase()>.7f);
    assert(back.valid());
    back.likes[2]=110;assert(!back.valid());

    Crossing link(12);
    Life desk(7);
    link.receive(7,12,'P');link.receive(7,12,'G');
    for(int i=0;i<110&&!link.away();i++){
        link.receive(7,link.trip,'P');link.tick(desk,.05f,{});
    }
    assert(link.away());
    link.gift(desk,7,12,'B',1);link.gift(desk,9,13,'B',1);link.gift(desk,7,13,'B',8);
    assert(!desk.memory.interactions);
    for(int n=0;n<100;n++)link.gift(desk,7,13,'B',3);
    assert(desk.memory.interactions==2 && desk.memory.bond==4 && desk.memory.play==6);
    link.gift(desk,7,13,'B',7);link.gift(desk,7,13,'B',7);
    assert(desk.memory.caution==6 && desk.memory.interactions==3);
    Walk w;
    w.begin(42,1440,80,0,0,Walk::Aim::Play);
    w.world.pointer=true;w.world.mx=1200;w.world.my=300;
    for(int i=0;i<70;i++)w.tick(.033,false);
    assert(w.evidence==0);
    w.world.mx=w.x+100;w.world.my=w.y+90;
    for(int i=0;i<25;i++){w.world.mx+=6;w.tick(.033,false);}
    assert(w.evidence&Memory::Chase);
    for(int i=0;i<20;i++)w.tick(.033,false);
    assert(w.evidence&Memory::Nuzzle);
    puts("No self-training, touch debouncing, reversal, bounds, mouse evidence and replay guards OK");
}
