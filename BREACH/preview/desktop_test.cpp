#include "crossing.h"
#include "../mac/desktop_art.h"
#include "../mac/selection.h"
#include <cassert>
#include <cstdio>
#include <random>
using Aim=Walk::Aim;
using M=Walk::M;
constexpr unsigned shelf=0x5d4e6a38;
static Walk trip(Aim aim,bool window=true){
    Walk w;w.begin(37,1440,80,0,1,aim);
    if(aim==Aim::Gift)w.bring(shelf,4u<<24,3);
    if(window)w.world.windows={{17,180,70,1070,515}};
    w.world.pointer=true;w.world.mx=932;w.world.my=685;
    return w;
}
static void until(Walk &w,M mode){
    for(int i=0;i<480&&w.mode!=mode;i++)w.tick(1./30,false);
    assert(w.mode==mode);
}
static void advance(Walk &w,int n){
    while(n-->0)w.tick(1./30,false);
}
static int visible(Walk &w,bool save=false){
    breach::Frame f{};
    desktopFrame(f,w);
    int count=0;
    for(int y=14;y<102;y++)for(int x=36;x<124;x++){
        if(f.pixels[y][x])count++;
        else f.pixels[y][x]=0xa558;
    }
    if(save)for(int y=14;y<102;y++)fwrite(f.pixels[y]+36,2,88,stdout);
    return count;
}
int main(int argc,char**){
    bool sprites=argc>1;
    Walk a=trip(Aim::Company);
    until(a,M::Perch);advance(a,60);
    assert(a.pose.nap>.4&&a.y==545);
    visible(a,sprites);
    auto x=a.x;
    auto &win=a.world.windows[0];win.left+=32;win.right+=32;win.top+=85;
    a.tick(.04,false);
    assert(a.y==630&&a.x==x+32&&a.ride>0);
    a.world.windows.clear();a.tick(.04,false);
    assert(a.mode==M::Fall);
    auto h=trip(Aim::Hide);
    until(h,M::Hide);advance(h,8);
    int open=visible(h,sprites);
    h.world.mx=h.x;h.world.my=h.y;advance(h,16);
    assert(h.peek==0&&visible(h,sprites)<open);
    h.world.windows.clear();until(h,M::Fall);until(h,M::Hide);
    assert(!h.anchored);
    auto n=trip(Aim::Nap);until(n,M::Snooze);advance(n,61);
    assert(n.pose.nap==1&&n.x==74&&n.y==30);
    visible(n,sprites);
    auto wave=trip(Aim::Wave);
    until(wave,M::Wave);advance(wave,10);
    assert(std::hypot(wave.x-wave.world.mx,wave.y-wave.world.my)>65&&!wave.evidence);
    visible(wave,sprites);
    auto gift=trip(Aim::Gift);until(gift,M::Offer);advance(gift,60);
    assert(gift.souvenir==0x4e&&!gift.pose.loot.carry);
    visible(gift,sprites);
    advance(gift,400);assert(gift.finished&&!gift.pose.loot.carry);
    std::vector<Find> items={{0x17,20,20,3},{0x42,1,12,4},{0x72,10,30,2}};
    assert(chooseProp(items,0x2a,0,4,2).code==0x42);
    assert(chooseProp(items,0x2a,0,0,2).code==0x72);
    assert(chooseProp(items,0x42,0,4,2).code==0x72);
    if(sprites)return 0;
    Outings plan;
    std::mt19937 rng(712);
    int counts[int(Aim::None)]{};
    for(int i=0;i<3000;i++){
        auto last=plan.last;
        auto aim=plan.pick(std::generate_canonical<double,32>(rng),70,true,false,0,
                           {true,false,false,true,true});
        assert(last!=aim);++counts[int(aim)];
    }
    for(auto count:counts)assert(count>0);
    for(int i=0;i<500;i++){
        auto w=trip(Aim(int(Aim::Company)+i%5),i%3);
        for(int j=0;j<4100&&!w.finished;j++){
            if(i%7==1&&j==180)w.world.windows.clear();
            if(i%6==1)w.world.pointer=false;
            if(i%11==0&&j%5==0){w.world.mx=rng()%1440;w.world.my=30+rng()%750;}
            w.tick(.05,i%4==0&&j>=140);
            assert(w.y>=30&&w.y<=808&&std::isfinite(w.x)&&!w.pose.loot.carry);
            if(j%100==0)visible(w);
        }
        assert(w.finished&&w.elapsed<205);
        if(i%4==0)assert(w.elapsed<16);
    }
    for(int trial=0;trial<6;trial++){
        breach::Life pet(3);pet.loot.shelf=shelf;
        breach::Crossing link(51);
        link.receive(18,51,'P');link.receive(18,51,'G');
        for(int i=0;i<100&&!link.away();i++){
            link.receive(18,link.trip,'P');link.tick(pet,.05,{});
        }
        assert(link.phase=='M');
        link.receive(trial==0?17:18,trial==1?51:link.trip,'L');
        for(int i=0;i<4400&&link.away();i++){
            if(trial!=2||i<100)link.receive(18,link.trip,'P');
            if(i==1300&&trial==3)link.locked=true;
            if(i==1300&&trial==4)link.call();
            if(link.phase=='C'){assert(trial==4);link.receive(18,link.trip,'D');}
            link.tick(pet,.05,{});
            if(i==950)assert(trial>=3);
            if(i==1299&&trial>=3)assert(link.phase=='M');
            if(i==4000)assert(trial==5&&link.phase=='M');
            if(i==180&&trial==2)assert(false);
        }
        for(int i=0;i<60;i++)link.tick(pet,.05,{});
        assert(link.phase=='H'&&pet.loot.shelf==shelf);
    }
    puts("Desktop: 3000 selections, 500 trips, 6 timeout/lock/recall cases, ride, hide, nap, wave, borrowed gift and colour preferences OK");
}
