#pragma once
#include "keepsake.h"
#include "habits.h"
#include <cmath>
#include <algorithm>

namespace breach {
enum class Scene : uint8_t {
    None, Glass, Climb, Push, Tidy, Hide, Reveal, Nap, Rain, Pillow, Wait, Welcome, Brace, Ceiling,
    Fish, Water, Fridge, Sofa, Curtain, Paint, Dress, Secret, Decor, Knock, Spy, Blush,
    Show, Explain, Snow, Sulk, Loss, Reunion
};
enum class Dream : uint8_t { None, Cursor, Picture, Petting, Fright, Treasure };
enum class Presence : uint8_t { Private, Active, Away, Working };
struct Keeps {
    uint16_t hiddenDay=0;
    uint8_t hidden=0, motif=0, photo=0, chased=0, strokes=0, version=1;
    bool valid()const{
        return version==1 && (!hidden||Keepsakes::valid(hidden)) && (!motif||Keepsakes::valid(motif))
            && (!photo||photo>>4==1) && chased<=1 && strokes<=10;
    }
    void remember(unsigned code){if(code>>4==1)photo=code;}
};
struct LocalTime {
    int minute=0;
    uint16_t day=0;
    float seconds=0,expires=0;
    unsigned weather=0;
    // W carries no location. Validity counts down even when USB drops.
    float remaining=0;
    unsigned observed=0;
    bool daytime=false;
    enum Sky:unsigned {Clear,Cloud,Overcast,Fog,Rain,Snow,Storm};
    static unsigned condition(unsigned wmo){
        if(wmo<=1)return Clear;
        if(wmo==2)return Cloud;
        if(wmo==3)return Overcast;
        if(wmo==45||wmo==48)return Fog;
        if((wmo>=71&&wmo<=77)||wmo==85||wmo==86)return Snow;
        if((wmo>=51&&wmo<=67)||(wmo>=80&&wmo<=82))return Rain;
        if(wmo==95||wmo==96||wmo==99)return Storm;
        return 255;
    }
    static unsigned pack(unsigned code,bool day,unsigned ttl){
        return (ttl<<9)|(unsigned(day)<<8)|code;
    }
    void observe(unsigned w){
        if(!w){remaining=0;return;}
        auto skyCode=condition(w&255);
        unsigned ttl=w>>9;
        if(!ttl||ttl>3600||skyCode>Storm)return;
        observed=skyCode;daytime=w&256;remaining=float(ttl);
    }
    bool live()const{return !weather&&remaining>0;}
    unsigned sky()const{return weather==2?Rain:live()?observed:Clear;}
    bool dark()const{return live()?!daytime:!sun();}
    Presence presence=Presence::Private;
    bool known=false,greet=false;
    // E: local minute (11), calendar day (16), weather (2), presence (2).
    void receive(unsigned packet){
        if((packet>>31)||(packet&2047)>=1440||((packet>>27)&3)>2)return;
        unsigned date=(packet>>11)&65535;
        if(!date)return;
        auto next=Presence((packet>>29)&3);
        if(presence==Presence::Away && next!=Presence::Away && next!=Presence::Private)greet=true;
        if(next==Presence::Private||next==Presence::Away)greet=false;
        if(!known||minute!=int(packet&2047))seconds=0;
        minute=packet&2047;
        day=date;weather=(packet>>27)&3;presence=next;known=true;expires=35;
    }
    void tick(float dt){
        if((seconds+=dt)>=60){seconds-=60;if(++minute==1440){minute=0;if(known)++day;}}
        remaining=std::max(0.f,remaining-dt);
        expires=std::max(0.f,expires-dt);
        if(!expires){presence=Presence::Private;greet=false;}
    }
    enum class Period { Free, Morning, Focus, Noon, Play, Evening, Night };
    Period period()const{
        if(!known)return Period::Free;
        if(minute<7*60||minute>=23*60)return Period::Night;
        if(minute<9*60)return Period::Morning;
        if(minute<12*60)return Period::Focus;
        if(minute<14*60)return Period::Noon;
        if(minute<18*60)return Period::Play;
        return Period::Evening;
    }
    bool late()const{return period()==Period::Night;}
    bool lunchBreak()const{return known && minute>=750 && minute<755;}
    bool restTime()const{return late()||lunchBreak();}
    bool rain()const{return sky()==Rain||sky()==Storm;}
    float sun()const{
        float light=known?std::clamp(std::min(minute-320,1180-minute)/110.f,0.f,1.f):0;
        return live()?(daytime?std::max(.24f,light):0):light;
    }
    float amber()const{return !known?0:std::max(0.f,1-std::abs(minute-1080)/105.f);}
};
// Gestures are accumulated at the sensor rate; the LCD can sample more slowly.
struct Gesture {
    float lean=0,tilt=0,shock=0,flip=0,period=0,quiet=0,reverse=0;
    int sign=0,swings=0;
    bool inverted=false,rocked=false;
    void sample(float x,float up,float angular,float deviation,float dt){
        dt=std::clamp(dt,0.f,.08f);
        lean+=(std::clamp(x,-1.f,1.f)-lean)*std::min(1.f,dt*8);
        tilt=std::clamp((std::abs(lean)-.08f)*2.5f,0.f,1.f);
        if(up<-.66f)reverse=std::min(.25f,reverse+dt);
        else if(up>-.32f)reverse=std::max(0.f,reverse-2*dt);
        if(reverse>=.16f)inverted=true;
        if(!reverse)inverted=false;
        period+=dt;quiet=std::max(0.f,quiet-dt);
        if(deviation>.43f||angular>162){
            if(!quiet){shock=1;quiet=1.3f;}
            if(angular>245||deviation>.8f)flip=1;
            swings=0;rocked=false;
        }
        int side=lean>.114f?1:lean<-.114f?-1:0;
        if(period>1.35f){swings=0;sign=0;}
        if(side && side!=sign){
            if(sign && period>.23f && period<1.35f && !quiet && !inverted)++swings;
            else swings=0;
            sign=side;period=0;
            if(swings>=5){rocked=true;swings=0;quiet=3;}
        }
    }
};
struct Piece {
    float x=0,d=0,h=0,vx=0,vy=0;
    unsigned code=0;
    bool desk=false;
    void move(float dt,float slope,bool toss,bool ceiling){
        if(!code)return;
        if(toss){vx+=slope<0?-67:67;vy=65;desk=false;}
        float dx=std::abs(slope)>.13f?-slope*185:0;
        vx=std::clamp(vx+(dx-vx*(h>.1f&&!desk?.9f:4.8f))*dt,-95.f,95.f);
        x+=vx*dt;
        if(desk&&(x<88||x>119||ceiling))desk=false;
        if(x<16||x>144){x=std::clamp(x,16.f,144.f);vx*=-.38f;}
        if(desk)return;
        d+=std::clamp(99-d,-dt*29,dt*29);
        vy+=dt*(ceiling?235:-235);
        h+=dt*vy;
        if(h<0||h>80){h=std::clamp(h,0.f,80.f);vy=std::abs(vy)>24?-vy*.32f:0;}
    }
};
struct Home {
    LocalTime time;
    Keeps keeps;
    Playroom play;
    Gesture gesture;
    Scene scene=Scene::None,request=Scene::None;
    Dream dream=Dream::None;
    Piece objects[4]{};
    float cooldown=18,company=0,reminder=0,braceWait=0,flight=0,velocity=0,
          stored=0,push=0,stool=0,glass=0,nightmare=0;
    bool dropped=false,done=false,wantNap=false;
    unsigned asleep=0;
    bool clutter()const{
        for(auto &p:objects)if(p.code&&!p.desk)return true;
        return false;
    }
    bool scatter(unsigned code){
        if(!Keepsakes::valid(code))return false;
        for(int i=1;i<4;i++)if(!objects[i].code){
            objects[i]={78.f+i*7,96.f,9.f,(i-2)*24.f,23,code,false};
            return true;
        }
        return false;
    }
    void tick(float dt,bool computer){
        time.tick(dt);
        auto decay=[&](float &v){v=std::max(0.f,v-dt);};
        decay(cooldown);decay(company);decay(reminder);decay(braceWait);decay(nightmare);
        // Room time and objects keep moving during a manual desktop visit.
        decay(play.calm);
        if(play.trip!=Trip::Ball)play.roll(dt,gesture.lean);
        if(keeps.hidden)stored+=dt;
        if(computer && !objects[0].code)objects[0]={116,86,16,0,0,1,true};
        if(!computer&&objects[0].desk)objects[0]={};
        if(gesture.flip && !objects[1].code)scatter(keeps.motif);
        int steps=std::max(1,int(std::ceil(dt/.02f)));
        for(int j=0;j<steps;j++){
            for(auto &p:objects)p.move(dt/steps,gesture.lean,j==0&&gesture.flip,gesture.inverted);
            velocity+=(gesture.inverted?4.6f:-5.8f)*dt/steps;
            flight+=velocity*dt/steps;
            if(flight<=0||flight>=1){flight=std::clamp(flight,0.f,1.f);velocity=0;}
        }
        gesture.flip=0;
    }
};
}
