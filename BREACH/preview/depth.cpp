#include "breach.h"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace breach;
int main(int argc,char**){
    Life s(123);
    s.loot.shelf=0x175d4e6a;s.studio.restore(s.loot.shelf);s.mic=1;s.speakerLevel=1;
    Frame f{};
    for(int n=0;n<(argc>1?200:5);++n){
        float t=n*6.2831853f/200;
        float x[]={0,.7f,-.7f,-1,1},y[]={0,.7f,-.7f,0,0};
        auto v=argc>1?View::project(.93f*sinf(t),.72f*sinf(2*t)):View::project(x[n],y[n]);
        if(argc>1){s.clock=t;s.breath=3*t;}
        render(f,s,0,false,v);
        fwrite(&f,sizeof f,1,stdout);
    }
}
