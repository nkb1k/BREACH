#pragma once
#include <algorithm>
#include <cstdint>

namespace breach {
enum class Command:uint8_t {
    None,Call,Louder,Quieter,Mute,Restore,Brighter,Dimmer,Full,Low,Lock,MaxVolume,MinVolume,NormalVolume,
    Doing,Come,Visit,Return,Bed,Cute,Show,Welcome,Work,Fetch
};
struct Phrase {const char *text;Command command;};
inline constexpr Phrase vocabulary[]={
    {"xiao xi",Command::Call},{"xi xi",Command::Call},{"xi",Command::Call},
    {"xiao xi guo lai",Command::Call},{"xi guo lai",Command::Call},
    {"yin liang da yi dian",Command::Louder},{"sheng yin da yi dian",Command::Louder},
    {"tiao da yin liang",Command::Louder},{"zeng da yin liang",Command::Louder},
    {"yin liang xiao yi dian",Command::Quieter},{"sheng yin xiao yi dian",Command::Quieter},
    {"tiao xiao yin liang",Command::Quieter},{"jian xiao yin liang",Command::Quieter},
    {"jing yin",Command::Mute},{"guan bi sheng yin",Command::Mute},
    {"qu xiao jing yin",Command::Restore},{"da kai sheng yin",Command::Restore},
    {"ping mu liang yi dian",Command::Brighter},{"tiao gao liang du",Command::Brighter},
    {"liang yi dian",Command::Brighter},{"tiao liang ping mu",Command::Brighter},
    {"ping mu an yi dian",Command::Dimmer},{"tiao di liang du",Command::Dimmer},
    {"an yi dian",Command::Dimmer},{"tiao an ping mu",Command::Dimmer},
    {"zui gao liang du",Command::Full},{"zui di liang du",Command::Low},
    {"suo ping",Command::Lock},{"guan bi ping mu",Command::Lock},{"suo ding ping mu",Command::Lock},
    // Keep IDs 1..30 stable for replay of earlier board traces.
    {"da sheng dian",Command::Louder},{"da sheng yi dian",Command::Louder},
    {"da dian sheng",Command::Louder},{"da yi dian",Command::Louder},
    {"sheng yin da dian",Command::Louder},{"yin liang da dian",Command::Louder},
    {"sheng yin tiao da",Command::Louder},{"yin liang tiao da",Command::Louder},
    {"ba yin liang tiao da yi dian",Command::Louder},{"ba sheng yin tiao da dian",Command::Louder},
    {"tiao gao yin liang",Command::Louder},{"zai da yi dian",Command::Louder},
    {"xiao sheng dian",Command::Quieter},{"xiao sheng yi dian",Command::Quieter},
    {"xiao dian sheng",Command::Quieter},{"xiao yi dian",Command::Quieter},
    {"sheng yin xiao dian",Command::Quieter},{"yin liang xiao dian",Command::Quieter},
    {"sheng yin tiao xiao",Command::Quieter},{"yin liang tiao xiao",Command::Quieter},
    {"ba yin liang tiao xiao yi dian",Command::Quieter},{"ba sheng yin tiao xiao dian",Command::Quieter},
    {"tiao di yin liang",Command::Quieter},{"zai xiao yi dian",Command::Quieter},
    {"ba yin liang tiao dao zui da",Command::MaxVolume},{"ba sheng yin tiao dao zui da",Command::MaxVolume},
    {"yin liang tiao dao zui da",Command::MaxVolume},{"sheng yin kai dao zui da",Command::MaxVolume},
    {"yin liang zui da",Command::MaxVolume},{"zui da yin liang",Command::MaxVolume},
    {"yin liang kai man",Command::MaxVolume},{"yin liang la man",Command::MaxVolume},
    {"ba yin liang tiao dao zui xiao",Command::MinVolume},{"ba sheng yin tiao dao zui xiao",Command::MinVolume},
    {"yin liang tiao dao zui xiao",Command::MinVolume},{"sheng yin kai dao zui xiao",Command::MinVolume},
    {"yin liang zui xiao",Command::MinVolume},{"zui xiao yin liang",Command::MinVolume},
    {"zheng chang yin liang",Command::NormalVolume},{"hui fu zheng chang yin liang",Command::NormalVolume},
    {"yin liang er dang",Command::NormalVolume},{"ba yin liang tiao dao er dang",Command::NormalVolume},
    {"liang dian",Command::Brighter},{"zai liang yi dian",Command::Brighter},
    {"ping mu liang dian",Command::Brighter},{"ping mu tiao liang dian",Command::Brighter},
    {"ba ping mu tiao liang yi dian",Command::Brighter},{"tiao liang yi dian",Command::Brighter},
    {"liang du gao yi dian",Command::Brighter},{"liang du tiao gao",Command::Brighter},
    {"ti gao liang du",Command::Brighter},{"ping mu tai an le",Command::Brighter},
    {"an dian",Command::Dimmer},{"zai an yi dian",Command::Dimmer},
    {"ping mu an dian",Command::Dimmer},{"ping mu tiao an dian",Command::Dimmer},
    {"ba ping mu tiao an yi dian",Command::Dimmer},{"tiao an yi dian",Command::Dimmer},
    {"liang du di yi dian",Command::Dimmer},{"liang du tiao di",Command::Dimmer},
    {"jiang di liang du",Command::Dimmer},{"ping mu tai liang le",Command::Dimmer},
    {"ba liang du tiao dao zui gao",Command::Full},{"ba liang du tiao dao zui da",Command::Full},
    {"ba ping mu tiao dao zui liang",Command::Full},{"liang du tiao dao zui gao",Command::Full},
    {"liang du tiao dao zui da",Command::Full},{"ping mu zui liang",Command::Full},
    {"liang du la man",Command::Full},{"zui da liang du",Command::Full},
    {"ba liang du tiao dao zui di",Command::Low},{"ba liang du tiao dao zui xiao",Command::Low},
    {"ba ping mu tiao dao zui an",Command::Low},{"liang du tiao dao zui di",Command::Low},
    {"liang du tiao dao zui xiao",Command::Low},{"ping mu zui an",Command::Low},
    {"zui xiao liang du",Command::Low},
    {"sheng yin tiao dao zui da",Command::MaxVolume},{"ba yin liang kai dao zui da",Command::MaxVolume},
    {"sheng yin tiao dao zui xiao",Command::MinVolume},{"ba yin liang kai dao zui xiao",Command::MinVolume},
    {"ba ping mu liang du tiao dao zui gao",Command::Full},{"ping mu liang du tiao dao zui da",Command::Full},
    {"ba ping mu liang du tiao dao zui di",Command::Low},{"ping mu liang du tiao dao zui xiao",Command::Low},
    {"ba yin liang tiao da",Command::Louder},{"tiao da yi dian",Command::Louder},
    {"ba yin liang tiao xiao",Command::Quieter},{"tiao xiao yi dian",Command::Quieter},
    {"ping mu tiao liang yi dian",Command::Brighter},{"liang du tiao gao yi dian",Command::Brighter},
    {"ping mu tiao an yi dian",Command::Dimmer},{"liang du tiao di yi dian",Command::Dimmer},
    {"ni zai gan ma",Command::Doing},{"ni zai zuo shen me",Command::Doing},
    {"guo lai",Command::Come},{"dao wo zhe li lai",Command::Come},{"guo lai tie tie",Command::Come},
    {"chu qu wan ba",Command::Visit},{"qu zhuo mian wan",Command::Visit},
    {"hui jia la",Command::Return},{"kuai hui jia",Command::Return},
    {"gai shui jiao le",Command::Bed},{"qu shui jiao",Command::Bed},{"wan an",Command::Bed},
    {"ni zhen ke ai",Command::Cute},{"hao ke ai",Command::Cute},
    {"gei wo kan kan ni de bao bei",Command::Show},{"kan kan ni de bao bei",Command::Show},
    {"wo hui lai le",Command::Welcome},{"wo yao gong zuo le",Command::Work},
    {"pei wo wan qiu",Command::Fetch},{"qu jian qiu",Command::Fetch}
};
inline constexpr int phraseCount=sizeof vocabulary/sizeof *vocabulary;
inline constexpr float nameFloor=.24f, commandFloor=.10f;
inline Command recognize(int id,float score,bool recent){
    if(id<1||id>phraseCount||(!recent&&score<.8f))return Command::None;
    auto cmd=vocabulary[id-1].command;
    // Only the four one-step commands get the lowest thresholds.
    int syllables=1;
    for(auto p=vocabulary[id-1].text;*p;p++)syllables+=*p==' ';
    float threshold=.16f;
    if(cmd==Command::Louder||cmd==Command::Quieter||cmd==Command::Brighter||cmd==Command::Dimmer)
        threshold=syllables>=3?commandFloor:.22f;
    if(cmd==Command::MaxVolume)threshold=syllables>=6?.16f:.22f;
    if(cmd>=Command::Doing)threshold=syllables>=3?.13f:.30f;
    if(cmd==Command::Call)threshold=id==3?.44f:nameFloor;
    if(cmd==Command::Lock)threshold=syllables<4?.40f:.29f;
    if(syllables<=2&&cmd==Command::Mute)threshold=.40f;
    return score>=threshold?cmd:Command::None;
}
// The recognizer has only the name vocabulary when this gate is closed.
struct NameGate {
    static constexpr int64_t window=8000000;
    int64_t start=0,end=0;
    bool awaitingReply=false;
    bool open()const{return end!=0;}
    void reset(){start=end=0;awaitingReply=false;}
    bool ready(int64_t now)const{return open() && now>=start && now<end;}
    void afterReply(int64_t now){
        if(open() && awaitingReply && now<end){start=now;end=now+window;awaitingReply=false;}
    }
    void tick(int64_t now){if(open() && now>=end)reset();}
    Command accept(Command c,int64_t now){
        tick(now);
        if(c==Command::Call){
            start=now+450000;end=start+window;awaitingReply=true;
            return c;
        }
        if(!ready(now)||c==Command::None)return Command::None;
        reset();
        return c;
    }
};
struct Controls {
    unsigned volume=2,previous=2,brightness=10;
    bool locked=false,release=false,keyArmed=false;
    float feedback=0;
    Command indicator=Command::None;
    bool apply(Command c){
        if(c==Command::None||c==Command::Call||c>=Command::Doing)return false;
        if(locked)return false;
        indicator=c;
        feedback=1.55f;
        switch(c){
        case Command::Louder:volume=std::min(volume+1,5u);break;
        case Command::Quieter:if(volume)--volume;break;
        case Command::MaxVolume:volume=5;break;
        case Command::MinVolume:volume=1;break;
        case Command::NormalVolume:volume=2;break;
        case Command::Mute:volume=0;break;
        case Command::Restore:volume=previous;break;
        case Command::Brighter:brightness=std::min(10u,brightness+1);break;
        case Command::Dimmer:if(brightness>1)--brightness;break;
        case Command::Full:brightness=10;break;
        case Command::Low:brightness=1;break;
        case Command::Lock:locked=true;release=keyArmed=false;feedback=0;break;
        default:return false;
        }
        if(volume)previous=volume;
        return true;
    }
    bool block(bool contact,bool key,float dt){
        feedback=std::max(0.f,feedback-dt);
        if(release){release=contact||key;return true;}
        if(!locked)return false;
        // Require a new press. The key already held at lock or boot cannot unlock.
        if(!key)keyArmed=true;
        if(key&&keyArmed){locked=false;release=true;keyArmed=false;}
        return true;
    }
    unsigned output()const{return locked?0:volume;}
    bool listening(bool preference)const{return !locked&&preference;}
    uint16_t packed()const{return volume|(previous<<4)|(brightness<<8)|(locked?0x8000:0);}
    bool restore(uint16_t v){
        unsigned level=v&15,last=(v>>4)&15,light=(v>>8)&127;
        if(level>5||!last||last>5||!light||light>10)return false;
        volume=level;previous=last;brightness=light;locked=(v&0x8000)!=0;
        keyArmed=release=false;
        return true;
    }
    unsigned duty()const{return locked?1024u:1024u-(1024u*brightness+5)/10;}
    bool volumeBar()const{return (indicator>=Command::Louder&&indicator<=Command::Restore)||
        indicator==Command::MaxVolume||indicator==Command::MinVolume||indicator==Command::NormalVolume;}
};
}
