#include "crossing.h"
#include "touch_view.h"
#include "../mac/presence.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace breach;
using S=Scene;
static Life home(int minute=460,int weather=1){
    Life s(68);
    s.studio.restore(0x175d4e6a);
    s.studio.notice(1);
    s.loot.shelf=0x175d4e6a;
    s.mic=s.speakerLevel=1;
    s.home.keeps.photo=0x17;
    s.home.time.receive(ActivityClock::packet(minute,20451,weather,Presence::Active));
    return s;
}
static void run(Life &s,int count){
    for(int i=0;i<count;i++)s.step(.04f);
}
static void draw(const Life &s,View v=View::project(0,0)){
    Frame f{};
    render(f,s,0,false,v);
    fwrite(&f,sizeof f,1,stdout);
}
static void show(bool still){
    for(int i=0;i<16;i++){
        auto s=home(i==1?1090:i==2?845:i==0?435:1410,i==2?2:1);
        S a[]={S::None,S::None,S::Rain,S::Nap,S::Glass,S::Climb,S::Welcome,S::Pillow,
            S::Push,S::Hide,S::Tidy,S::Brace,S::Ceiling,S::Nap,S::Nap,S::Nap};
        if(a[i]!=S::None)s.perform(a[i]);
        if(i==10){s.home.scatter(0x26);s.home.scatter(0x4e);}
        if(i==12)s.home.gesture.inverted=true;
        if(i==11)s.home.gesture.lean=-.42f;
        if(i==9)s.memory.likes[3]=26;
        if(i==15)s.home.keeps.strokes=6;
        if(i==13)s.home.keeps.chased=1;
        int skip[]={50,50,80,160,105,120,48,70,88,60,41,22,30,155,155,155};
        if(still){
            run(s,skip[i]);
            if(i==13)s.home.dream=Dream::Cursor;
            if(i==14)s.home.dream=Dream::Fright;
            if(i==15)s.home.dream=Dream::Petting;
            draw(s);continue;
        }
        if(i==0||i==1||i==9||i==13||i==14)continue;
        if(i==15){run(s,130);s.home.dream=Dream::Petting;}
        if(i==7||i==5||i==6||i==2||i==8)run(s,30);
        int count=i==4?175:i==3?170:i==12?72:80;
        for(int j=0;j<count;j++){
            if(i==12&&j==37)s.home.gesture.inverted=false;
            s.step(.04f);
            draw(s,View::project(i==11?-.42f:0,0));
        }
    }
}
// One uncut visit. Only the simulated sensor input changes after startup.
static void visit(){
    auto s=home(1070,1);
    run(s,80);
    bool held=false,glass=false;
    for(int j=0;j<280;j++){
        float u=std::clamp((j-33)*.04f,0.f,2.f);
        float slope=.38f*std::min(1.f,u*6)*std::min(1.f,2-u);
        s.home.gesture.sample(slope,sqrtf(1-slope*slope),j==35?256:0,0,.04f);
        s.step(.04f);
        if(s.scene(S::Brace))held=true;
        if(held && s.scene(S::Glass) && s.home.glass>.9f)glass=true;
        draw(s,View::project(slope*2,slope*.64f));
    }
    assert(held&&glass);
}
int main(int argc,char**argv){
    if(argc>1&&!strcmp(argv[1],"visit")){visit();return 0;}
    if(argc>1){show(!strcmp(argv[1],"stills"));return 0;}
    ActivityClock q;
    assert(q.read(0,0,true)==Presence::Active&&q.read(1200,2,true)==Presence::Working);
    assert(q.read(1400,350,true)==Presence::Away&&q.read(1410,0,false)==Presence::Private);
    Crossing c(91);Life s=home();
    c.receive(92,0,'P');
    auto away=ActivityClock::packet(532,21050,2,Presence::Away);
    c.gift(s,2,91,'E',away);c.gift(s,92,90,'E',away);assert(!s.home.time.rain());
    c.gift(s,92,91,'E',away);run(s,55);assert(s.scene(S::Wait));
    c.gift(s,92,91,'E',ActivityClock::packet(532,21050,2,Presence::Active));
    run(s,24);assert(s.scene(S::Welcome));
    c.gift(s,92,91,'V',unsigned(S::Ceiling));assert(s.home.request==S::None);
    c.gift(s,92,91,'V',unsigned(S::Glass));run(s,46);
    assert(s.scene(S::Glass)&&s.home.glass>.9f);
    auto press=unproject({78,false,74},View::project(0,0),&s);
    assert(press.x==int(s.x)&&press.depth==s.z);
    run(s,900);assert(s.home.time.presence==Presence::Private);
    auto push=home();
    push.perform(S::Push);run(push,130);
    assert(push.home.stool>.95f);
    push.perform(S::Push);run(push,115);
    assert(push.home.stool<.05f);
    auto clock=home(1439);
    clock.home.time.tick(60);
    assert(clock.home.time.minute==0&&clock.home.time.day==20452);
    for(int minute:{530,1400}){
        auto w=home(minute);
        w.home.time.presence=Presence::Working;
        run(w,57);
        assert(minute==530?w.act==Act::Desk:w.scene(S::Pillow));
    }
    auto m=home();
    m.perform(S::Hide);run(m,83);
    assert(m.home.keeps.hidden&&m.home.keeps.hiddenDay==20451&&m.home.keeps.valid());
    auto copy=home();copy.home.keeps=m.home.keeps;
    copy.home.time.day+=2;copy.home.cooldown=0;
    run(copy,60);assert(copy.scene(S::Reveal));
    run(copy,50);assert(!copy.home.keeps.hidden&&copy.home.clutter());
    copy.perform(S::Tidy);run(copy,92);
    assert(!copy.home.clutter()&&copy.loot.shelf==m.loot.shelf);
    auto g=home(600);run(g,90);assert(g.usingDesk());
    g.home.gesture.sample(.35f,1,260,0,.04f);run(g,1);
    assert(g.scene(S::Brace)&&!g.home.objects[0].desk);
    run(g,83);assert(g.scene(S::Glass));
    for(int j=0;j<32;j++){
        g.home.gesture.sample(0,-1,0,0,.04f);run(g,1);
    }
    assert(g.scene(S::Ceiling)&&g.home.flight==1);
    for(int j=0;j<45;j++){
        g.home.gesture.sample(0,1,0,0,.04f);run(g,1);
    }
    assert(g.home.flight==0&&g.memory.interactions==0);
    auto r=home();
    for(int j=0;j<120;j++){
        r.home.gesture.sample(.25f*sinf(j*.22f),1,24,0,.04f);run(r,1);
    }
    assert(r.act==Act::Nest||r.act==Act::Sleep);
    auto nightmare=home();
    nightmare.perform(S::Nap);run(nightmare,125);
    nightmare.home.dream=Dream::Fright;run(nightmare,142);
    assert(nightmare.lampOn&&nightmare.act!=Act::Sleep);
    for(S action:{S::Glass,S::Climb,S::Push,S::Hide,S::Tidy,S::Pillow,S::Welcome}){
        auto a=home();
        a.perform(action);
        run(a,65);
        a.step(.04f,{86,false,103});
        assert(a.act==Act::Approach);
        run(a,14);assert(!a.home.glass);
    }
    for(int i=0;i<12000;i++){
        if(i%125==0)s.home.time.receive(ActivityClock::packet(i/9,21051,i%3,Presence::Active));
        if(i%251==0)s.home.request=S((i/251)%9+1);
        s.home.gesture.sample(.26f*sinf(i*.01f),i%600<50?-1:1,i%1000==1?270:0,0,.04f);
        run(s,1);
        assert(s.home.keeps.valid()&&!s.memory.interactions);
        if(i%3==0){Frame f{};render(f,s,0,false,View::project(cosf(i*.02f),sinf(i*.03f)));}
    }
    puts("Home: time, rain, host transitions, privacy, stash after reboot, tidy, IMU gestures, dreams, interrupts and 4000 views OK");
}
