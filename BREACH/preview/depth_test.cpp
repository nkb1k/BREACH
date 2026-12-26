#include "motion.h"
#include "touch_view.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace breach;
int main(){
    Life pet(71);
    pet.mic=pet.speakerLevel=1;pet.loot.shelf=0x175d4e6a;
    Frame f{},base{};
    render(base,pet);
    // Measure actual RGB565 pixels on unoccupied surfaces, away from the
    // moving dust and grille. Keep a visible lightness step at room corners.
    auto luma=[&](int x,int y){
        int c=base.pixels[y][x];
        return (54*((c>>11)*255/31)+183*((c>>5&63)*255/63)+19*((c&31)*255/31))/256;
    };
    int rear=luma(104,57),left=luma(15,60),right=luma(143,58),floor=luma(101,88);
    printf("Room RGB565 luma rear=%d left=%d right=%d floor=%d\n",rear,left,right,floor);
    assert(rear>=42&&rear<=72&&left-rear>=24&&right-rear>=18&&floor-rear>=35);
    auto diag=View::project(.7f,.7f);
    assert(diag.sky.x>diag.back.x&&diag.back.x>diag.rack.x&&diag.rack.x>diag.pet.x&&diag.pet.x>diag.near.x);
    assert(diag.back.x==diag.back.y);
    for(int i=-20;i<=20;i++)for(int j=-20;j<=20;j++){
        auto v=View::project(.05f*i,.05f*j);
        assert(std::hypot(v.back.x,v.back.y)<24.4f);
        auto opposite=View::project(-.05f*i,-.05f*j);
        assert(diag.back.x-diag.pet.x>=13);
        assert(v.back.x==-opposite.back.x&&v.back.y==-opposite.back.y);
        render(f,pet,0,false,v);
        for(int y=0;y<H;y++)for(int x=0;x<W;x++){
            assert(f.pixels[y][x]);
            if(x<4||x>=156||y<4||y>=116)assert(f.pixels[y][x]==base.pixels[y][x]);
        }
        for(int k=0;k<4;k++){
            int x=75+k*17;
            auto p=unproject({x+v.rack.x,false,25+v.rack.y},v);
            assert(p.x==x&&p.y==25);
        }
        auto m=unproject({25+v.window().x,false,36+v.window().y},v);
        assert(m.x==25&&m.y==36);
        auto lunar=unproject({25+13+v.sky.x,false,36+v.sky.y},v);
        assert(lunar.x>=14&&lunar.x<=46&&lunar.y>=25&&lunar.y<=48);
        auto body=unproject({73+v.pet.x,false,80+v.pet.y},v);
        assert(body.x==73&&body.y==80);
        assert(unproject({145+v.pet.x,false,71+v.pet.y},v).x>=140);
        assert(unproject({12,false,110},v).x==12);
    }
    for(int sign:{1,-1}){
        Motion m;m.up=2;m.center({0,0,float(sign)});
        for(int k=0;k<100;k++)m.step({.25f*sign,-.25f,.935f*sign},{},.016f);
        auto v=m.view();assert(v.back.x>6&&v.back.y>6);
        for(int k=0;k<100;k++)m.step({0,0,float(sign)},{},.016f);
        assert(!m.view().back.x&&!m.view().back.y);
    }
    Calibration cal;
    for(int i=0;i<200;i++)assert(!cal.add({1,0,0},{-5.f,15.f,0}));
    for(int i=0;i<100;i++)assert(!cal.add({1,0,0},{float(i%2)*5,1.f,0}));
    for(int i=0;i<32;i++)assert(cal.add({1.038f,.027f,.261f},{-5.5f,-1.2f,-.26f})==(i==31));
    assert(std::abs(cal.bias().x+5.5f)<.01f);
    Motion board;board.center({1.038f,.027f,.261f});
    board.bias={-5.5f,1.2f,2.5f};
    for(int i=0;i<3600;i++){
        board.step({1.038f,.027f,.261f},board.bias,.016f);
        assert(board.view().back.x==0&&board.view().back.y==0);
    }
    for(int i=0;i<16;i++)board.step({.94f,-.04f,.515f},{-65.5f,61.2f,2.5f},.016f);
    assert(board.view().back.x>5&&board.view().back.y>5);
    Motion upright;upright.center({0,1,0});
    for(int k=0;k<16;k++)upright.step({0,1,0},{0,-60,0},.016f);
    assert(upright.view().back.x>6);
    for(int k=0;k<16;k++)upright.step({0,1,0},{0,60,0},.016f);
    assert(std::abs(upright.view().back.x)<=1);
    printf("1681 projections, fixed bezel, all 4 slots, moon, seam, speaker, pet, flat + upright motion OK. Diagonal rear=%d,%d pet=%d,%d near=%d,%d\n",diag.back.x,diag.back.y,diag.pet.x,diag.pet.y,diag.near.x,diag.near.y);
}
