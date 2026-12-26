#include "crossing.h"
#include "touch_view.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace breach;

static Life room(unsigned shelf,unsigned tone){
    Life s(123);
    s.loot.shelf=shelf;s.studio.restore(shelf);
    if(tone)s.studio.notice(tone);
    s.mic=1;s.speakerLevel=1;
    return s;
}
static void draw(const Life &s,View v=View::project(0,0)){
    Frame f{};
    render(f,s,0,false,v);
    fwrite(&f,sizeof f,1,stdout);
}
int main(int argc,char **argv){
    constexpr unsigned home=0x175d4e6a,alternate=0x81733224;
    auto s=room(home,1);
    if(argc>1){
        if(!strcmp(argv[1],"stills")){
            for(unsigned set:{home,alternate}){
                auto a=room(set,set==home?1:0x106);
                for(float z:{1.f,0.f,-.42f}){a.z=z;a.x=80;draw(a);}
            }
        }else{
            for(unsigned set:{home,alternate}){
                auto a=room(set,set==home?1:0x106);
                for(int n=0;n<200;n++){
                    Input input;
                    if(n==3)input=unproject({49,false,74},View::project(0,0),&a);
                    if(n==91)input=unproject({86,false,105},View::project(0,0),&a);
                    a.step(.04f,input);
                    float x=std::sin(n*.031416f)*.57f;
                    draw(a,View::project(x,.41f*std::sin(n*.062832f)));
                }
            }
        }
        return 0;
    }
    assert(s.studio.pieces[0]==0x17&&s.studio.pieces[1]==0x4e&&
           s.studio.pieces[2]==0x6a&&s.studio.pieces[3]==0x5d);
    Studio saved=s.studio;
    saved.restore(0x82763522);
    assert(saved.pieces[0]==0x82&&saved.pieces[1]==0x22&&
           saved.pieces[2]==0x76&&saved.pieces[3]==0x35);
    saved.restore(0x81726742);
    assert(saved.pieces[2]==0x67&&saved.pieces[3]==0x35&&saved.valid());
    Studio colours;
    for(int i=0;i<8;i++)colours.notice(0x101);
    assert(colours.summary()==0x101);
    colours.notice(0x32);assert(colours.hue==1);
    for(int i=0;i<5;i++)colours.notice(0x32);
    assert(colours.hue==3 && !colours.dusk);
    assert(!Studio::swatch(0x10f)&&!Studio::swatch(0xfff)&&!Studio::swatch(0));
    Crossing c(31);
    c.receive(42,0,'P');c.receive(42,31,'G');
    for(int i=0;i<140&&!c.away();i++){c.receive(42,c.trip,'P');c.tick(s,.05,{});}
    assert(c.phase=='M');
    c.gift(s,42,c.trip-1,'T',8);c.gift(s,25,c.trip,'T',8);c.gift(s,42,c.trip,'T',0x9f);
    c.gift(s,42,c.trip,'T',0x166);c.gift(s,42,c.trip,'T',3);
    c.gift(s,42,c.trip,'D',0x76);
    assert(s.studio.hue==1);
    for(int i=0;i<60&&c.phase!='H';i++){c.receive(42,c.trip,'P');c.tick(s,.05,{});}
    assert(s.studio.hue==6&&s.studio.dusk&&s.studio.likes[5]==6);
    assert(s.studio.pieces[2]==0x76&&s.studio.pieces[0]==0x17&&s.loot.shelf==0x5d4e6a76);
    assert(s.memory.interactions==0);
    for(float x:{-.7f,0.f,.7f})for(float y:{-.7f,0.f,.7f}){
        auto v=View::project(x,y);
        for(float z:{-.42f,0.f,.5f,1.f}){
            auto a=room(home,1);a.x=80;a.z=z;
            FloorView body(v,z);
            auto in=unproject({int(std::round(body.x(80))),false,int(std::round(body.y(80)))},v,&a);
            assert(std::abs(in.x-80)<=1&&std::abs(in.depth-z)<.01);
            Frame f{};render(f,a,0,false,v);
            assert(f.pixels[10][10]!=0);
            for(int i=0;i<4;i++){
                auto hit=unproject({75+i*17+v.rack.x,false,25+v.rack.y},v,&a);
                assert(hit.x==75+i*17&&hit.y==25);
            }
        }
    }
    auto a=room(home,1);
    View v=View::project(0,0);
    a.step(.04f,unproject({49,false,74},v,&a));
    assert(a.goalZ==1);
    for(int i=0;i<60;i++)a.step(.04f);
    assert(a.z>.98f);
    a.step(.04f,unproject({86,false,104},v,&a));
    for(int i=0;i<60;i++)a.step(.04f);
    assert(a.z<-.38f);
    for(int i=0;i<20000;i++){
        a.step(.04f);
        assert(a.z>=-.42f&&a.z<=1.f);
        if(a.playing())assert(std::abs(a.z)<.005f);
        if(i%4==0){
            Frame f{};
            render(f,a,0,false,View::project(std::cos(i*.002f),std::sin(i*.003f)));
        }
    }
    puts("Studio: 8 designs, shelf rollover, colour preference, packet guards, depth taps and 5000 animated renders OK");
}
