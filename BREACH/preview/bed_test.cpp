#include "crossing.h"
#include "touch_view.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace breach;

static Life home(unsigned set=0x175d4e6a){
    Life s(2468);
    s.loot.shelf=set;s.studio.restore(set);
    s.studio.notice(1);s.mic=1;s.speakerLevel=1;
    return s;
}
static Input tap(const Life &s,int x,int y,View v=View::project(0,0)){
    auto anchor=v.mattress();
    return unproject({x+anchor.x-46,false,y+anchor.y-80},v,&s);
}
static void advance(Life &s,int n){
    while(n--)s.step(.04f);
}
int main(int argc,char **argv){
    auto s=home();
    if(argc>1 && !strcmp(argv[1],"rooms")){
        for(unsigned set:{0x175d4e6au,0x81733224u,0u}){
            auto a=home(set);
            if(set==0x81733224u)a.studio.notice(0x156);
            for(int i=0;i<135;i++){
                a.step(.04f,i==10?tap(a,35,80):Input{});
                if(i==0||i==79||i==134){
                    Frame f{};
                    render(f,a);
                    fwrite(&f,sizeof f,1,stdout);
                }
            }
        }
        return 0;
    }
    if(argc>1){
        bool stills=!strcmp(argv[1],"stills");
        for(int i=0;i<225;i++){
            Input in;
            if(i==10)in=tap(s,35,80);
            if(i==175)in=tap(s,84,102);
            s.step(.04f,in);
            if(stills && i!=0&&i!=45&&i!=53&&i!=65&&i!=78&&i!=86&&i!=128&&i!=208)continue;
            Frame f{};render(f,s);
            fwrite(&f,sizeof f,1,stdout);
        }
        return 0;
    }
    for(unsigned set:{0u,0x175d4e6au,0x81733224u}){
        auto a=home(set);
        a.energy=.10f;
        advance(a,145);
        assert(a.act==Act::Sleep&&a.bedTime==Life::tuckedTime&&a.nap==1);
        // Check the blanket itself: it reaches the pillow and moves with breathing.
        Frame low{},high{},empty{};
        a.breath=1.57f;render(low,a);
        a.breath=4.71f;render(high,a);
        auto idle=home(set);render(empty,idle);
        assert(low.pixels[85][34]!=empty.pixels[85][34]);
        int changed=0;
        for(int y=77;y<84;y++)for(int x=33;x<51;x++)
            changed+=low.pixels[y][x]!=high.pixels[y][x];
        assert(changed>12);
        a.answer();
        assert(a.reply==Reply::Yawn);
        advance(a,5);
        assert(a.bedTime==Life::tuckedTime&&a.nap<.7f);
        advance(a,65);
        assert(a.nap==1);
        for(int i=0;i<400&&a.act==Act::Sleep;i++)a.step(.04f);
        assert(a.act==Act::Watch);
        advance(a,26);
        assert(!a.bedTime&&!a.nap);
        for(float angle:{-1.f,0.f,1.f}){
            auto v=View::project(angle,-angle);
            auto b=home(set);
            b.z=b.goalZ=1;
            auto in=tap(b,35,80,v);
            assert(in.furniture==Studio::Bed);
            b.step(.04f,in);
            for(int i=0;i<160;i++){
                b.step(.04f);
                if(b.bedTime)assert(b.x==Life::bedsideX && b.z==0);
                Frame f{};render(f,b,0,false,v);
            }
            assert(b.bedTime==Life::tuckedTime);
            b.step(.04f,tap(b,39,74,v));
            assert(b.act==Act::Approach);
            advance(b,30);
            assert(!b.nap&&!b.bedTime && b.x<Life::bedsideX);
        }
    }
    for(int i:{37,50,66,82,110}){
        auto a=home();
        a.step(.04f,tap(a,34,80));
        advance(a,i);
        assert(a.bedTime>0);
        a.step(.04f,tap(a,105,103));
        advance(a,26);
        assert(a.act==Act::Approach&&!a.bedTime&&!a.nap);
    }
    s.step(.04f,tap(s,35,80));advance(s,130);
    Crossing c(31);c.receive(42,0,'P');c.receive(42,31,'G');
    for(int i=0;i<130&&!c.away();i++){
        c.receive(42,c.trip,'P');c.tick(s,.05f,{});
        if(c.phase!='H')assert(!s.bedTime&&!s.nap);
    }
    assert(c.away());
    puts("Bedtime: nest, couch, book, depth, taps, yawn, waking, interruptions and departure OK");
}
