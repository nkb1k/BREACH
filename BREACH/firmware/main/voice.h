#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "breach.h"

namespace breach {
enum class Cry:uint8_t { Quiet, Ask, Purr, Chirp, Gasp, Dream, Hush, Mutter, Pounce,
                         Vanish, Home, Find, Tune, Count };
inline const char *cryName(Cry c){
    static constexpr const char *names[]={"quiet","ask","purr","chirp","gasp","dream","hush",
        "mutter","pounce","vanish","home","find","tune"};
    return names[int(c)];
}
inline Cry replySound(Reply r){
    static constexpr Cry replies[]={Cry::Quiet,Cry::Dream,Cry::Hush,Cry::Ask,Cry::Chirp,Cry::Purr,Cry::Mutter};
    return replies[int(r)];
}
struct Utterance {
    Cry cry;
    uint32_t seed;
    float energy;
    unsigned bond;
};

// The same 16 kHz mono renderer runs in the desktop preview and on the S3.
class Voice {
    static constexpr int size=1024;
    float wave[size+1]{};
    float echo[2048]{};
    uint32_t rng=1;
    struct Note {
        int start,length;
        float from,mid,to,volume,open;
    } notes[4]{};
    unsigned count=0;
    int tick=0,end=0,idx=0;
    float phase=0,shade=0,breath=0,whisper=0;
    float halo=0,ring=0;
    float pitch=1,stretch=1,rough=0,waver=0,air=0,ghost=0;
    float rnd(){
        rng^=rng<<13; rng^=rng>>17; rng^=rng<<5;
        return (rng>>8)*(1.f/8388608.f)-1;
    }
    float tone(float p) const {
        int k=int(p);
        int i=k&(size-1);
        return wave[i]+(p-k)*(wave[i+1]-wave[i]);
    }
    void note(int when,int duration,float a,float b,float c,float gain,float vowel){
        float offset=1+rnd()*.025f;
        Note n{int(when*16*stretch),int(duration*16*stretch),a*offset,b*offset,c*offset,gain,vowel};
        notes[count++]=n;
        end=n.start+n.length+5120;
    }
public:
    static constexpr int rate=16000;
    void init(){
        for(int i=0;i<=size;i++)wave[i]=sinf(i*6.283185307f/size);
    }
    int length() const {return end;}
    void begin(Utterance u){
        rng=u.seed?u.seed:1;
        tick=end=idx=count=0;phase=shade=breath=whisper=0;
        halo=ring=0;
        std::fill_n(echo,2048,0.f);
        pitch=.93f+.105f*u.energy+.054f*rnd();
        stretch=1.08f-.13f*u.energy+.075f*rnd();
        rough=.06f;waver=.021f;air=.035f;ghost=.13f;
        switch(u.cry){
        case Cry::Ask: // a rounded "wu" followed by a small questioning upturn
            note(0,165,415,318,354,.62f,.18f);
            note(194,384,344,569,692,.86f,.78f);break;
        case Cry::Purr:
            rough=.44f;waver=.033f;
            note(0,303,422,278,254,.84f,.25f);
            note(327,486+int(u.bond*1.8f),278,326,215,.78f,.14f);break;
        case Cry::Chirp:
            note(0,175,355,629,568,.82f,.78f);
            note(211,146,532,799,720,.70f,.85f);
            note(397,198,638,721,435,.69f,.49f);break;
        case Cry::Gasp:
            air=.14f;waver=.054f;ghost=.23f;
            note(0,209,528,968,382,.75f,.74f);break;
        case Cry::Dream:
            air=.069f;rough=.15f;ghost=.23f;
            note(0,862,265,403,186,.59f,.31f);break;
        case Cry::Hush:
            air=.16f;rough=.25f;ghost=.29f;waver=.069f;
            note(0,129,388,470,367,.47f,.19f);
            note(263,346,336,319,218,.47f,.32f);break;
        case Cry::Mutter:
            rough=.21f;
            note(0,129,391,320,240,.59f,.19f);
            note(178,153,361,299,273,.62f,.13f);break;
        case Cry::Pounce:
            note(0,274,315,751,498,.69f,.92f);break;
        case Cry::Vanish:
            ghost=.35f;air=.094f;waver=.039f;
            note(0,470,560,388,192,.64f,.11f);break;
        case Cry::Home:
            note(0,306,275,447,408,.70f,.53f);
            note(326,291,445,357,295,.73f,.21f);break;
        case Cry::Find:
            note(0,135,383,470,519,.67f,.65f);
            note(194,238,590,743,578,.72f,.72f);
            note(496,289,527,496,314,.68f,.21f);break;
        case Cry::Tune:
            ghost=.22f;
            note(0,227,379,397,389,.49f,.20f);
            note(274,205,455,468,470,.49f,.24f);
            note(540,425,567,586,551,.53f,.36f);break;
        default:break;
        }
    }
    int16_t sample(){
        if(tick>=end)return 0;
        while(idx<int(count) && tick>=notes[idx].start+notes[idx].length)++idx;
        float dry=0;
        if(idx<int(count) && tick>=notes[idx].start){
            const auto &n=notes[idx];
            int at=tick-n.start;
            float u=float(at)/n.length;
            // Legato two-part glide, a little catch in the throat, and a late vibrato.
            float v=u<.42f?u/.42f:(u-.42f)/.58f;
            v=v*v*(3-2*v);
            float hz=u<.42f?n.from+(n.mid-n.from)*v:n.mid+(n.to-n.mid)*v;
            float wobble=tone(tick*.414f)+.39f*tone(tick*.817f);
            float flutter=tone(tick*1.703f+25*tone(tick*.21f));
            hz*=pitch*(1+waver*(.33f+.67f*u)*wobble+.032f*rough*flutter);
            phase+=hz*(size/float(rate));
            shade+=hz*(size/float(rate))*(.502f+.013f*tone(tick*.168f));
            if(phase>=size)phase-=size;
            if(shade>=size)shade-=size;
            float arch=tone(512*u);
            float vowel=n.open*(.22f+.78f*arch);
            float f=phase+vowel*54*tone(phase)+64;
            float vocal=.55f*tone(f)+(.14f+.19f*vowel)*tone(2*f+40)
                +(.055f+.11f*vowel)*tone(3*f+150)+.052f*vowel*tone(4*f);
            float under=ghost*(tone(shade)+.36f*tone(3*shade+84));
            breath+=.54f*(rnd()-breath);
            whisper+=.14f*(breath-whisper);
            float edge=std::min({1.f,at/370.f,(n.length-at)/890.f});
            float envelope=edge*edge*(3-2*edge)*(.39f+.61f*arch);
            dry=n.volume*envelope*((vocal+under)*(1-rough*(.5f-.5f*flutter))
                 +air*(breath-whisper)*(1.65f-arch));
            ring=std::max(ring,envelope*n.volume*(.05f+ghost*.28f));
        }
        // One faint inharmonic overtone, like a glass bead ringing after a call.
        const Note &last=notes[std::min(idx,int(count)-1)];
        halo+=last.mid*pitch*(size/float(rate))*(2.027f+.035f*tone(.23f*tick));
        if(halo>=size)halo-=size;
        dry+=ring*(.68f*tone(halo)+.32f*tone(halo+95*tone(tick*.37f)));
        ring*=.99931f;
        // A dark, very short room tail. Fade it to exact silence before releasing the amp.
        float tail=echo[(tick-1157)&2047]*.175f+echo[(tick-1919)&2047]*.113f;
        float out=dry+tail;
        echo[tick&2047]=out;
        float fade=std::min(1.f,(end-tick)/1500.f);
        ++tick;
        return int16_t(std::clamp(out*fade*21800.f,-23900.f,23900.f));
    }
};
}
