#include "crossing.h"
#include "../mac/presence.h"
#include <cassert>
#include <cstdio>

using namespace breach;
using P=LocalTime::Period;
static void setTime(Life &s,int minute,Presence p=Presence::Active){
    s.home.time.receive(ActivityClock::packet(minute,20500,1,p));
}
static Life furnished(int minute){
    Life s(68);
    s.loot.shelf=0x5d4e6a38;
    s.studio.restore(0x175d4e6a);
    setTime(s,minute);
    return s;
}
static void run(Life &s,int seconds){
    for(int i=0;i<seconds*20;i++)s.step(.05f);
}
static void night(){
    auto s=furnished(1439);
    run(s,12);
    assert(s.act==Act::Sleep&&!s.lampOn&&s.bedTime==Life::tuckedTime);
    const auto changes=s.choices;
    setTime(s,1439,Presence::Away);
    setTime(s,1439,Presence::Active);
    s.home.gesture.shock=1;
    run(s,65);
    assert(s.home.time.minute==0&&s.home.time.day==20501);
    assert(s.choices==changes&&!s.home.time.greet);
    // A fresh user call must wake even a stranger. Passive presence never does.
    Crossing c(37);
    auto called=s;
    c.call();c.tick(called,.05f,{});
    assert(called.reply==Reply::Listen&&called.act==Act::Approach);
    run(called,2);assert(!called.bedTime);
    run(called,40);assert(called.act!=Act::Sleep);
    run(called,55);assert(called.act==Act::Sleep);
    auto tapped=s;
    tapped.home.request=Scene::Climb;
    tapped.step(.05f,{84,false,82});
    run(tapped,1);
    assert(tapped.act==Act::Approach&&tapped.home.request==Scene::None);
    auto invited=s;
    invited.home.request=Scene::Glass;
    run(invited,2);assert(invited.scene(Scene::Glass));
    // No calm keepsake available. The pet must still return safely to bed.
    auto games=s;games.loot.shelf=0x6a;
    games.step(.05f,{78,false,82});
    for(int i=0;i<2000;i++){
        games.step(.05f);
        assert(games.act!=Act::Hobby&&games.act!=Act::Hunt);
    }
    assert(games.act==Act::Sleep);
    c.receive(11,37,'A');c.wait=0;
    for(int i=0;i<300;i++){
        if(i%4==0)c.receive(11,37,'A');
        c.tick(s,.05f,{});
        assert(c.phase=='H'&&s.choices==changes);
    }
    // An explicit invitation to the desktop still works after getting out.
    auto visit=s;auto link=c;
    link.receive(11,37,'G');
    for(int i=0;i<150&&!link.away();i++){
        link.receive(11,link.trip,'P');link.tick(visit,.05f,{});
        if(link.phase!='H')assert(!visit.bedTime);
    }
    assert(link.away());
    c.locked=true;c.call();c.gift(s,11,37,'V',unsigned(Scene::Glass));
    c.receive(11,37,'G');c.tick(s,.05f,{});
    c.locked=false;c.tick(s,.05f,{});
    assert(s.act==Act::Sleep&&c.phase=='H'&&!s.reaction);
    setTime(s,420);
    run(s,4);assert(s.act==Act::Window&&!s.bedTime&&!s.lampOn);
    auto noon=furnished(750);
    run(noon,16);assert(noon.act==Act::Sleep);
    setTime(noon,755);noon.step(.05f);assert(noon.act==Act::Watch);
    auto late=furnished(1400);setTime(late,1400,Presence::Working);
    run(late,3);assert(late.scene(Scene::Pillow));
    run(late,18);assert(late.act==Act::Sleep);
}
static void company(){
    auto s=furnished(603);
    Crossing c(37);
    c.wait=0;
    for(int i=0;i<1800;i++){
        if(i%4==0)c.receive(11,37,'A');
        if(i%40==0)setTime(s,603+i/1200,Presence::Away);
        c.tick(s,.05f,{});
        assert(c.phase=='H');
    }
    setTime(s,605);
    c.tick(s,.05f,{});assert(c.phase=='H'&&s.scene(Scene::Welcome));
    auto full=furnished(620);
    full.home.keeps.hidden=0x38;full.home.keeps.hiddenDay=20497;
    for(int i=0;i<3;i++)assert(full.home.scatter(0x4e));
    full.perform(Scene::Reveal);run(full,3);
    assert(full.home.keeps.hidden==0x38);
    full.home.objects[2]={};
    full.perform(Scene::Reveal);run(full,3);
    assert(!full.home.keeps.hidden&&full.home.objects[2].code==0x38);
}
static void day(unsigned seed,float dt){
    Life s(seed);
    s.loot.shelf=0x5d4e6a38;
    s.studio.restore(0x175d4e6a);
    int hz=int(1/dt+.5f);
    int nightFrames=0,morningWindows=0,focusDesk=0,play=0,eveningReads=0;
    for(int i=0;i<86400*hz;i++){
        int minute=i/(60*hz);
        if(i%(2*hz)==0)setTime(s,minute);
        s.step(dt);
        if(minute<420||minute>=1380)nightFrames+=s.act==Act::Sleep;
        else if(s.act!=Act::Sleep)assert(s.age<110);
        assert(!s.seat||!s.bedTime);
        if(s.act==Act::Hobby)assert(s.object());
        switch(s.home.time.period()){
        case P::Morning:morningWindows+=s.act==Act::Window;break;
        case P::Focus:focusDesk+=s.usingDesk();break;
        case P::Play:play+=s.act==Act::Hunt||s.object()>>4==6;break;
        case P::Evening:eveningReads+=s.object()>>4==4;break;
        default:break;
        }
    }
    assert(nightFrames>(28800-110)*hz&&s.home.asleep<12&&s.switches<24);
    assert(morningWindows>60*hz&&focusDesk>1200*hz&&play>300*hz&&eveningReads>1800*hz);
    assert(!s.memory.interactions&&s.loot.shelf==0x5d4e6a38);
    printf("24h at %d Hz: %d night seconds asleep, %u sleep starts, %u lamp pulls, %u choices\n",
        hz,nightFrames/hz,s.home.asleep,s.switches,s.choices);
}
int main(){
    LocalTime t;assert(t.period()==P::Free&&!t.restTime());
    for(int i=0;i<1440;i++){
        t.known=true;t.minute=i;
        assert(t.late()==(i<420||i>=1380));
        assert(t.lunchBreak()==(i>=750&&i<755));
    }
    night();company();
    day(20261222,.05f);day(37,.1f);day(531,.04f);
    puts("Routine: midnight, sunrise, lunch, user wake, automatic and manual travel, lock, company, full floor OK");
}
