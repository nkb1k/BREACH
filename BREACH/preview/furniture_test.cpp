#include "crossing.h"
#include "touch_view.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace breach;

static Life home(bool vinyl=false){
    Life s(805);
    s.loot.shelf=vinyl?0x81733224:0x175d4e6a;
    s.studio.restore(s.loot.shelf);
    s.studio.notice(vinyl?0x156:1);
    s.mic=s.speakerLevel=1;
    return s;
}
static Input touch(const Life &s,Studio::Place p,View v=View::project(0,0)){
    auto d=v.desk(),c=v.chest();
    Input raw;
    if(p==Studio::Desk)raw={d.x,false,d.y-22};
    if(p==Studio::Lamp)raw={v.lamp().x,false,v.lamp().y};
    if(p==Studio::Storage)raw={c.x,false,c.y-9};
    if(p==Studio::Bed)raw={v.mattress().x-7,false,v.mattress().y};
    auto in=unproject(raw,v,&s);
    assert(in.furniture==p);
    return in;
}
static void demo(bool stills){
    for(bool vinyl:{false,true}){
        auto s=home(vinyl);
        for(int n=0;n<375;n++){
            Input in;
            if(n==8)in=touch(s,Studio::Desk);
            if(n==121)in=touch(s,Studio::Storage);
            if(n==200)in=touch(s,Studio::Lamp);
            if(n==311)in=touch(s,Studio::Lamp);
            s.step(.04f,in);
            if(stills && n!=66&&n!=188&&n!=268&&n!=290)continue;
            Frame f{};render(f,s);
            fwrite(&f,sizeof f,1,stdout);
        }
    }
}
int main(int argc,char **argv){
    if(argc>1){demo(!strcmp(argv[1],"stills"));return 0;}
    for(bool vinyl:{false,true}){
        auto s=home(vinyl);
        for(float x:{-1.f,0.f,1.f})for(float y:{-1.f,0.f,1.f}){
            auto v=View::project(x,y);
            for(auto place:{Studio::Desk,Studio::Lamp,Studio::Storage,Studio::Bed})
                touch(s,place,v);
        }
        auto run=[](Life &a,int n){while(n--)a.step(.05f);};
        s.z=s.goalZ=.84f;
        s.step(.05f,touch(s,Studio::Desk));
        assert(s.act==Act::Desk&&!s.seat);
        run(s,55);
        assert(s.usingDesk()&&s.z==0);
        auto v=View::project(-.72f,.67f);
        auto d=v.seat(1);
        auto body=unproject({d.x,false,d.y-10},v,&s);
        assert(body.furniture==Studio::None&&body.x==s.x);
        auto stop=s;
        stop.step(.05f,body);
        assert(stop.act==Act::Approach&&stop.seat>0);
        run(stop,14);assert(!stop.seat);
        Frame f{},g{};
        render(f,s);run(s,7);render(g,s);
        int changes=0;
        for(int j=52;j<65;j++)for(int i=92;i<111;i++)changes+=f.pixels[j][i]!=g.pixels[j][i];
        assert(changes>0);
        auto leave=s;
        Crossing c(31);
        c.receive(42,0,'P');c.receive(42,31,'G');
        for(int j=0;j<30&&c.phase=='H';j++)c.tick(leave,.05f,{});
        assert(c.phase=='O'&&!leave.seat);
        s.step(.05f,touch(s,Studio::Storage));
        run(s,55);
        assert(s.act==Act::Storage&&s.rummage()==1&&!s.seat);
        s.step(.05f,touch(s,Studio::Lamp));
        run(s,15);
        assert(!s.switches&&s.lampOn);
        stop=s;stop.step(.05f,{79,false,102});run(stop,31);
        assert(!stop.switches&&stop.lampOn);
        run(s,52);
        assert(s.act==Act::Lamp&&s.switches==1&&!s.lampOn&&!s.lampLevel);
        render(f,s);
        s.step(.05f,touch(s,Studio::Lamp));run(s,28);
        assert(s.lampOn&&s.lampLevel==1&&s.switches==2);
        render(g,s);
        assert(f.pixels[75][10]!=g.pixels[75][10]);
        s=home(vinyl);s.energy=.1f;run(s,122);
        assert(s.act==Act::Sleep&&!s.lampOn&&s.switches==1);
        run(s,360);assert(s.lampOn&&s.switches==2);
        s=home(vinyl);
        int games=0,boxes=0,light=0;
        for(int i=0;i<36000;i++){
            s.step(.05f);
            games+=s.usingDesk();
            boxes+=s.rummage()>.9f;
            light+=s.act==Act::Lamp;
            assert(!s.seat||(!s.bedTime && s.z==0));
            if(i%6==0)render(f,s,0,false,View::project(sinf(i*.003f),cosf(i*.004f)));
        }
        assert(games>500&&boxes>100&&light>50&&s.switches>6&&!s.memory.interactions);
        printf("30 min autonomous %s, desk %.1fs, storage %.1fs, %u pulls, no training OK\n",
            vinyl?"vinyl":"computer",games*.05,boxes*.05,s.switches);
    }
    Life bare(71);
    for(int i=0;i<5000;i++){
        bare.step(.05f);assert(!bare.usingFurniture()&&!bare.seat&&!bare.switches);
    }
    puts("Furniture: projected taps, body, depth, interruption, light spill, sleep, wake and departure OK");
    return 0;
}
