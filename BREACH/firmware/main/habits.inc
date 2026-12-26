// Scene actions share the existing walk, interrupted seating and sleep sequences.
unsigned Life::station()const{
    if(scene(S::Fish))return 1;
    if(scene(S::Fridge))return 2;
    if(scene(S::Paint))return 3;
    if(scene(S::Dress))return 4;
    if(act==A::Storage)return 0;
    return home.play.saved.station;
}
void Life::rememberAction(){
    auto &p=home.play;
    p.shown=object();
    if(!p.shown){
        if(usingDesk())p.shown=studio.pieces[Studio::Desk];
        else if(act==A::Sleep||act==A::Nest)p.shown=0x44;
        else if(scene(S::Fish))p.shown=0x83;
        else if(scene(S::Paint))p.shown=0x10+studio.hue;
        else if(scene(S::Fridge))p.shown=0x55;
    }
    p.snap=int(act);
}
bool Life::leisure(){
    auto &h=home;auto &p=h.play;auto &a=p.saved;
    if(!h.time.known||p.next>0||attention||h.flight||fear>.32f||act==A::Scene)return false;
    p.next=random(70,155);
    if(h.time.presence==Presence::Away){
        perform(random(0,1)<.65f?S::Decor:S::Secret);return true;
    }
    if(h.time.presence==Presence::Working && random(0,1)<.55f){
        perform(S::Spy);return true;
    }
    if(h.time.sky()==LocalTime::Snow && random(0,1)<.55f){perform(S::Snow);return true;}
    if(a.watered!=h.time.day && a.growth<6){perform(S::Water);return true;}
    if(a.painted!=h.time.day && studio.hue && stage()>=1){perform(S::Paint);return true;}
    if(a.skies[h.time.sky()]>=6 && random(0,1)<.38f){perform(S::Rain);return true;}
    const S options[]={S::Fish,S::Water,S::Fridge,S::Sofa,S::Paint,S::Dress,S::Spy,S::Secret,S::Decor};
    int n=stage()>=2?9:stage()?8:6;
    perform(options[std::min(n-1,int(random(0,n)))]);return true;
}
void Life::habits(float dt,bool touched){
    auto &h=home;auto &p=h.play;auto &a=p.saved;auto &tm=h.time;
    auto decay=[&](float &v){v=std::max(0.f,v-dt);};
    decay(p.next);decay(p.wake);decay(p.storm);decay(p.shy);
    decay(p.favoriteWait);decay(p.cover);
    if(!p.wake)p.wakes=0;
    if(tm.known){
        if(!p.known||p.seen!=tm.dark()){
            p.seen=tm.dark();p.known=true;p.curtains=p.seen;
        }
        if(tm.presence!=Presence::Away && (touched||tm.presence==Presence::Active||tm.presence==Presence::Working)){
            if(a.lastSeen && int(tm.day)-int(a.lastSeen)>=2)p.reunion=true;
            a.lastSeen=tm.day;
        }
    }
    p.curtain=chase(p.curtain,p.curtains?1:0,dt*.68f);
    if(touched&&!down&&!p.favoriteWait&&tm.live()){
        a.enjoy(tm.sky());p.favoriteWait=40;
    }
    if(scene(S::Spy)&&arrived>0&&tm.greet&&!touched){
        tm.greet=false;p.shy=3;begin(A::Watch,x,3);goalZ=.65f;return;
    }
    if(p.sneaking && (act!=A::Desk && !scene(S::Fridge)))p.sneaking=false;
    if(p.sneaking && !touched && (tm.greet||arrived>7)){
        p.sneaking=false;tm.greet=false;perform(S::Nap);return;
    }
    if(touched||down||h.request!=S::None||h.flight||h.gesture.inverted)return;
    if(tm.sky()!=LocalTime::Storm)p.stormed=false;
    if(tm.sky()==LocalTime::Storm && !p.stormed && !p.storm && !attention && !reaction &&
       act!=A::Sleep && act!=A::Nest){
        p.stormed=true;p.storm=180;p.cover=12;perform(S::Nap);return;
    }
    if(p.reunion && !tm.restTime() && !reaction && !attention){
        p.reunion=false;tm.greet=false;perform(S::Reunion);return;
    }
    // One short excursion on occasional nights, with a hard return to bed.
    if(scheduledSleep && tm.known && tm.minute==137 && a.midnight!=tm.day && !p.calm){
        a.midnight=tm.day;
        if(random(0,1)<.22f){
            if(studio.pieces[Studio::Desk]>>4==6 && random(0,1)<.5f)use(A::Desk);
            else perform(S::Fridge);
            p.sneaking=true;return;
        }
    }
    if(playing() && object()>>4==6 && playTime()>5 && !p.loss){
        p.loss=1;
        if(random(0,1)<.13f){p.shown=object();perform(S::Loss);return;}
    }
    if(!playing())p.loss=0;
    if(act!=A::Scene || !arrived)return;
    if(scene(S::Decor)){
        float u=unit((arrived-.25f)/2.7f);
        h.stool=h.push?1-u:u;
    }
    if(!h.done && arrived>2.35f){
        if(scene(S::Water) && (!tm.known||a.watered!=tm.day)){
            a.watered=tm.day;
            a.growth=std::min(6,int(a.growth)+(tm.rain()||tm.sky()==LocalTime::Clear?2:1));
        }
        if(scene(S::Curtain))p.curtains=!p.curtains;
        if(scene(S::Dress))a.costume=(a.costume+1)%4;
        if(scene(S::Paint)){
            a.picture=studio.hue?studio.hue:1+(favourite()&7);
            a.painted=tm.day;
        }
        if(scene(S::Secret))a.treasure=a.treasure?0:favourite();
        if(scene(S::Decor)){
            a.theme=(a.theme+1)%4;a.station=(a.station+1)%5;
            if((loot.shelf>>8)&&!loot.toss){
                // Rotate display positions only. The collection order stays intact.
                a.tucked^=1;
            }
        }
    }
}
