#include "breach.h"
#include <algorithm>
#include <cmath>

namespace breach {
using A=Act;
using Period=LocalTime::Period;
static float unit(float v){return std::clamp(v,0.f,1.f);}
static float chase(float v,float target,float amount){
    return v+std::clamp(target-v,-amount,amount);
}
Life::Life(uint32_t seed):state(seed?seed:1){
    dwell=random(.65f,1.65f);
    blinkIn=random(.45f,2);
    energy=random(.73f,.93f);
}
float Life::random(float lo,float hi){
    state^=state<<13;
    state^=state>>17;
    state^=state<<5;
    return lo+(hi-lo)*float(state>>8)/16777216.f;
}
const char* Life::name() const {
    static constexpr const char* hobbies[]={"idle","photo","cinema","sort","read","unbox","game","listen","stars"};
    if(act==A::Scene){
        static constexpr const char* scenes[]={"idle","glass","climb","push","tidy","stash","retrieve",
            "nap","rain","pillow","wait","welcome","brace","ceiling",
            "fish","water","fridge","sofa","curtain","paint","dress","secret","decor","knock",
            "spy","blush","show","explain","snow","sulk","loss","reunion"};
        return scenes[unsigned(home.scene)];
    }
    if(object())return hobbies[object()>>4];
    if(act==A::Desk)return studio.pieces[Studio::Desk]>>4==7?"vinyl":"computer";
    static constexpr const char* labels[]={"watch","roam","window","inspect","hunt",
        "nest","sleep","approach","purr","startle","flee","hide","hobby","desk","lamp","storage"};
    return labels[unsigned(act)];
}
const char* Life::mood() const {
    if(act==A::Purr || bliss>.42f)return "content";
    if(act==A::Startle || act==A::Flee || fear>.45f)return "afraid";
    if(act==A::Sleep || energy<.24f)return "sleepy";
    if(act==A::Hunt||object()>>4==6)return "playful";
    if(act==A::Inspect || act==A::Approach || curiosity>.67f)return "curious";
    return "calm";
}
const char *Life::response() const {
    static constexpr const char *names[]={"none","yawn","peek","listen","bounce","cuddle","busy"};
    return names[unsigned(reply)];
}
void Life::interact(){
    attention=45;
    home.time.greet=false;
    home.request=Scene::None;
}
void Life::answer(){
    if(reaction>0)return;
    rememberAction();
    if(home.play.sneaking){
        home.play.sneaking=false;perform(Scene::Nap);reply=Reply::Yawn;reaction=2;return;
    }
    if(scene(Scene::Spy)){home.play.shy=3;interact();begin(A::Watch,x,3);goalZ=.65f;reply=Reply::Busy;reaction=2;return;}
    if(act==A::Sleep||act==A::Nest){home.play.wake=25;++home.play.wakes;}
    if(home.play.wake && home.play.wakes && (home.play.wakes>=2||act==A::Approach)){
        home.play.wakes=0;interact();perform(Scene::Sulk);reply=Reply::Busy;reaction=2;return;
    }
    interact();
    if((act==A::Sleep||act==A::Nest) && home.time.restTime()){
        reaction=2.6f;reply=Reply::Listen;
        return begin(A::Approach,78,3);
    }
    float bond=memory.bond*.01f;
    bool wary=fear>.42f||act==A::Hide||act==A::Flee||act==A::Startle;
    bool tired=act==A::Sleep||act==A::Nest||energy<.24f;
    bool excited=act==A::Hunt || (energy>.55f && random(0,1)<.12f+.006f*memory.play);
    reaction=2.6f;
    if(wary || (memory.caution>25 && random(0,1)<memory.caution*.006f)){
        reply=Reply::Peek;
        begin(A::Hide,x,1.4f+random(0,.9f));
    }else if(tired && (bond<.40f || energy<.16f || random(0,1)>.75f)){
        reply=Reply::Yawn;
        if(act!=A::Sleep)begin(A::Watch,x,2.6f);
    }else if((playing()||usingDesk()) && random(0,1)>.16f+.53f*bond){
        reply=Reply::Busy;
    }else if(act==A::Purr || (bond>=.15f && random(0,1)<.21f+.65f*bond)){
        reply=Reply::Cuddle;
        begin(A::Purr,78,2.4f+bond);
        pace=37;
    }else if(excited){
        reply=Reply::Bounce;
        begin(A::Approach,80,2.4f);
    }else{
        reply=Reply::Listen;
        begin(A::Approach,x+(78-x)*(.24f+.74f*bond),random(2.1f,3.2f));
    }
}
void Life::begin(A next,float to,float pause){
    if(next!=A::Scene)home.scene=Scene::None;
    if(next!=A::Sleep)home.dream=Dream::None;
    home.dropped=home.done=false;
    if(next!=A::Watch)relight=false;
    if(next!=A::Sleep && next!=A::Nest)bedPull=home.wantNap=false;
    invited=chosen=false;
    slot=-1;
    previous=act;
    act=next;
    if(next!=A::Sleep)scheduledSleep=false;
    ++choices;
    target=std::clamp(to,27.f,128.f);
    // Z runs from the sill (-.42) to the back of the floor (1).
    goalZ=(next==A::Watch||next==A::Startle||next==A::Hide)?z:0;
    if(next==A::Window)goalZ=.96f;
    if(next==A::Flee)goalZ=.80f;
    if(next==A::Roam)goalZ=z>.3f?-.36f:.69f;
    if(next==A::Approach||next==A::Purr)goalZ=-.32f;
    age=arrived=0;
    dwell=pause;
    pace=random(15,23)+energy*8;
    if(act==A::Flee)pace=57;
    if(act==A::Hunt || act==A::Approach)pace=37+memory.play*.075f;
    if(act==A::Nest)pace=18;
    if(usingFurniture())pace=30;
    if(act==A::Startle){fear=1;speed=0;}
}
void Life::notice(Memory::Event e){
    memory.notice(e);
    if(e==Memory::Stroke && home.keeps.strokes<10)++home.keeps.strokes;
    remembered=1;
}
void Life::borrow(int index){
    begin(A::Hobby,71,home.time.known?random(18,36):random(8.6f,12.4f));
    slot=index;
    lastKind=object()>>4;
    dwell+=memory.likes[lastKind-1]*.024f;
    fresh=false;
}
int Life::chooseSlot(){
    // Weighted reservoir sampling: favour a different pastime on the next visit.
    int pick=-1;
    float sum=0;
    auto period=home.time.period();
    for(int i=0;i<4;i++){
        unsigned kind=unsigned(loot.shelf>>(i*8))>>4 & 15;
        if(!kind)break;
        float weight=(kind==4||kind==7)?2.6f-energy:(kind==6?1+2*energy:1);
        bool calm=kind==4||kind==7||kind==1||kind==8;
        if(home.time.restTime() && !calm)continue;
        if(period==Period::Evening||period==Period::Noon)weight*=calm?4.f:.35f;
        if(period==Period::Play && (kind==6||kind==5))weight*=2;
        if(period==Period::Focus && (kind==3||kind==4))weight*=3;
        weight*=1+memory.likes[kind-1]*.043f;
        if(kind==lastKind)weight*=.12f;
        sum+=weight;
        if(random(0,sum)<weight)pick=i;
    }
    return pick;
}
void Life::settle(float at){
    x=at; speed=0; down=false; taps=0; quiet=10;
    curiosity=.24f;
    begin(A::Watch,at,random(1,2));
}
void Life::use(A activity){
    if(activity==A::Desk){
        bool working=home.time.presence==Presence::Working;
        begin(activity,78,working?random(65,95):home.time.known?random(26,48):random(8.8f,12.2f));
        deskWait=dwell+random(25,45);
    }else if(activity==A::Storage){
        begin(activity,105,random(3.6f,5.2f));
        storageWait=26;
    }else if(activity==A::Lamp){
        begin(activity,46,1.65f);
    }
}
// Each gesture is measured from arrival, so a long walk never advances it.
float Life::pullTime() const {
    if(act==A::Lamp)return arrived;
    if(bedPull)return bedTime-1.02f;
    return 0;
}
float Life::rummage() const {
    return act==A::Storage?unit((std::min(arrived,dwell-arrived)-.32f)*2.2f):0;
}
void Life::decide(){
    const auto &time=home.time;
    auto period=time.period();
    // Finish physical sequences before selecting a new goal.
    if(act==A::Startle)return begin(A::Flee,x>73?34:121,.08f);
    if(act==A::Flee)return begin(A::Hide,x,random(1.2f,3)+memory.caution*.027f);
    if(act==A::Nest){
        scheduledSleep=time.restTime();
        begin(A::Sleep,x,time.known?random(48,76):random(7,13));
        return startDream();
    }
    if(act==A::Sleep){
        relight=time.dark() && studio.pieces[Studio::Lamp] && !lampOn;
        return begin(A::Watch,x,random(1,2));
    }
    if(scene(Scene::Brace)){return perform(Scene::Glass);}
    if(scene(Scene::Ceiling)&&home.flight>0)return perform(Scene::Ceiling);
    if(time.restTime()){
        if(!attention){
            if(time.late() && time.presence==Presence::Working && !home.reminder){
                home.reminder=1800;
                return perform(Scene::Pillow);
            }
            return begin(A::Nest,bedsideX,settleTime);
        }
        // The user woke us. Stay nearby without starting another energetic game.
        if(act!=A::Hobby && loot.shelf && !loot.toss){
            int i=chooseSlot();
            if(i>=0)return borrow(i);
        }
        if(act==A::Watch)return begin(A::Window,40,random(7,12));
        return begin(A::Watch,x,random(5,9));
    }
    if(relight && !lampOn && studio.pieces[Studio::Lamp])return use(A::Lamp);
    if(energy<.17f)return begin(A::Nest,bedsideX,settleTime);
    if(fresh && loot.shelf && !loot.toss && fear<.35f)return borrow(0);
    bool morning=period==Period::Morning,focus=period==Period::Focus;
    bool play=period==Period::Play,quietHours=period==Period::Noon||period==Period::Evening;
    if(morning && previous==A::Sleep)return begin(A::Window,40,random(9,16));
    if(home.play.calm){
        if(!deskWait && studio.pieces[Studio::Desk])return use(A::Desk);
        return begin(act==A::Window?A::Watch:A::Window,act==A::Window?x:48,random(12,26));
    }
    if(routine())return;
    if(morning && !choices)return begin(A::Window,40,random(9,16));
    if(time.known && act==A::Desk && random(0,1)<.65f)return begin(A::Window,40,random(7,14));
    if(act==A::Storage && loot.shelf && !loot.toss)return borrow(chooseSlot());
    bool desk=studio.pieces[Studio::Desk] && !deskWait && energy>.34f && fear<.25f;
    bool light=studio.pieces[Studio::Lamp] && !lampWait && fear<.3f && (!time.known||lampOn!=time.dark());
    bool storage=studio.pieces[Studio::Storage] && !storageWait && energy>.27f && fear<.3f;
    if(!choices && desk && energy>.7f && !quietHours)return use(A::Desk);
    if(time.known && light && energy>.28f)return use(A::Lamp);
    struct Option{A a;float w;};
    const Option options[]={
        {A::Watch,.45f+fear+memory.caution*.009f},
        {A::Roam,(.62f+energy*.4f)*(morning?2.f:1.f)},
        {A::Window,(.45f+trust*.34f)*(x<50?.15f:1.f)*(morning||quietHours?2.f:1.f)},
        {A::Inspect,curiosity*1.7f*(1-fear)*(x>110?.15f:1.f)*(1-memory.caution*.007f)},
        {A::Hunt,energy*(.7f+trust+memory.play*.022f)*(1-fear)*(play?2.4f:quietHours?.08f:1.f)},
        {A::Nest,energy<.29f?1.65f:0.f},
        {A::Desk,desk?(1.5f+energy+.012f*memory.play)*(focus?3.f:quietHours?.32f:1.f):0.f},
        {A::Lamp,light?(lampOn?.38f:1.65f):0.f},
        {A::Storage,storage?.5f+curiosity:0.f},
        {A::Hobby,loot.shelf && !loot.toss ? (1.6f+curiosity*2)*(1-fear)*(quietHours?1.65f:1.f):0.f}
    };
    float total=0;
    auto weight=[&](Option o){return o.a==act?0.f:o.w*(o.a==previous?.15f:1.f);};
    for(auto o:options)total+=weight(o);
    float n=random(0,total);
    for(auto o:options){
        n-=weight(o);
        if(n>=0)continue;
        switch(o.a){
        case A::Desk:case A::Lamp:case A::Storage:return use(o.a);
        case A::Hobby:return borrow(chooseSlot());
        case A::Window:return begin(o.a,40,time.known?random(7,16):random(2.1f,4.6f));
        case A::Inspect:return begin(o.a,123,time.known?random(4,8):random(1.7f,3.5f));
        case A::Hunt:return begin(o.a,x<77?random(90,116):random(48,67),random(1.2f,2.3f));
        case A::Nest:return begin(o.a,bedsideX,settleTime);
        case A::Roam:return begin(o.a,x<75?random(82,119):random(36,69),random(.65f,2.5f));
        default:return begin(A::Watch,x,random(1.1f,3.6f));
        }
    }
    begin(A::Watch,x,1);
}
void Life::step(float dt,Input input){
    dt=std::clamp(dt,0.f,.15f);
    clock+=dt;
    if(clock>=180)clock-=180; // Bound incidental background phases, never reset life.
    age+=dt;
    reaction=std::max(0.f,reaction-dt);
    if(!reaction)reply=Reply::None;
    remembered=std::max(0.f,remembered-dt*.78f);
    deskWait=std::max(0.f,deskWait-dt);
    storageWait=std::max(0.f,storageWait-dt);
    lampWait=std::max(0.f,lampWait-dt);
    learnWait=std::max(0.f,learnWait-dt);
    attention=std::max(0.f,attention-dt);
    quiet=std::min(quiet+dt,20.f);
    bool contact=input.x>=0||input.button;
    everyday(dt,contact);
    if(contact&&!down){
        auto &p=home.play;
        bool caught=p.sneaking;
        bool watching=scene(Scene::Spy);
        p.sneaking=false;
        if(act==A::Sleep||act==A::Nest){p.wake=25;++p.wakes;}
        bool knock=!input.button && input.furniture==Studio::None && input.y>=49 &&
            quiet<.48f && p.lastTap>=0 && std::abs(input.x-p.lastTap)<14;
        p.lastTap=input.button||input.furniture!=Studio::None||input.y<49?-1:input.x;
        interact();
        reaction=0;reply=Reply::None;
        ++presses;
        taps=quiet<.63f?taps+1:1;
        quiet=held=0;
        rubbed=false;
        if(caught)perform(Scene::Nap);
        else if(!input.button && p.wake && (p.wakes>=2||(p.wakes&&taps>=2))){p.wakes=0;perform(Scene::Sulk);}
        else if(watching){p.shy=3;begin(A::Watch,x,3);goalZ=.65f;}
        else if(knock && taps==2){perform(Scene::Knock);}
        else if(input.button||taps>=3){
            trust=unit(trust-.09f);
            if(!learnWait){notice(Memory::Scare);learnWait=5;}
            begin(A::Startle,x,random(.68f,1.05f));
        }else if(input.furniture==Studio::Desk && studio.pieces[Studio::Desk]){
            use(A::Desk);
        }else if(input.furniture==Studio::Lamp && studio.pieces[Studio::Lamp]){
            use(A::Lamp);
        }else if(input.furniture==Studio::Storage && (station()||studio.pieces[Studio::Storage])){
            const Scene uses[]={Scene::None,Scene::Fish,Scene::Fridge,Scene::Paint,Scene::Dress};
            if(station())perform(uses[station()]);else use(A::Storage);
        }else if(input.furniture==Studio::Bed && act!=A::Nest && act!=A::Sleep && !bedTime){
            begin(A::Nest,bedsideX,settleTime);
        }else if(input.y>=12 && input.y<=40 && input.x>=67 && input.x<135 &&
                 !loot.toss && ((loot.shelf>>(8*((input.x-67)/17)))&255)){
            borrow(rack((input.x-67)/17));
            chosen=true;
        }else{
            curiosity=unit(curiosity+.23f);
            fear=unit(fear-.12f);
            begin(A::Approach,float(input.x),random(1.3f,2.25f));
            goalZ=std::clamp(input.depth,-.42f,1.f);
            invited=true;
        }
    }
    down=contact;
    if(contact && !input.button && taps<3){
        held+=dt;
        if(held>.65f&&!rubbed){
            rubbed=true;
            trust=unit(trust+.16f);
            fear*=.25f;
            if(!learnWait){notice(Memory::Stroke);learnWait=4;}
            begin(A::Purr,x,2.3f+memory.bond*.018f);
        }
        if(rubbed&&act==A::Purr)arrived=0;
    }
    const bool sleeping=act==A::Sleep;
    if(sleeping && home.time.restTime())scheduledSleep=true;
    const bool running=act==A::Flee||act==A::Hunt;
    unsigned kind=playing()?object()>>4:0;
    float rate=sleeping?.084f:act==A::Purr?.028f:running?-.024f:-.011f;
    if(kind==7||kind==4)rate=.006f;
    if(kind==6)rate=-.018f;
    if(usingDesk())rate=studio.pieces[Studio::Desk]>>4==6?-.018f:-.004f;
    // Once local time is available, use hours for fatigue, minutes for naps.
    if(home.time.known)rate=sleeping?.017f:rate*.0038f;
    else if(rate<0)rate*=.24f;
    energy=unit(energy+dt*rate);
    fear=unit(fear-dt*(.10f+trust*.06f));
    curiosity=unit(curiosity+dt*((act==A::Inspect||act==A::Hunt)&&arrived>0?-.24f:.045f));
    trust=chase(trust,memory.trustBase(),dt*.001f);
    if(invited && !contact && quiet>.66f && arrived>.25f){
        invited=false;
        if(!learnWait){notice(Memory::Invite);learnWait=4;}
    }
    if(playing() && !home.dropped && playTime()>2){
        home.dropped=true;
        if(home.keeps.hidden!=object() && kind!=6)home.scatter(object());
    }
    if(chosen && playing() && playTime()>1){
        chosen=false;
        memory.enjoy(kind);
        remembered=1;
    }

    // Finish getting out before pursuing a new target, even on interrupted hops.
    float previousPull=pullTime();
    const bool leaving=(bedTime>0 && !sleeping && act!=A::Nest) || (seat>0 && act!=A::Desk);
    if(leaving)bedTime=std::max(0.f,bedTime-dt*2.75f);
    float dz=leaving?0:goalZ-z;
    float zPace=running?1.35f:act==A::Approach?1.f:.69f;
    zSpeed=chase(zSpeed,std::copysign(std::min(zPace,sqrtf(6*fabsf(dz))),dz),dt*3.5f);
    float travel=zSpeed*dt;
    if(fabsf(dz)<.002f || (dz*travel>=0&&fabsf(travel)>=fabsf(dz))){
        travel=dz;zSpeed=0;
    }
    z=std::clamp(z+travel,-.42f,1.f);
    float dx=leaving?0:target-x;
    bool local=fabsf(dx)<.15f;
    float look=dx<0?-1.f:1.f;
    if(local){
        if(atGlass())look=0;
        else if(scene(Scene::Push))look=home.push<.5f?-1:1;
        else if(scene(Scene::Brace)||scene(Scene::Tidy))look=1;
        else if(scene(Scene::Hide)||scene(Scene::Reveal))look=-1;
        else if(act==A::Nest||act==A::Sleep)look=bedTime<.82f?-1.f:.65f;
        else if(act==A::Window||act==A::Lamp)look=-1;
        else if(act==A::Desk||act==A::Storage)look=1;
        else if(act==A::Inspect || act==A::Hobby)look=1;
        else if(act==A::Watch||act==A::Purr||act==A::Hide)look=0;
        else look=gaze;
    }
    gaze=chase(gaze,look,dt*6);
    float desired=local?0:std::copysign(std::min(pace,sqrtf(250*fabsf(dx))),dx);
    speed=chase(speed,desired,dt*150);
    float move=speed*dt;
    if(local || (dx*move>=0 && fabsf(move)>=fabsf(dx))){
        move=dx;
        speed=0;
        if(!leaving && fabsf(z-goalZ)<.002f){
            z=goalZ;
            zSpeed=0;
            arrived+=dt;
        }
    }
    x=std::clamp(x+move,27.f,128.f);
    stride=fmodf(stride+std::hypot(move,travel*27.f)*.41f,6.2831853f);

    if((act==A::Nest && arrived>0) || sleeping){
        if(!bedTime)bedPull=lampOn && studio.pieces[Studio::Lamp];
        bedTime=std::min(tuckedTime,bedTime+dt);
    }
    if(previousPull<.82f && pullTime()>=.82f && studio.pieces[Studio::Lamp]){
        lampOn=!lampOn;
        ++switches;
        lampWait=home.time.known?300:(lampOn?35:16);
    }
    lampLevel=chase(lampLevel,lampOn?1.f:0.f,dt*3.4f);
    bool sitting=act==A::Desk && arrived>0 && dwell-arrived>.65f;
    seat=chase(seat,sitting?1.f:0.f,dt*(sitting?1.35f:1.9f));
    if(seat>0)home.stool=chase(home.stool,0,dt*2);
    bool study=act==A::Window||act==A::Inspect||act==A::Approach;
    float tilt=study&&arrived>0?1.f:0.f;
    if(act==A::Lamp)tilt=unit(1-std::abs(arrived-.82f)*1.65f);
    if(act==A::Storage)tilt=rummage()*.8f;
    if(act==A::Hobby && arrived>0)tilt=kind==4?.1f:kind==7?0:.64f;
    lean=chase(lean,tilt,dt*2.9f);
    nap=chase(nap,sleeping?1.f:act==A::Hide?.58f:0.f,dt*(sleeping?1.35f:4));
    bliss=chase(bliss,act==A::Purr && (reply!=Reply::Cuddle||arrived>0)?1.f:kind==7?.69f:0.f,dt*2.5f);
    lag+=(alarm-lag)*unit(dt*7);
    alarm=chase(alarm,act==A::Startle?1.f:0.f,dt*(act==A::Startle?6:3));
    float phase=unit((arrived-.18f)/.64f);
    jump=act==A::Hunt?4*phase*(1-phase):0;
    if(reply==Reply::Bounce){
        float p=unit((2.6f-reaction)/.60f);
        jump=4*p*(1-p);
    }
    if(reply==Reply::Yawn && sleeping && reaction>1.1f)nap=std::min(nap,.62f);
    if(reply==Reply::Listen && arrived>0)gaze=chase(gaze,0,dt*12);
    breath=fmodf(breath+dt*(2.1f+fear*2.9f+bliss*2-nap),6.2831853f);
    blinkIn-=dt;
    if(blinkIn<=0){blink=.16f;blinkIn=random(1.2f,5.6f);}
    blink=std::max(0.f,blink-dt);
    if(scene(Scene::Blush))bliss=std::min(.67f,bliss+dt*5);
    if(scene(Scene::Sofa)&&arrived>0)nap=chase(nap,.48f,dt*6);
    if(home.play.shy)gaze=-1;
    if(scheduledSleep){
        // Use the wall clock so midnight, resyncs and a long night cannot drift.
        if(!home.time.restTime())decide();
    }else if(arrived>=dwell){
        if(act==A::Inspect&&random(0,1)<(home.time.known?.04f:.25f+.22f*(1-trust)))begin(A::Startle,x,.83f);
        else decide();
    }
}
}

namespace breach {
using S=Scene;
#include "habits.inc"
unsigned Life::favourite()const{
    unsigned kind=memory.favourite();
    unsigned best=0,score=0;
    for(int i=0;i<4;i++){
        unsigned code=(loot.shelf>>(8*i))&255;
        if(!Keepsakes::valid(code))continue;
        unsigned weight=memory.likes[(code>>4)-1]*2+studio.likes[code&7]+(code>>4==kind?40:0)+1;
        if(weight>score){best=code;score=weight;}
    }
    return best;
}
void Life::startDream(){
    auto &h=home;
    ++h.asleep;
    Dream choices[4];
    if(h.play.saved.latest)choices[0]=Dream::Treasure;
    int n=h.play.saved.latest?1:0;
    if(h.keeps.chased)choices[n++]=Dream::Cursor;
    if(h.keeps.photo)choices[n++]=Dream::Picture;
    if(h.keeps.strokes>=2||memory.bond>=12)choices[n++]=Dream::Petting;
    if(!n)choices[n++]=Dream::Picture;
    bool fright=!scheduledSleep && !h.wantNap && h.asleep>1 && random(0,1)<.08f+.002f*memory.caution;
    home.dream=fright?Dream::Fright:choices[int(random(0,float(n)))%n];
    h.wantNap=false;
}
void Life::perform(Scene action){
    auto &h=home;
    float dest=79,seconds=5,depth=0;
    switch(action){
    case S::Fish:case S::Fridge:case S::Paint:case S::Dress:
        dest=108;seconds=action==S::Paint?10:7;break;
    case S::Water:case S::Curtain:case S::Snow:dest=66;depth=.52f;seconds=6;break;
    case S::Secret:dest=85;seconds=5;break;
    case S::Decor:h.push=h.stool>.5f?1:0;dest=78;seconds=5;break;
    case S::Sofa:h.play.gaming=stage()>0 && random(0,1)<.48f;dest=98;depth=.10f;seconds=14;break;
    case S::Knock:case S::Spy:case S::Reunion:depth=-.42f;seconds=action==S::Spy?12:5;break;
    case S::Blush:depth=-.25f;seconds=4;break;
    case S::Show:h.play.shown=favourite();seconds=6;break;
    case S::Explain:seconds=5;break;
    case S::Loss:dest=x;seconds=4;break;
    case S::Sulk:dest=45;seconds=7;break;
    case S::Push:
        if(!studio.pieces[Studio::Desk])return;
        h.push=h.stool>.5f?1:0;
        dest=h.push?60:118;seconds=3.5f;break;
    case S::Tidy:
        if(!h.clutter()){if(favourite())h.scatter(favourite());else return;}
        dest=80;seconds=3.7f;break;
    case S::Hide:
        if(!favourite()||h.keeps.hidden)return;
        dest=65;seconds=3;break;
    case S::Reveal:
        if(!h.keeps.hidden)return;
        dest=65;seconds=3.2f;break;
    case S::Nap:h.wantNap=true;return begin(A::Nest,bedsideX,settleTime);
    case S::Rain:return begin(A::Window,40,random(3,6));
    case S::Ceiling:dest=x;seconds=1;break;
    case S::Brace:dest=studio.pieces[Studio::Desk]?78:55;seconds=1.7f;break;
    case S::Welcome:seconds=3.5f;depth=-.42f;break;
    case S::Wait:seconds=8;depth=-.42f;break;
    case S::Pillow:dest=68;seconds=5;depth=-.42f;break;
    case S::Climb:dest=125;seconds=4.6f;depth=-.42f;break;
    case S::Glass:seconds=6;depth=-.42f;break;
    default:return;
    }
    begin(A::Scene,dest,seconds);
    h.scene=action;goalZ=depth;
    pace=action==S::Brace?53:action==S::Welcome?47:30;
    h.cooldown=h.time.known?random(52,95):random(24,42);
}
bool Life::routine(){
    auto &h=home;
    if(leisure())return true;
    if(h.time.presence==Presence::Away && !h.company && !attention){
        h.company=300;perform(S::Wait);return true;
    }
    if(h.time.presence==Presence::Working){
        if(!h.company && !deskWait && energy>.33f && studio.pieces[Studio::Desk]){
            h.company=260;use(A::Desk);return true;
        }
    }
    if(h.cooldown||fear>.3f||act==A::Scene)return false;
    if(h.keeps.hidden && ((h.time.known && h.keeps.hiddenDay && h.time.day>=h.keeps.hiddenDay+2)
       ||h.stored>=172800)){
        perform(h.objects[1].code&&h.objects[2].code&&h.objects[3].code?S::Tidy:S::Reveal);
        return true;
    }
    if(h.clutter() && (h.objects[2].code||random(0,1)<.48f)){perform(S::Tidy);return true;}
    if((h.time.rain()||h.time.sky()==LocalTime::Snow)&&act!=A::Window&&random(0,1)<.44f){perform(S::Rain);h.cooldown=30;return true;}
    float u=random(0,1);
    if(u<.16f && favourite()&&!h.keeps.hidden && h.time.known)perform(S::Hide);
    else if(u<.43f && studio.pieces[Studio::Desk])perform(S::Push);
    else perform(u<.63f?S::Climb:S::Glass);
    return true;
}
void Life::everyday(float dt,bool touched){
    auto &h=home;
    auto &g=h.gesture;
    bool computer=studio.pieces[Studio::Desk]>>4==6;
    h.tick(dt,computer);
    habits(dt,touched);
    if(touched||down||attention||act==A::Nest||act==A::Sleep||h.time.restTime())
        h.time.greet=false;
    if(unsigned fav=favourite()){
        if(!h.keeps.motif || memory.favourite()==fav>>4 || studio.likes[fav&7]>studio.likes[h.keeps.motif&7])
            h.keeps.motif=fav;
    }
    if(h.keeps.hidden && !h.keeps.hiddenDay && h.time.known)h.keeps.hiddenDay=h.time.day;
    h.glass=chase(h.glass,atGlass()&&arrived>0&&dwell-arrived>.45f?1.f:0.f,dt*2.6f);
    // User input wins over a queued visit. The accelerometer never trains trust.
    if(!touched && !down){
        if(g.inverted && !scene(S::Ceiling)){
            perform(S::Ceiling);
        }else if(!g.inverted && !h.flight && scene(S::Ceiling)){
            perform(S::Brace);
        }else if(!h.flight && !g.inverted){
            if(h.request!=S::None){
                auto request=h.request;interact();perform(request);
            }else if(!scheduledSleep && !h.braceWait && (g.shock || (seat>.85f && g.tilt>.6f))){
                h.braceWait=14;perform(S::Brace);
            }else if(g.rocked && act!=A::Sleep && act!=A::Nest){
                perform(S::Nap);
            }else if(h.time.greet){
                h.time.greet=false;h.company=0;perform(S::Welcome);
            }else if(act==A::Sleep && h.dream==Dream::Fright && arrived>4.7f){
                h.nightmare=2.8f;energy=std::max(energy,.36f);
                if(studio.pieces[Studio::Lamp]&&!lampOn)use(A::Lamp);
                else begin(A::Watch,x,2.5f);
            }
        }
    }
    g.shock=0;g.rocked=false;
    if(act!=A::Scene||!arrived)return;
    if(scene(S::Push)){
        float start=h.push?60:118;
        float u=unit((arrived-.4f)/2.6f);
        float y=u*u*(3-2*u);
        h.stool=h.push?1-y:y;
        target=start+(h.push?26:-26)*y;
        // Keep the action clock advancing while pushing along the floor.
        float change=target-x;
        x=target;stride=fmodf(stride+fabsf(change)*.5f,6.2831853f);
    }
    if(!h.done && arrived>2.35f){
        h.done=true;
        if(scene(S::Tidy)){
            for(auto &p:h.objects)if(!p.desk)p={};
        }else if(scene(S::Hide)){
            h.keeps.hidden=favourite();h.keeps.hiddenDay=h.time.known?h.time.day:0;h.stored=0;
        }else if(scene(S::Reveal)){
            if(h.scatter(h.keeps.hidden)){h.keeps.hidden=0;h.keeps.hiddenDay=0;}
        }
    }
}
}
