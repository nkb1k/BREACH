#include "voice.h"
#include "repertoire.h"
#include <cassert>
#include <cstdio>
#include <cmath>
using namespace breach;
int main(int argc,char**){
    Voice voice;
    voice.init();
    int peak=0;
    int16_t rest[4500]={};
    for(auto c:{Cry::Ask,Cry::Purr,Cry::Chirp,Cry::Gasp,Cry::Dream,Cry::Hush,Cry::Mutter,Cry::Pounce,
        Cry::Vanish,Cry::Home,Cry::Find,Cry::Tune}){
        for(int j=0;j<64;j++){
            voice.begin({c,0x89ac173u+90001u*j,(j%10)/10.f,unsigned(j%101)});
            double sum=0;
            assert(voice.length()>3000 && voice.length()<26000);
            for(int i=0;i<voice.length();i++){
                int16_t s=voice.sample();
                if(i==0||i==voice.length()-1)assert(std::abs(s)<3);
                peak=std::max(peak,std::abs(int(s)));
                sum+=double(s)*s;
                if(argc>1 && !j)fwrite(&s,2,1,stdout);
            }
            if(!j)fprintf(stderr,"%s %d ms RMS %.0f\n",cryName(c),voice.length()/16,sqrt(sum/voice.length()));
            assert(voice.sample()==0 && sum/voice.length()>400*400);
        }
        if(argc>1)fwrite(rest,sizeof rest,1,stdout);
    }
    fprintf(stderr,"768 variations with clean ends, max amplitude %d/32768\n",peak);
    assert(peak<23900);
    Life s(32);
    Repertoire rep;
    for(int i=1;i<=6;i++){
        s.reply=Reply(i);
        s.speakerLevel=0;
        assert(rep.choose(s,'H',Reply::None,true,{})==Cry::Quiet);
        s.speakerLevel=1;
        assert(rep.choose(s,'H',Reply::None,true,{})==replySound(s.reply));
        assert(rep.choose(s,'H',s.reply,false,{})==Cry::Quiet);
    }
    s.reply=Reply::None;
    s.act=Act::Purr;
    assert(rep.choose(s,'H',Reply::None,true,{73,false,75})==Cry::Purr);
    assert(rep.choose(s,'H',Reply::None,true,{})==Cry::Quiet);
    s.speakerLevel=0;
    assert(rep.choose(s,'H',Reply::None,true,{73,false,75})==Cry::Quiet);
    Life pet(78);
    pet.speakerLevel=1;
    Repertoire social;
    auto tick=[&](Input in){
        auto prev=pet.choices;
        auto reply=pet.reply;
        pet.step(.05f,in);
        return social.choose(pet,'H',reply,pet.choices!=prev,in);
    };
    assert(tick({73,false,80})==Cry::Quiet);
    assert(tick({})==Cry::Mutter);
    for(int i=0;i<18;i++)assert(tick({})==Cry::Quiet);
    int purrs=0;
    for(int i=0;i<45;i++){
        Cry c=tick({73,false,80});
        assert(c==Cry::Quiet||c==Cry::Purr);
        if(c==Cry::Purr)++purrs;
    }
    assert(purrs==1 && tick({})==Cry::Quiet);
    assert(tick({119,false,80})==Cry::Quiet && tick({})==Cry::Quiet);
    pet.speakerLevel=0;
    assert(tick({73,false,80})==Cry::Quiet && tick({})==Cry::Quiet);
    fprintf(stderr,"Soft mode: body tap 1, long pet 1, background tap 0, muted tap 0\n");
    s.speakerLevel=2;
    s.loot.toss=1;
    for(char phase:"HOMCI"){
        for(int i=0;i<=int(Act::Hobby);i++){
            s.act=Act(i);
            assert(rep.choose(s,phase,Reply::None,true,{})==Cry::Quiet);
        }
    }
    Life a(123);
    a.loot.shelf=0x72446353;
    a.speakerLevel=2;
    for(int i=0;i<24*72000;i++){
        auto old=a.choices;
        auto reply=a.reply;
        a.step(.05f);
        assert(rep.choose(a,'H',reply,a.choices!=old,{})==Cry::Quiet);
    }
    fprintf(stderr,"24h autonomous with sound enabled: 0 calls. Travel, treasure, mute, explicit replies OK\n");
}
