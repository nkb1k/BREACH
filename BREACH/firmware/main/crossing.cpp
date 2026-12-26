#include "crossing.h"
#include <algorithm>
#include <cmath>

namespace breach {
void Crossing::receive(unsigned client,unsigned id,char cmd){
    if(!client || (client!=peer && (linked() || phase!='H')))return;
    if(cmd=='U'){
        if(client==peer && linked() && id==trip)modern=true;
        return;
    }
    // An extension is scoped to a live trip. It never replaces USB heartbeats.
    if(cmd=='L'){
        if(client==peer && linked() && id==trip && phase=='M' && !locked)extended=true;
        return;
    }
    if(cmd!='P' && cmd!='A' && cmd!='G' && cmd!='R' && cmd!='D')return;
    if(client!=peer || !linked()){
        if(cmd!='P' && cmd!='A')return;
        modern=false;peer=client;
        wait=4;
    }
    quiet=0;
    if(cmd=='P'||cmd=='A')automatic=cmd=='A';
    if(id!=trip)return;
    if(cmd=='G'&&phase=='H')requested=true;
    if(cmd=='R'&&phase=='M')change('C');
    if(cmd=='D'&&away())change('I');
}
void Crossing::gift(Life &s,unsigned client,unsigned id,char cmd,unsigned value){
    if(!linked() || client!=peer || id!=trip)return;
    if(cmd=='W'){s.home.time.observe(value);return;}
    if(cmd=='E'){s.home.time.receive(value);return;}
    if(cmd=='V' && !locked && phase=='H' && value>0 && value<=unsigned(Scene::Pillow)){
        s.home.request=Scene(value);return;
    }
    if(modern&&!locked && cmd=='V' && phase=='H'){
        if(value>=unsigned(Scene::Fish)&&value<=unsigned(Scene::Reunion)){
            if(value==unsigned(Scene::Explain))s.rememberAction();
            s.home.request=Scene(value);
        }else if(value>=40 && value<=42)play(s,Trip(value-39));
        return;
    }
    if(cmd=='K'&&modern&&phase=='M'&&!locked&&!(learned&8)&&value<=1){
        auto &bias=s.home.play.saved.corner;
        bias=std::clamp(int(bias)+(value?1:-1),0,8);learned|=8;
    }
    if(cmd=='T' && away() && !swatch && Studio::swatch(value))swatch=value;
    if(cmd=='B' && phase=='M' && value>0 && value<=7){
        for(auto e:{Memory::Chase,Memory::Nuzzle,Memory::Scare})
            if((value&e) && !(learned&e))s.memory.notice(e);
        if(value&Memory::Chase)s.home.keeps.chased=1;
        learned|=value;
    }
    if(cmd=='S' && phase=='H' && !s.loot.shelf && value && Keepsakes::validShelf(value)){
        s.loot.shelf=value;
        s.studio.restore(value);
        if(!locked && !s.home.time.restTime() && !pressed && s.act!=Act::Sleep && s.act!=Act::Nest && s.energy>.28f && s.fear<.3f)
            s.borrow(s.chooseSlot());
    }
    if(cmd=='D' && away() && !locked && modern && value==0x2702 && s.home.play.trip==Trip::Parcel){
        s.home.play.delivered=true;
        receive(client,id,'D');return;
    }
    if(cmd=='D' && away() && s.home.play.trip==Trip::Plain && Keepsakes::valid(value)){
        s.loot.carry=value;
        receive(client,id,'D');
    }
}
bool Crossing::play(Life &s,Trip mode){
    if(locked||phase!='H')return false;
    if(mode==Trip::Ball){s.home.play.rise=116;s.home.play.velocity=130;}
    if(!linked()||!modern)return false;
    next=mode;requested=true;return true;
}
void Crossing::speak(Life &s,Command c){
    if(locked||c<Command::Doing)return;
    if(phase!='H'){
        if(phase=='M')change('C');
        deferred=c;return;
    }
    auto &p=s.home.play;
    s.interact();
    switch(c){
    case Command::Doing:s.perform(Scene::Explain);break;
    case Command::Come:s.perform(Scene::Glass);break;
    case Command::Visit:
        if(linked())requested=true;else s.perform(Scene::Climb);
        break;
    case Command::Return:requested=false;next=Trip::Plain;s.perform(Scene::Welcome);break;
    case Command::Bed:s.perform(Scene::Nap);break;
    case Command::Cute:s.perform(Scene::Blush);break;
    case Command::Show:s.perform(Scene::Show);break;
    case Command::Welcome:p.calm=0;s.perform(Scene::Reunion);break;
    case Command::Work:p.calm=1800;s.begin(Act::Watch,s.x,8);break;
    case Command::Fetch:play(s,Trip::Ball);break;
    default:break;
    }
}
void Crossing::tick(Life& s,float dt,Input in){
    dt=std::clamp(dt,0.f,.15f);
    quiet=std::min(quiet+dt,10.f);
    s.loot.toss=std::max(0.f,s.loot.toss-dt*.87f);
    bool contact=in.button||in.x>=0, tap=contact&&!pressed;
    pressed=contact;
    auto &p=s.home.play;
    if(locked){deferred=Command::None;next=Trip::Plain;requested=false;called=false;}
    if(called && phase=='M')change('C');
    if(phase=='H'){
        if(locked){s.home.request=Scene::None;}
        if(deferred!=Command::None){auto c=deferred;deferred=Command::None;called=false;speak(s,c);}
        if(!requested && !locked && linked() && modern && automatic && !p.calm && !s.attention &&
           !s.home.time.restTime() && s.home.time.presence==Presence::Active && wait<=0 &&
           s.act==Act::Watch && !s.bedTime && !s.reaction && !contact && !called && s.energy>.5f){
            float r=s.random(0,1);
            if(r<.09f)next=Trip::Sketch;
            else if(r<.13f&&s.stage()>=2)next=Trip::Parcel;
        }
        if(called && !contact && !s.loot.toss){
            called=false;s.answer();
        }
        if(s.home.time.restTime())wait=std::max(wait,30.f);
        else if(linked() && automatic)wait=std::max(0.f,wait-dt);
        bool ready=!p.calm && !s.home.time.restTime() && s.home.time.presence!=Presence::Away &&
            !s.attention && !s.home.time.greet && s.home.request==Scene::None &&
            s.act!=Act::Scene && !s.home.flight && !s.usingFurniture() && !s.seat && !called && s.reaction==0 && s.energy>.27f && s.fear<.36f && !s.bedTime && s.nap<.1f && s.bliss<.1f &&
            s.act!=Act::Sleep && s.act!=Act::Nest && s.act!=Act::Hunt && s.act!=Act::Hobby;
        if(locked || !linked() || !(requested || (tap&&in.x>=140) ||
                (automatic && !contact && ready && wait<=0))){
            requested=false;next=Trip::Plain;
            s.step(dt,in);
            return;
        }
        if(requested||tap)s.interact();
        if(s.bedTime>0 || s.seat>0){
            // A requested desktop visit waits for the paws to reach the floor.
            requested=true;
            if(s.act==Act::Nest||s.act==Act::Sleep||s.act==Act::Desk)s.begin(Act::Watch,s.x,1);
            s.step(dt,{});
            return;
        }
        requested=false;
        p.trip=next;next=Trip::Plain;p.jam=p.pull=0;p.delivered=false;
        if(p.trip==Trip::Ball){p.rise=125;p.velocity=155;}
        s.fresh=false;
        s.slot=-1;
        learned=swatch=0;extended=false;
        s.remembered=0;
        s.reaction=0;s.reply=Reply::None;
        homeX=s.x;
        ++trip;
        change('O');
    }
    if(p.trip==Trip::Parcel && phase=='I' && !p.delivered)p.trip=Trip::Plain;
    if(p.trip==Trip::Ball && phase=='O'){p.roll(dt,0);p.velocity=158;}
    s.home.tick(dt,s.studio.pieces[Studio::Desk]>>4==6);
    s.home.scene=Scene::None;s.home.dream=Dream::None;s.home.glass=0;
    s.home.gesture.shock=0;s.home.gesture.rocked=false;
    age+=dt;
    if(away() && tap && phase=='M')change('C');
    if(phase=='O'&&(!linked()||locked)){
        if(s.x<128){
            change('H');p.trip=Trip::Plain;
            opening=0;
            s.settle(s.x);
            return;
        }
        change('I');
    }
    if(away()&&(locked||!linked()||age>(extended&&phase=='M'?210:45)))change('I');
    s.clock=std::fmod(s.clock+dt,180.f);
    s.breath=std::fmod(s.breath+dt*2.4f,6.283185f);
    s.act=Act::Roam;
    s.bliss=s.nap=s.lean=s.alarm=s.lag=s.jump=s.blink=0;
    const float prev=s.x;
    s.goalZ=0;
    s.z-=std::clamp(s.z,-dt*1.4f,dt*1.4f);
    s.zSpeed=0;
    if(phase=='O'){
        s.gaze=1;
        s.x=std::min(191.f,homeX+age*46);
        opening=std::clamp((s.x-106)/33,0.f,1.f);
        if(s.x>=191)change('M');
    }else if(away()){
        opening=.22f;
        s.energy=std::max(.1f,s.energy-(s.home.time.known?.00015f:.004f)*dt);
    }else{
        opening=std::min(1.f,opening+dt*4);
        s.gaze=-1;
        if(p.trip==Trip::Parcel && s.x<=151 && p.jam<5 && linked() && !locked){
            p.jam+=dt;
            if(contact&&in.x>=96)p.pull+=dt*3;
            if(p.pull>=1)p.jam=5;
        }else s.x=std::max(110.f,s.x-dt*49);
        opening=std::min(opening,std::clamp((s.x-110)/28,0.f,1.f));
        if(s.x<=110){
            change('H');
            s.settle(110);
            if(p.trip==Trip::Ball){p.ball=127;p.velocity=-145;p.rise=125;}
            if(p.trip==Trip::Parcel&&p.delivered&&!locked){p.saved.station=(p.saved.station+1)%5;p.cover=0;}
            p.trip=Trip::Plain;p.jam=p.pull=0;
            if(learned)s.remembered=1;
            s.fresh=s.loot.carry!=0;
            if(s.fresh)s.dwell=1.65f;
            if(s.fresh){
                p.saved.latest=s.loot.carry;
                s.studio.furnish(s.loot.carry);
                s.home.keeps.remember(s.loot.carry);
            }
            if(swatch)s.studio.notice(swatch);
            swatch=0;
            s.loot.deposit();
            wait=s.random(46,92);
            return;
        }
    }
    s.speed=dt>0?(s.x-prev)/dt:0;
    s.stride=std::fmod(s.stride+std::fabs(s.x-prev)*.41f,6.283185f);
}
}
