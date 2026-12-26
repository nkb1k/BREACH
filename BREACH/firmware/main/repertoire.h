#pragma once
#include "voice.h"
namespace breach {
// A call or a touch on the pet can be answered. Walking, playing and
// crossing the seam never trigger the speaker by themselves.
class Repertoire {
    unsigned preview=0;
    bool bodyTap=false;
public:
    Cry sample(){
        if(++preview>=unsigned(Cry::Count))preview=1;
        return Cry(preview);
    }
    Cry choose(const Life &s,char phase,Reply oldReply,bool changed,Input input) {
        if(s.speakerLevel<=0 || phase!='H' || input.button){
            bodyTap=false;
            return Cry::Quiet;
        }
        if(s.reply!=Reply::None && s.reply!=oldReply){
            bodyTap=false;
            if(s.stage()>=3 && s.reply==Reply::Bounce)return Cry::Pounce;
            if(s.stage()>=2 && s.reply==Reply::Listen && s.choices%3==0)return Cry::Tune;
            if(s.stage()>=1 && s.reply==Reply::Cuddle && s.choices%2)return Cry::Find;
            return replySound(s.reply);
        }
        // Defer a short touch until release so holding it yields just one purr.
        if(changed){
            bodyTap=s.act==Act::Approach && input.x>=0 &&
                std::abs(input.x-s.x)<=22 && input.y>=55 && input.y<=99;
            if(s.act==Act::Purr && input.x>=0)return Cry::Purr;
        }
        if(bodyTap && input.x<0){
            bodyTap=false;
            if(s.act==Act::Approach)return Cry::Mutter;
        }
        return Cry::Quiet;
    }
};
}
