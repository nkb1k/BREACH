#include "crossing.h"
#include "touch_view.h"
#include "../mac/walk.h"
#include "../mac/desktop_art.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace breach;
using S=Scene;
static Life home(unsigned seed=187){
    Life s(seed);
    s.loot.shelf=0x5d4e6a38;s.studio.restore(0x174e6a38);s.studio.notice(1);
    s.home.keeps.motif=0x6a;s.memory.interactions=33;
    s.home.time.receive(600|(20500u<<11)|(1u<<29));s.home.time.observe(LocalTime::pack(0,true,300));
    s.speakerLevel=s.mic=1;
    return s;
}
static void step(Life &s,float seconds){
    for(int i=0;i<int(seconds*20);i++)s.step(.05f);
}
static void scenes(bool pics){
    for(auto a:{S::Fish,S::Water,S::Fridge,S::Sofa,S::Curtain,S::Paint,S::Dress,S::Secret,
                S::Decor,S::Knock,S::Spy,S::Blush,S::Show,S::Explain,S::Snow,S::Sulk,S::Loss,S::Reunion}){
        auto s=home();
        s.home.play.shown=0x6a;
        if(a==S::Snow)s.home.time.observe(LocalTime::pack(73,true,300));
        if(a==S::Fish)s.home.gesture.lean=.55f;
        s.perform(a);
        for(int i=0;i<160&&!s.arrived;i++)s.step(.05f);
        assert(s.arrived>0&&s.scene(a));
        bool captured=false;
        float want=a==S::Paint?6:a==S::Knock?.64f:a==S::Loss?.8f:3.1f;
        for(int i=0;i<400&&s.scene(a);i++){
            Frame f{};
            auto view=View::project(sinf(i*.13f),cosf(i*.2f));
            render(f,s,0,false,view);
            if(!captured&&s.arrived>=want){
                captured=true;
                if(pics){render(f,s);fwrite(&f,sizeof f,1,stdout);}
            }
            s.step(.05f);
        }
        assert(captured&&s.loot.shelf==0x5d4e6a38&&s.home.play.saved.valid());
        assert(!s.scene(a));
        auto &p=s.home.play.saved;
        if(a==S::Paint)assert(p.picture==1);
        if(a==S::Dress)assert(p.costume==1);
        if(a==S::Water)assert(p.growth==2);
        if(a==S::Secret)assert(p.treasure);
        if(a==S::Decor)assert(p.theme==1&&p.station==1&&s.rack(0)==3);
    }
}
static void awayRoom(){
    // A short remaining quiet interval must run out *during* a manual visit.
    auto s=home();
    Crossing c(17);
    c.receive(7,17,'P');
    c.speak(s,Command::Work);
    s.home.play.calm=4;
    c.tick(s,.125f,{});
    assert(s.home.play.calm==3.875f);
    c.receive(7,17,'G');
    for(int i=0;i<40;i++){
        c.receive(7,c.trip,'P');
        c.tick(s,.125f,{});
    }
    assert(c.phase=='M'&&!s.home.play.calm);
    auto &p=s.home.play;
    s.home.gesture.lean=.5f;
    c.tick(s,.125f,{});
    assert(p.ball<83);
    // Even a leftward gaze must not materialize the parcel while still away.
    s.gaze=-1;
    for(float tilt:{-.8f,0.f,.8f}){
        auto v=View::project(tilt,-tilt);
        auto q=v.point(p.ball,103,4+p.bounce);
        constexpr Color stripe=0xfe4c; // RGB565 for the orange ball's yellow band.
        Frame room{},other{};
        p.trip=Trip::Plain;
        render(room,s,c.opening,true,v);
        assert(room.pixels[q.y][q.x]==stripe);
        auto originalX=s.x;
        s.x=75; // The hidden pet's position must have no effect on the room.
        for(auto t:{Trip::Sketch,Trip::Parcel}){
            p.trip=t;
            render(other,s,c.opening,true,v);
            assert(!memcmp(&room,&other,sizeof room));
        }
        s.x=originalX;
        p.trip=Trip::Ball;
        render(other,s,c.opening,true,v);
        assert(other.pixels[q.y][q.x]!=stripe);
    }
    puts("Manual outing: quiet interval, ball physics and empty-room rendering OK");
}
static void outings(){
    for(auto g:{Trip::Ball,Trip::Parcel,Trip::Sketch})for(int width:{800,1440,2560,5120})
    for(int test=0;test<5;test++){
        Life s=home();
        Crossing c(13);c.receive(33,13,'P');
        assert(!c.play(s,g));c.receive(33,c.trip,'U');
        c.gift(s,33,c.trip,'V',unsigned(g)+39);
        Walk w;bool started=false,held=false,jam=false,finished=false;
        for(int i=0;i<1200;i++){
            if(!(test==1&&started))c.receive(33,c.trip,'P');
            Input in;
            if(s.home.play.jam>0){jam=true;if(test==2)in={120,false,75};}
            c.tick(s,.05f,in);
            Frame f{};render(f,s,c.opening,c.away());
            if(c.phase=='M'&&!started){
                started=true;assert(s.home.play.trip==g);
                w.begin(c.trip,width,80,0,0,Walk::Aim::Play);w.startGame(g);
            }
            if(c.away()){
                if(test==3)c.locked=true;
                if(test==4)c.speak(s,Command::Return);
                w.tick(.05,c.phase=='C');desktopFrame(f,w);
                held|=w.carrying;
                if(w.finished&&test!=1){
                    if(g==Trip::Parcel && w.carrying)c.gift(s,33,c.trip,'D',0x2702);
                    else c.receive(33,c.trip,'D');
                }
            }
            if(started&&c.phase=='H'){finished=true;break;}
        }
        assert(finished && !s.loot.carry && s.loot.shelf==0x5d4e6a38 && s.home.play.trip==Trip::Plain);
        assert(s.home.play.saved.station==unsigned(g==Trip::Parcel&&(test==0||test==2)));
        if(test==0||test==2){
            assert(w.finished);
            if(g==Trip::Parcel)assert(jam);
            if(g!=Trip::Sketch)assert(held);else assert(w.interest>=4.5);
        }
    }
}
static void voices(){
    int total=0;
    for(int id=1;id<=phraseCount;id++){
        auto cmd=vocabulary[id-1].command;
        if(cmd<Command::Doing)continue;
        ++total;
        Life s=home();Crossing c(17);
        c.receive(7,17,'P');c.receive(7,17,'U');
        NameGate gate;Controls settings;
        assert(gate.accept(recognize(id,.95f,true),1)==Command::None);
        c.call();c.tick(s,.05f,{});
        assert(gate.accept(Command::Call,5)==Command::Call);gate.afterReply(1000000);
        auto action=gate.accept(recognize(id,.95f,true),2400000);
        assert(action==cmd&&!gate.open());
        c.speak(s,action);assert(!settings.apply(action)&&!settings.feedback);
        c.tick(s,.05f,{});
        switch(action){
        case Command::Doing:assert(s.scene(S::Explain));break;
        case Command::Come:assert(s.scene(S::Glass));break;
        case Command::Welcome:assert(s.scene(S::Reunion));break;
        case Command::Cute:assert(s.scene(S::Blush));break;
        case Command::Return:assert(s.scene(S::Welcome));break;
        case Command::Show:assert(s.scene(S::Show));break;
        case Command::Work:assert(s.home.play.calm>1790);break;
        case Command::Bed:assert(s.act==Act::Nest);break;
        case Command::Visit:case Command::Fetch:
            assert(c.phase=='O' && (s.home.play.trip==Trip::Ball)==(cmd==Command::Fetch));break;
        default:assert(false);
        }
    }
    assert(total==20);puts("20 voice aliases: name, response, dispatch, one-shot and no settings change OK (simulated scores)");
}
int main(int argc,char**){
    scenes(argc>1);if(argc>1)return 0;
    voices();awayRoom();outings();
    Life s=home();s.step(.05f,{81,false,70});s.step(.08f);s.step(.05f,{80,false,70});assert(s.scene(S::Knock));
    auto a=home();a.home.play.saved.lastSeen=20495;a.step(.05f);assert(a.scene(S::Reunion));
    auto b=home();b.home.time.observe(LocalTime::pack(95,true,300));step(b,8);assert(b.act==Act::Sleep&&b.home.play.cover>0);
    Life p=home();p.home.gesture.lean=.7f;step(p,1);assert(p.home.play.ball<70);
    Crossing link(9);link.receive(1,9,'P');
    link.speak(p,Command::Work);assert(p.home.play.calm>1790);
    link.speak(p,Command::Cute);assert(p.scene(S::Blush));
    link.speak(p,Command::Show);assert(p.scene(S::Show)&&p.home.play.shown);
    link.speak(p,Command::Bed);step(p,8);assert(p.act==Act::Sleep);
    link.speak(p,Command::Welcome);assert(p.scene(S::Reunion)&&!p.home.play.calm);
    link.speak(p,Command::Come);assert(p.scene(S::Glass));
    link.speak(p,Command::Doing);assert(p.scene(S::Explain));
    link.locked=true;link.speak(p,Command::Visit);link.tick(p,.05f,{});assert(link.phase=='H');
    {
        int snacks=0,games=0;
        for(unsigned seed=1;seed<=140;seed++){
            auto pet=home(seed*733);
            pet.home.time.minute=136;step(pet,12);
            assert(pet.act==Act::Sleep);
            pet.home.time.minute=137;pet.step(.05f);
            if(pet.home.play.sneaking){
                if(pet.act==Act::Desk)games++;else if(pet.scene(S::Fridge))snacks++;
                if(seed%2)pet.answer();
                step(pet,25);assert(pet.act==Act::Sleep&&!pet.home.play.sneaking);
            }
        }
        assert(snacks&&games);
        printf("140 nights, %d snacks and %d secret computer visits, all back asleep\n",snacks,games);
    }
    auto r=home();r.home.play.saved.latest=0x6a;
    bool dream=false;
    for(int i=0;i<20;i++){r.startDream();dream|=r.home.dream==Dream::Treasure;}assert(dream);
    auto spy=home();spy.perform(S::Spy);step(spy,3);
    spy.step(.05,{80,false,78});assert(spy.home.play.shy&&spy.act==Act::Watch);
    auto nap=home();nap.perform(S::Nap);step(nap,9);nap.step(.05,{50,false,80});
    nap.step(.08);nap.step(.05,{50,false,80});assert(nap.scene(S::Sulk));
    auto clothes=home();
    for(unsigned k=1;k<=4;k++){
        clothes.perform(S::Dress);step(clothes,5);assert(clothes.home.play.saved.costume==k%4);
    }
    auto plant=home();
    for(int day=0;day<3;day++){
        plant.home.time.day++;plant.perform(S::Water);step(plant,6);
    }
    assert(plant.home.play.saved.growth==6);
    puts("18 animated scenes, 60 cross-screen trips including disconnect, assisted pull, lock and recall, gestures, storm, growth and voice OK");
}
