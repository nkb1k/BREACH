#include "breach.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
int main(int argc,char**argv){
    breach::Frame f{};
    breach::Life s(argc>1?unsigned(strtoul(argv[1],nullptr,10)):57237);
    bool interact=argc>2&&!strcmp(argv[2],"touch");
    for(int ms=0;ms<30000;ms+=40){
        auto old=s.choices;
        breach::Input input;
        if(interact){
            if(ms>=7200&&ms<7400)input.x=110;
            if(ms>=11000&&ms<12900)input.x=110;
            if(ms>=16400&&ms<17200&&ms%320<120)input.x=83;
        }
        s.step(.04f,input);
        if(old!=s.choices)fprintf(stderr,"%5d %s %s -> %.1f\n",ms,s.name(),s.mood(),s.target);
        breach::render(f,s);
        if(fwrite(&f,sizeof f,1,stdout)!=1)return 1;
    }
}
