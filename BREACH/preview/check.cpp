#include "breach.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <cstring>
#include <initializer_list>

using namespace breach;
static void advance(Life& s,int frames,Input in={}){
    for(int i=0;i<frames;++i)s.step(.05f,in);
}
int main(){
    Life a(1234),b(5678);
    Frame f{},prev{};
    constexpr int count=int(Act::Hide)+1;
    int visits[int(Act::Scene)+1]{},diff=0,pairs=0,missed=0,frames=0;
    for(int i=0;i<24*3600*20;++i){
        auto old=a.choices;
        float x=a.x;
        a.step(.05f);
        if(old!=a.choices)visits[int(a.act)]++;
        assert(a.age<19 && a.x>=27 && a.x<=128 && std::abs(a.x-x)<3.2f);
        for(float v:{a.energy,a.fear,a.trust,a.curiosity,a.nap,a.lean,a.alarm,a.bliss,a.jump})
            assert(std::isfinite(v)&&v>=0&&v<=1);
        if(i<6000){
            b.step(.05f);
            diff+=a.act!=b.act;
            if(i%300==0){
                render(f,a);
                if(i>0 && memcmp(&f,&prev,sizeof f))++pairs;
                prev=f;
            }
        }
    }
    assert(diff>1500 && pairs>=17);
    for(int i=0;i<count;i++){
        a.act=Act(i);
        printf("%s %d\n",a.name(),visits[i]);
        if(a.act!=Act::Purr && a.act!=Act::Approach)assert(visits[i]>0);
    }
    Life s(1425);
    advance(s,1,{144});assert(s.act==Act::Approach && s.target==128);
    advance(s,5);
    advance(s,1,{20});advance(s,3);advance(s,1,{20});
    assert(s.act==Act::Startle && s.fear>.95f && s.presses==3);
    advance(s,22);assert(s.act==Act::Flee);
    advance(s,55);assert(s.fear<.8f);
    float before=s.trust;
    advance(s,50,{60});assert(s.act==Act::Purr && s.bliss>.9f && s.trust>before && s.presses==4);
    advance(s,1);advance(s,1,{-1,true});assert(s.act==Act::Startle);
    Life sleepy(2468);
    sleepy.energy=.1f;
    advance(sleepy,100);assert(sleepy.act==Act::Sleep);
    advance(sleepy,1,{56});assert(sleepy.act==Act::Approach);

    for(unsigned seed:{103u,343u,32654u}){
        Life r(seed);
        for(int i=0;i<3000;++i){
            Input in;
            if(i>=1800&&i<1850)in.x=0;
            if(i==2010||i==2014||i==2020)in.x=159;
            r.step(.05f,in);
            render(f,r);
            int reds=0;
            for(auto &row:f.pixels)for(auto c:row)
                if((c>>11)>21 && ((c>>5)&63)<22 && (c&31)<11)++reds;
            if(reds<4)missed++;
            ++frames;
        }
    }
    printf("24h OK, 15s snapshots changed %d/19, %d frames, %d obscured tips\n",pairs,frames,missed);
    return missed?1:0;
}
