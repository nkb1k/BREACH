#include "crossing.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
using namespace breach;

int main(int argc,char**){
    Frame frame{},prev{};
    int seen[9]{};
    for(unsigned kind:{4u,7u,6u,1u,2u,3u,5u,8u}){
        Life s(123);
        unsigned slot=kind%4, shift=8*slot;
        unsigned code=kind*16+kind;
        unsigned shelf=(0x31677244u&~(255u<<shift))|(code<<shift);
        s.loot.shelf=shelf;
        s.step(.05f,{75+17*int(slot),false,25});
        assert(s.object()==code && !s.playing());
        int distinct=0,playing=0;
        for(int i=0;i<320 && s.act==Act::Hobby;i++){
            s.step(.05f);
            render(frame,s);
            if(argc>1 && i<120)fwrite(&frame,sizeof frame,1,stdout);
            assert(s.loot.shelf==shelf);
            if(s.playing()){
                if(!playing){
                    Life interrupted=s;
                    interrupted.step(.05f,{26,false,81});
                    assert(!interrupted.object()&&interrupted.loot.shelf==shelf);
                    Crossing c(31);
                    c.receive(20,31,'A');c.wait=0;
                    Life test=s;
                    c.tick(test,.05f,{});
                    assert(c.phase=='H' && test.playing());
                    c.tick(test,.05f,{146,false,60});
                    assert(c.phase=='O' && !test.object() && test.loot.shelf==shelf);
                }
                for(int y=67;y<96;y++){
                    if(memcmp(&prev.pixels[y][90],&frame.pixels[y][90],sizeof(Color)*28)){
                        distinct++; break;
                    }
                }
                ++playing;
                prev=frame;
            }
        }
        assert(s.act!=Act::Hobby&&playing>=130&&distinct>=12);
        Life a(128);Crossing link(35);
        link.receive(25,35,'P');link.gift(a,25,35,'S',code);
        assert(a.object()==code);
        for(int i=0;i<9000;i++){
            a.step(.05f);
            if(a.playing()){
                assert(a.object()==code);
                ++seen[kind];
            }
        }
        assert(seen[kind]>1500);
    }
    Life b(29);
    b.loot.shelf=0x44;
    b.step(.05f,{92,false,25});assert(!b.object());
    b.step(.05f);b.step(.05f,{75,false,90});assert(!b.object());
    Life home(33);Crossing h(63);
    h.receive(7,63,'A');h.receive(7,63,'G');
    for(int i=0;i<100&&!h.away();i++){h.receive(7,h.trip,'A');h.tick(home,.05f,{});}
    assert(h.away());h.gift(home,7,h.trip,'D',0x78);
    for(int i=0;i<145;i++){h.receive(7,h.trip,'A');h.tick(home,.05f,{});}
    assert(home.object()==0x78&&home.playing()&&h.phase=='H');
    fprintf(stderr,"Eight animated hobbies, automatic choices, new arrival, touch, recall and shelf preservation OK\n");
}
