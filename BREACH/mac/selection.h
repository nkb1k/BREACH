#pragma once
#include <vector>
struct Find {
    unsigned code;
    int right,top;
    unsigned hue=0;
};
inline Find chooseProp(const std::vector<Find> &pool,unsigned shelf,unsigned trip,unsigned favourite,unsigned colour){
    if(pool.empty())return {0,0,0};
    int best=-10000;
    Find result{};
    for(unsigned i=0;i<pool.size();i++){
        auto candidate=pool[(trip+i)%pool.size()];
        int score=candidate.right?10:0;
        if(favourite && candidate.code/16==favourite)score+=32;
        if(colour && candidate.hue==colour)score+=18;
        if(!shelf && candidate.code/16==1)score+=12;
        for(unsigned v=shelf;v;v>>=8){
            if((v&255)==candidate.code)score-=50;
            if((v&255)/16==candidate.code/16)score-=25;
        }
        if(score>best){best=score;result=candidate;}
    }
    return result;
}
