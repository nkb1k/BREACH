#include "crossing.h"
#include "../mac/walk.h"
#include <cassert>
#include <cstdio>
#include <cstring>

using namespace breach;
int main(){
    Frame room{},pet{};
    int finished=0;
    for(unsigned seed=1;seed<=150;seed++){
        Life s(seed),offline(seed);
        Crossing c(seed);
        for(int i=0;i<90;i++){
            c.tick(s,.05f,{});
            offline.step(.05f);
        }
        assert(s.x==offline.x&&s.act==offline.act);
        c.receive(1,0,'P');
        if(seed%2)c.receive(1,seed,'G');
        c.tick(s,.05f,seed%2?Input{}:Input{145});
        assert(c.phase=='O');
        for(int i=0;i<100&&c.phase=='O';i++){
            if(i%4==0)c.receive(1,c.trip,'P');
            c.tick(s,.05f,{});
        }
        assert(c.phase=='M');
        c.receive(2,c.trip,'D');c.receive(1,seed,'D');
        assert(c.phase=='M');
        render(room,s,c.opening,c.away());
        for(auto &row:room.pixels)for(auto col:row)assert(col!=0xf9c4);
        if(seed%3==0){
            for(int i=0;i<100;i++)c.tick(s,.05f,{});
            assert(c.phase=='H'&&!c.linked());
            continue;
        }
        Walk walk;
        walk.begin(c.trip,800+seed*30,80,27,1200);
        for(int i=0;i<800&&!walk.finished;i++){
            if(i%4==0)c.receive(1,c.trip,'P');
            c.tick(s,.05f,i==40&&seed%3==1?Input{20}:Input{});
            if(i==40 && seed%3==1)assert(c.phase=='C');
            assert(c.away());
            walk.tick(.05,c.phase=='C');
            if(i==22){
                sprite(pet,walk.pose);
                int body=0,tip=0;
                for(auto &row:pet.pixels)for(auto c:row){
                    body+=c!=0;
                    tip+=c==0xf9c4;
                }
                assert(!pet.pixels[0][0]&&body>300&&tip>=4);
            }
        }
        assert(walk.finished);
        ++finished;
        c.receive(1,c.trip,'D');assert(c.phase=='I');
        for(int i=0;i<40;i++)c.tick(s,.05f,{});
        assert(c.phase=='H'&&s.x<=128);
    }
    Life s(3);Crossing link(3);
    for(int i=0;i<600;i++){
        if(i%5==0)link.receive(2,0,'P');
        link.tick(s,.05f,{});assert(link.phase=='H');
    }
    for(int i=0;i<600 && !link.away();i++){
        if(i%5==0)link.receive(2,0,'A');
        link.tick(s,.05f,{});
    }
    assert(link.away());
    printf("%d returns, 50 disconnects, pause, automatic departure, stale/foreign messages OK\n",finished);
}
