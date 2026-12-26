#include "touch_view.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace breach;

static Life home(unsigned shelf){
    Life s(2468);
    s.loot.shelf=shelf;s.studio.restore(shelf);
    s.studio.notice(shelf==0x175d4e6a?1:0x156);
    s.mic=s.speakerLevel=1;
    return s;
}
static void draw(const Life &s,View v,bool away){
    Frame frame{};
    render(frame,s,0,away,v);
    fwrite(&frame,sizeof frame,1,stdout);
}
static void preview(bool stills){
    for(auto shelf:{0x175d4e6au,0x81733224u}){
        auto s=home(shelf);
        if(stills){
            for(auto o:{Offset{0,0},Offset{-1,0},Offset{1,0},Offset{0,-1},Offset{0,1}})
                draw(s,View::project(o.x,o.y),true);
        }else{
            for(int i=0;i<160;i++){
                float t=6.2831853f*i/160;
                s.clock=i*.04f;
                draw(s,View::project(sinf(t),sinf(2*t)),true);
            }
        }
    }
}
static void actions(bool output){
    for(auto place:{Studio::Desk,Studio::Lamp,Studio::Bed,Studio::Storage}){
        auto s=home(0x175d4e6a);
        s.step(.04f,{60,false,75,0,place});
        for(int i=0;i<160;i++){
            s.step(.04f);
            if((place==Studio::Desk && s.usingDesk())||
               (place==Studio::Lamp && s.pullTime()>.75f)||
               (place==Studio::Bed && s.bedTime==Life::tuckedTime)||
               (place==Studio::Storage && s.rummage()==1))break;
        }
        for(auto o:{Offset{0,-1},Offset{1,0},Offset{0,1},Offset{-1,0}}){
            View v=View::project(o.x,o.y);
            if(output)draw(s,v,false);
            else {
                Frame f{};
                render(f,s,0,false,v);
                auto p=place==Studio::Desk?v.seat(1):place==Studio::Bed?v.mattress():v.point(s.x,95);
                auto hit=unproject({p.x,false,p.y-10},v,&s);
                assert(hit.furniture==Studio::None && hit.x>=0 && hit.x<140);
            }
        }
    }
}
static void verify(){
    auto s=home(0x175d4e6a);
    // Fetch removes the foreground ball so it cannot occlude a foot.
    // living_test covers visibility in fetch and ordinary trips separately.
    s.home.play.trip=Trip::Ball;
    constexpr Color ink=0x1083;
    for(int i=-20;i<=20;i++)for(int j=-20;j<=20;j++){
        auto v=View::project(i*.05f,j*.05f);
        Frame frame{};
        render(frame,s,0,true,v);
        for(auto site:{Offset{20,96},Offset{43,95},Offset{91,88},Offset{116,88},Offset{135,94}}){
            auto p=v.point(site.x,site.y);
            float u=(site.y-72)/36.f;
            float tileY=(1-u)*(72+v.back.y)+u*108;
            assert(std::abs(tileY-p.y)<.501f);
            assert(p.y>=72+v.back.y && p.y<107);
            // The ink outline of the front feet/base must actually reach this row.
            bool contact=false;
            for(int x=p.x-2;x<=p.x+2;x++)contact|=frame.pixels[p.y][x]==ink;
            if(!contact)fprintf(stderr,"no foot %d,%d view %d,%d projected %d,%d\n",site.x,site.y,i,j,p.x,p.y);
            assert(contact);
        }
        auto touch=[&](Offset p,Studio::Place place){
            auto in=unproject({p.x,false,p.y},v,&s);
            if(in.furniture!=place)fprintf(stderr,"touch %d at %d,%d view %d %d\n",int(place),p.x,p.y,i,j);
            assert(in.furniture==place);
        };
        touch(v.point(104,82,24),Studio::Desk);
        touch(v.point(135,94,8),Studio::Storage);
        touch(v.lamp(),Studio::Lamp);
        touch(v.point(39,90,10),Studio::Bed);
    }
    for(int x:{-1,0,1}){
        auto a=View::project(x,-1),b=View::project(x,1);
        int expanded=a.point(104,88,16).y-a.point(104,79,16).y;
        int compressed=b.point(104,88,16).y-b.point(104,79,16).y;
        assert(compressed>=1 && expanded>compressed);
        assert(std::abs(expanded-compressed-(b.back.y-a.back.y)*9.f/36)<=1);
    }
    actions(false);
    puts("Ground: 1681 views, 8405 rendered floor contacts, 6724 furniture hits and 16 tilted actions OK");
}
int main(int argc,char**argv){
    if(argc==1)verify();
    else if(!strcmp(argv[1],"actions"))actions(true);
    else preview(!strcmp(argv[1],"stills"));
}
