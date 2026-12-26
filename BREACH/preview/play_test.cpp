#include "../mac/walk.h"
#include <cassert>
#include <cstdio>
#include <random>

using M=Walk::Mode;
static void until(Walk &s,M goal,int frames=450){
    while(s.mode!=goal && frames-->0)s.tick(1./30,false);
    if(s.mode!=goal)fprintf(stderr,"expected %d, got %s at %.2f\n",int(goal),s.name(),s.elapsed);
    assert(s.mode==goal);
}
int main(){
    Walk s;
    s.begin(7,1440,81,0,0);
    s.world.windows={{92,360,112,1115,578}};
    until(s,M::Climb);
    until(s,M::Perch);
    s.tick(.033,false);
    assert(s.y==608 && s.x>360 && s.x<1115);
    s.world.windows={{92,460,202,1215,668}};
    s.tick(.033,false);
    assert(s.y==698 && s.x>460 && s.x<1215);
    s.world.windows.clear();
    until(s,M::Fall,3);
    until(s,M::Roam,45);
    assert(s.y==30);
    s.world.pointer=true;
    s.world.mx=1050;s.world.my=460;
    s.tick(.033,false);
    s.world.mx=1060;
    s.tick(.033,false);
    assert(s.mode!=M::Chase);
    s.world.mx=s.x+140;s.world.my=s.y+57;
    double mx=s.world.mx,my=s.world.my;
    until(s,M::Chase,4);
    until(s,M::Nuzzle,105);
    assert(std::hypot(s.x-mx,s.y-my)<66);
    for(int i=0;i<10;i++)s.tick(.033,false);
    assert(s.pose.bliss>.8);
    s.world.mx=s.x+80;s.world.my=s.y;
    s.tick(.033,false);
    assert(s.mode==M::Flinch);
    for(int i=0;i<250;i++)s.tick(.033,true);
    assert(s.finished);
    puts("vault, moving window, vanished support, chase, nuzzle, flinch, recall OK");
    std::mt19937 rng(424);
    for(int run=0;run<600;run++){
        s.begin(run,800+rng()%4400,75,20,32,Walk::Aim(run%5));
        if(s.aim==Walk::Aim::Collect)s.plan(0x72,s.world.width*.87,400,false);
        auto &w=s.world;
        w.height=480+rng()%1510;
        w.windows={{15,10,3,w.width*.6,w.height},{25,w.width*.5,30,w.width-40,w.height*.55}};
        w.pointer=true;
        w.mx=w.width*.8;w.my=w.height*.4;
        while(!s.finished && s.elapsed<39){
            if(run%3==1&&rng()%8==0){w.mx=rng()%int(w.width);w.my=rng()%int(w.height);}
            if(run%4==2 && s.elapsed>6)w.windows.clear();
            if(run%5==1)w.pointer=false;
            s.tick(.022+(rng()%20)*.001,run%6==1&&s.elapsed>6);
            assert(std::isfinite(s.x)&&s.y>=30 && s.y<w.height);
        }
        assert(s.finished && s.elapsed<39);
    }
    puts("600 mixed trips completed within board timeout");
}
