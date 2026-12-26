#pragma once
#include "breach.h"
#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

// AppKit points, relative to the lower-left corner of the usable main screen.
// (x,y) is the body centre. In the shared sprite the toes sit 30 pt below it.
struct Ledge {
    unsigned id;
    double left,bottom,right,top;
};
struct World {
    double width=1440,height=900,mx=0,my=0;
    bool pointer=false;
    std::vector<Ledge> windows; // front to back
};

// P keeps USB alive and pauses the board's own readiness timer. G always bypasses it.
struct Outings {
    enum class Aim { Peek, Explore, Wander, Play, Collect, Company, Hide, Nap, Wave, Gift, None };
    struct Context {
        bool extended, working, quiet, canWave, hasGift;
    };
    Aim last=Aim::None;
    int emptyTrips=2;
    double allowAt=0;
    void home(double now,double sample){
        allowAt=now+360+420*sample;
    }
    char command(double now,bool automatic,bool request,bool recall,bool done) const {
        if(done)return 'D';
        if(recall)return 'R';
        if(request)return 'G';
        return automatic && allowAt>0 && now>=allowAt?'A':'P';
    }
    Aim pick(double sample,unsigned energy,bool collect,bool force,unsigned personality=0,
             Context c={},Aim invitation=Aim::None){
        double e=energy*.01;
        double weights[]={.30-.21*e, .16+.22*e, .24, .09+.18*e,
                          collect && emptyTrips>=2?.24:0,
                          c.extended?(c.working?1.45:.22):0, c.extended?.18:0,
                          c.extended?(c.quiet?.55:.07+.22*(1-e)):0,
                          c.canWave&&!c.working?.24:0,c.hasGift?.18:0};
        double bond=(personality&255)*.01,play=((personality>>8)&255)*.01;
        double wary=((personality>>16)&255)*.01;
        weights[0]*=1+2.1*wary;
        weights[1]*=1-.4*wary;
        weights[3]*=(1+1.8*play+.55*bond)*(1-.65*wary);
        weights[6]*=1+wary;
        weights[8]*=1+bond;
        if(c.working||c.quiet){weights[1]*=.55;weights[3]*=.3;}
        if(last!=Aim::None)weights[int(last)]=0;
        double total=0;
        for(double w:weights)total+=w;
        double n=sample*total;
        for(int i=0;i<int(Aim::None);i++){
            n-=weights[i];
            if(n<0){last=Aim(i);break;}
        }
        if(invitation!=Aim::None)last=invitation;
        if(force)last=Aim::Collect;
        if(last==Aim::Collect)emptyTrips=0;
        else if(emptyTrips<2)++emptyTrips;
        return last;
    }
};

struct Walk {
    using Aim=Outings::Aim;
    Aim aim=Aim::Explore;
    std::minstd_rand rng{1};
    double between(double low,double high){return std::uniform_real_distribution<double>(low,high)(rng);}
    enum class Mode { Enter, Run, Climb, Vault, Perch, Chase, Nuzzle, Flinch, Fall, Roam, Home, Seek, Lift, Watch, Hunt,
                      Hide, Corner, Snooze, Approach, Wave, Offer, Fetch, Haul, Draw };
    using M=Mode;
    M mode=M::Enter;
    breach::Life pose{1};
    World world;
    double x=-96,y=30,angle=0,elapsed=0,age=0,deadline=25;
    double vx=0,vy=0,heading=1,wallAngle=0,along=0,stopY=0;
    double oldX=0,oldY=0,still=0,near=0,rest=0,interest=0;
    double startX=0,startY=0,launchAngle=0,roamTo=0;
    double entrance=0,enterUntil=0,pause=0,pace=0,hop=0;
    int maxClimbs=0,chases=0;
    unsigned evidence=0;
    double approachWindow=0,engaged=0,friendliness=0,playfulness=0,caution=0;
    void recognise(unsigned traits){
        friendliness=(traits&255)*.01;
        playfulness=((traits>>8)&255)*.01;
        caution=((traits>>16)&255)*.01;
    }
    bool returning=false,finished=false,seen=false,inside=false,canTop=false;
    int side=0;
    unsigned anchored=0,lastWindow=0,visits=0;
    unsigned souvenir=0;
    breach::Trip game=breach::Trip::Plain;
    double ballX=0,ballY=0,ballVX=0,ballVY=0,markX=0;
    int bias=4;
    bool carrying=false,trained=false;
    void startGame(breach::Trip g){
        game=g;deadline=16;rest=24;
        markX=std::min(680.,world.width*.56);
        ballX=0;ballY=76;ballVX=markX*.63;ballVY=290;
        change(g==breach::Trip::Ball?M::Fetch:g==breach::Trip::Parcel?M::Haul:M::Draw);
    }
    double corner=0,peek=0,hideEdge=0,shy=0,ride=0;
    bool extended()const{return aim==Aim::Company || aim==Aim::Nap || aim==Aim::Hide;}
    void bring(unsigned shelf,unsigned traits,unsigned tone){
        int best=-1;
        for(;shelf;shelf>>=8){
            unsigned code=shelf&255;
            if(!breach::Keepsakes::valid(code))continue;
            int score=2*int((code>>4)==(traits>>24))+int((code&7)+1==(tone&15));
            if(score>best){souvenir=code;best=score;}
        }
    }
    static constexpr double foot=30;
    static double cap(double t){return std::clamp(t,0.,1.);}
    static double smooth(double t){t=cap(t);return t*t*(3-2*t);}
    static double approach(double a,double b,double step){return a+std::clamp(b-a,-step,step);}
    static int dir(double v){return v>=0?1:-1;}
    const char* name() const {
        static constexpr const char *names[]={"enter","run-to-window","climb","vault","perch","chase",
                                               "nuzzle","flinch","fall","roam","home","seek","lift","watch","hunt",
                                               "hide","corner","snooze","approach","wave","offer","fetch","haul","draw"};
        return names[int(mode)];
    }
    void begin(unsigned id,double width,unsigned energy,unsigned stride,unsigned clock,Aim purpose=Aim::Explore){
        *this=Walk{};
        aim=purpose;
        rng.seed(id^0x819d753bU);
        world.width=width;
        pose.x=80;
        pose.energy=energy/100.f;
        pose.stride=stride/100.f;
        pose.clock=clock/100.f;
        entrance=aim==Aim::Peek?between(38,92):between(115,295);
        enterUntil=(96+entrance)/230.+between(.12,.45);
        hop=aim==Aim::Peek?0:between(0,1)<.48?between(.55,1):0;
        maxClimbs=aim==Aim::Explore?int(between(1,4)):aim==Aim::Peek?0:1;
        deadline=aim==Aim::Peek?between(3,6):aim==Aim::Explore?between(15,29):
                 aim==Aim::Play?between(11,25):between(8,23);
        if(aim==Aim::Company)deadline=between(105,170);
        if(aim==Aim::Hide)deadline=between(32,58);
        if(aim==Aim::Nap)deadline=between(42,85);
        if(aim==Aim::Gift||aim==Aim::Wave)deadline=between(12,19);
        if(aim==Aim::Company||aim==Aim::Hide)maxClimbs=3;
    }
    unsigned prize=0;
    double pickX=0,pickY=0,seekAt=16;
    void plan(unsigned code,double px,double py,bool immediate){
        if(!breach::Keepsakes::valid(code)||returning)return;
        souvenir=0;
        prize=code;pickX=px;pickY=py;
        seekAt=elapsed+(immediate?between(.8,2.2):between(1.6,12.5));
        deadline=std::max(deadline,seekAt+10.);
    }
    void change(M m){
        mode=m;age=0;near=0;
        if(m==M::Fall){vy=0;vx=heading*62;}
        if(m==M::Vault){startX=x;startY=y;launchAngle=angle;}
        if(m==M::Roam){
            roamTo=world.width*between(.09,.91);
            pace=between(110,295);
            pause=between(1.6,5.3);
        }
        if(m==M::Watch||m==M::Perch)pause=between(1.2,4.7);
        if(m==M::Perch&&aim==Aim::Company)pause=deadline;
        if(m==M::Corner){
            corner=world.pointer&&world.mx<world.width*.5?world.width-74:74;
            if(bias!=4 && between(0,1)<.76){
                double preferred=bias>4?world.width-74:74;
                if(!world.pointer||std::abs(preferred-world.mx)>160)corner=preferred;
            }
        }
        if(m==M::Hide){shy=0;peek=1;pause=between(8,15);}
        if(m==M::Hunt){pause=between(1.4,2.8);pose.target=80+heading*20;}
        if(m==M::Chase){interest=between(2.8,5.8)+playfulness;engaged=0;++chases;}
        if(m==M::Flinch){vx=dir(x-world.mx)*335;vy=255;rest=1.5;}
    }
    bool onWall() const {
        return mode==M::Run||mode==M::Climb||mode==M::Vault||mode==M::Perch||(mode==M::Hide&&anchored);
    }
    bool covered(unsigned id,double px,double py) const {
        for(auto &w:world.windows){
            if(w.id==id)break;
            if(px>w.left && px<w.right && py>w.bottom && py<w.top)return true;
        }
        return false;
    }
    const Ledge* findWall() const {
        for(auto &w:world.windows)if(w.id==anchored)return &w;
        return nullptr;
    }
    double edge(const Ledge &w) const {return side<0?w.left:w.right;}
    double wallX(const Ledge &w) const {return edge(w)+side*(inside?-foot:foot);}
    // Choose an exposed vertical edge; narrow gaps use the inside of the frame.
    bool choose(){
        double best=1e8;
        unsigned pick=0;
        int edgeSide=0;
        bool useInside=false;
        for(auto &w:world.windows){
            if(w.top<160 || w.top-w.bottom<105 || w.right-w.left<155)continue;
            for(int d:{-1,1}){
                double e=d<0?w.left:w.right;
                if(e<0||e>world.width)continue;
                bool inset=(d<0?e:world.width-e)<106;
                if(aim==Aim::Hide && inset)continue;
                double cx=e+d*(inset?-foot:foot);
                double high=std::min(w.top-22,world.height-66);
                double low=std::max(w.bottom+16,foot);
                if(high-low<60 || cx<29 || cx>world.width-29)continue;
                if(covered(w.id,e-d*3,high)||covered(w.id,e-d*3,(low+high)/2)||
                   covered(w.id,e-d*3,low))continue;
                bool roof=w.top<world.height-155 && !covered(w.id,e-d*95,w.top-2);
                if(aim==Aim::Company && !roof)continue;
                double score=std::abs(cx-x)*.44+std::max(0.,low-100)*.22+
                         (roof?0:490)+(w.id==lastWindow?1200:0)+(inset?80:0)+between(0,460);
                if(score<best){best=score;pick=w.id;edgeSide=d;useInside=inset;}
            }
        }
        if(!pick)return false;
        anchored=lastWindow=pick;side=edgeSide;inside=useInside;
        wallAngle=-90*side*(inside?-1:1);
        change(M::Run);
        return true;
    }
    void selectGoal(){
        if(returning){change(y<=foot+.5?M::Home:M::Fall);return;}
        if(aim==Aim::Peek){change(M::Watch);return;}
        if(aim==Aim::Gift && souvenir){change(M::Offer);return;}
        if(aim==Aim::Wave && world.pointer){change(M::Approach);return;}
        if(aim==Aim::Nap){change(M::Corner);return;}
        if(aim==Aim::Company || aim==Aim::Hide){
            if(visits<unsigned(maxClimbs)&&deadline-elapsed>6&&choose())return;
            if(aim==Aim::Hide){
                // If every window is maximised, peek back in from the screen edge.
                anchored=0;side=1;hideEdge=0;change(M::Hide);return;
            }
            change(M::Watch);
            pause=between(5,10);
            return;
        }
        bool first=mode==M::Enter;
        double climb=aim==Aim::Explore?(first?1.:.65):aim==Aim::Wander?.17:.08;
        if(visits<unsigned(maxClimbs) && elapsed<deadline-4 && between(0,1)<climb && choose())return;
        if(mode!=M::Hunt && between(0,1)<(aim==Aim::Play?.58:.13))change(M::Hunt);
        else if(mode!=M::Watch && mode!=M::Hunt && between(0,1)<.34)change(M::Watch);
        else if(mode==M::Roam)change(M::Watch);
        else change(M::Roam);
    }
    void ground(double target,double speed,double dt){
        double delta=target-x;
        if(std::abs(delta)>1)heading=dir(delta);
        x=approach(x,target,dt*std::min(speed,100+std::abs(delta)*3));
        y=foot;angle=0;
    }
    void tick(double dt,bool recall){
        if(finished)return;
        dt=std::clamp(dt,.001,.1);
        elapsed+=dt;age+=dt;
        const double width=world.width, high=world.height-92;
        const double beforeX=x,beforeY=y;
        const double dx=world.mx-x,dy=world.my-y,dist=std::hypot(dx,dy);
        const double pointerSpeed=seen&&world.pointer?std::hypot(world.mx-oldX,world.my-oldY)/dt:0;
        approachWindow=std::max(0.,approachWindow-dt);
        if(world.pointer && pointerSpeed>40 && dist<175)approachWindow=1.1;
        oldX=world.mx;oldY=world.my;seen=world.pointer;
        still=pointerSpeed<65?still+dt:0;
        rest=std::max(0.,rest-dt);
        if(game==breach::Trip::Plain)interest=std::max(0.,interest-dt);
        if(world.pointer&&dist<66)near+=dt;else near=0;
        if(!returning && (recall||elapsed>=deadline)){
            returning=true;
            change(y<=foot+.5?M::Home:M::Fall);
        }
        if(prize&&!returning&&elapsed>=seekAt&&mode!=M::Seek&&mode!=M::Lift){
            pickX=std::clamp(pickX,100.,width-65);
            pickY=std::clamp(pickY,foot,high);
            change(M::Seek);
        }
        const Ledge *w=findWall();
        if(onWall() && (!w || edge(*w)<0 || edge(*w)>width ||
                wallX(*w)<25 || wallX(*w)>width-25 || w->top<130 ||
                covered(w->id,edge(*w)-side*3,std::clamp(y,w->bottom+5,w->top-5)))){
            change(M::Fall);
        }
        if(mode!=M::Seek && mode!=M::Lift && !returning && world.pointer && mode!=M::Enter &&
           mode!=M::Flinch && mode!=M::Hide && mode!=M::Approach && rest<=0){
            if(pointerSpeed>1050 && dist<115){
                evidence|=breach::Memory::Scare;
                change(M::Flinch);
            }
            else if(still>.33 && near>.32 && mode!=M::Nuzzle){
                if(approachWindow>0)evidence|=breach::Memory::Nuzzle;
                change(M::Nuzzle);
            }
            else if(pointerSpeed>85 && mode!=M::Chase && mode!=M::Vault && !prize &&
                    aim!=Aim::Peek && !extended() && !souvenir && aim!=Aim::Wave && chases<(aim==Aim::Play?3:1) &&
                    dist<(aim==Aim::Play?470:215)+playfulness*90-caution*90)change(M::Chase);
        }
        switch(mode){
        case M::Fetch:{
            ballX+=ballVX*dt;
            ballVY-=610*dt;
            ballY+=ballVY*dt;
            if(ballY<12){ballY=12;ballVY=-ballVY*.56;ballVX*=.61;}
            if(ballX>world.width-22){ballX=world.width-22;ballVX=-ballVX*.35;}
            ground(std::max(25.,ballX-28),markX*.51,dt);
            if(age>1.4&&ballY<43&&std::abs(x+28-ballX)<8){
                carrying=true;returning=true;change(M::Home);
            }
            break;
        }
        case M::Haul:case M::Draw:
            ground(markX,245,dt);
            if(std::abs(x-markX)<1){
                heading=1;interest+=dt;
                if(interest>(mode==M::Draw?4.6:1.2)){
                    carrying=mode==M::Haul;returning=true;change(M::Home);
                }
            }
            break;
        case M::Enter:
            ground(std::min(entrance,width*.35),230,dt);
            if(age>enterUntil)selectGoal();
            break;
        case M::Run: {
            double cx=wallX(*w);
            ground(cx,std::max(385.,width/5.4),dt);
            if(std::abs(cx-x)<1){
                stopY=std::min(w->top-18,high);
                change(M::Climb);
                ++visits;
            }
            break;
        }
        case M::Climb: {
            x=wallX(*w);
            heading=wallAngle>0?1:-1;
            angle=wallAngle*smooth(age/.33);
            stopY=std::min(w->top-18,high);
            if(aim==Aim::Hide)stopY=std::clamp(w->bottom+.56*(w->top-w->bottom),foot,high);
            // Spring up to the bottom of a raised window before gripping its edge.
            double low=std::clamp(w->bottom+18,foot,stopY);
            y=approach(y,stopY,dt*(y<low?665:284+34*std::sin(age*11)));
            if(std::abs(y-stopY)<1 || age>6.5){
                canTop=w->top<high-62 && !covered(w->id,edge(*w)-side*93,w->top-1);
                if(aim==Aim::Hide){hideEdge=edge(*w);change(M::Hide);}
                else if(canTop)change(M::Vault);
                else change(M::Fall);
            }
            break;
        }
        case M::Vault: {
            double u=cap(age/.56);
            x=startX+(edge(*w)-side*57-startX)*smooth(u);
            y=startY+(w->top+foot-startY)*u+132*u*(1-u);
            angle=launchAngle*(1-smooth(u));heading=-side;
            if(u>=1){along=57;change(M::Perch);}
            break;
        }
        case M::Perch:
            if(w->top>high-foot||w->top<0){change(M::Fall);break;}
            along=std::min({along+dt*124,w->right-w->left-44,aim==Aim::Company?106.:247.});
            x=edge(*w)-side*along;y=w->top+foot;angle=0;heading=-side;
            if(aim==Aim::Company){
                if(age>.55 && std::hypot(x-beforeX,y-beforeY)>1)ride=.5;
                else ride=std::max(0.,ride-dt);
                if(world.pointer && std::abs(dx)>36)heading=dir(dx);
            }
            if(x<32||x>width-32||covered(w->id,x,w->top-1))change(M::Fall);
            else if(age>pause)change(M::Fall);
            break;
        case M::Hide: {
            if(w)hideEdge=edge(*w);
            heading=side;angle=approach(angle,0,dt*460);
            if(w&&(side<0?hideEdge:width-hideEdge)<64){change(M::Fall);break;}
            if(world.pointer&&dist<120)shy=1.4;
            else shy=std::max(0.,shy-dt);
            double reveal=shy>0?0:(std::sin(age*1.6)>.6?.36:1.);
            peek=approach(peek,reveal,dt*3.4);
            double target=hideEdge+side*(42*peek-23);
            x=w?target:approach(x,target,dt*std::max(285.,width/4.));
            y=w?std::clamp(w->bottom+.56*(w->top-w->bottom)+6*std::sin(age*2),foot,high):foot;
            if(w && age>pause && peek>.85)change(M::Fall);
            break;
        }
        case M::Corner:
            ground(corner,std::max(240.,width/6.),dt);
            if(std::abs(x-corner)<1){heading=x<width*.5?1:-1;change(M::Snooze);}
            break;
        case M::Snooze:
            if(deadline-elapsed<.8)heading=-1;
            break;
        case M::Approach: {
            if(!world.pointer){change(M::Fall);break;}
            // Approach from one side, leaving the pointer and click target clear.
            double tx=world.mx+(world.mx<width*.5?96:-96);
            double ty=std::max(foot,world.my-38);
            double d=std::hypot(tx-x,ty-y);
            double u=std::min(1.,dt*std::max(440.,width/5.)/std::max(d,1.));
            heading=dir(dx);x+=(tx-x)*u;y+=(ty-y)*u;
            if(d<3||age>6)change(M::Wave);
            break;
        }
        case M::Wave:
            if(!world.pointer||age>3.4){returning=true;change(M::Fall);}
            else if(std::abs(dx)>12)heading=dir(dx);
            break;
        case M::Offer:
            heading=-1;
            if(age>6){returning=true;change(M::Home);}
            break;
        case M::Chase: {
            if(!world.pointer){change(M::Fall);break;}
            angle=approach(angle,0,dt*380);
            if(pointerSpeed>45){
                interest=std::max(interest,1.55);
                if(dist<260 && pointerSpeed<1050)engaged+=dt;
                if(engaged>.48)evidence|=breach::Memory::Chase;
            }
            if(std::abs(dx)>8)heading=dir(dx);
            // Slow near the pointer and leave its hotspot unobstructed.
            double run=std::min(640.,std::max(0.,dist-43)*5.3);
            vx=approach(vx,dx/std::max(dist,1.)*run,dt*2100);
            vy=approach(vy,dy/std::max(dist,1.)*run,dt*2100);
            x+=vx*dt;y+=vy*dt;
            if(interest<=0 || age>7)change(M::Fall);
            break;
        }
        case M::Nuzzle:
            angle=approach(angle,0,dt*400);
            if(std::abs(dx)>6)heading=dir(dx);
            if(!world.pointer||dist>105){rest=.7;change(M::Fall);}
            else if(age>1.65+friendliness*1.3){rest=1.2;change(M::Fall);}
            break;
        case M::Flinch:
            x+=vx*dt;y+=vy*dt;vy-=930*dt;
            vx=approach(vx,0,dt*415);angle=approach(angle,0,dt*420);
            heading=dir(dx);
            if(age>.62)change(M::Fall);
            break;
        case M::Fall:
            vy-=1560*dt;y+=vy*dt;x+=vx*dt;angle=approach(angle,0,dt*390);
            if(y<=foot){
                y=foot;vx=vy=0;
                if(returning)change(M::Home);
                else selectGoal();
            }
            break;
        case M::Roam:
            ground(roamTo,pace,dt);
            if(age>pause||std::abs(x-roamTo)<1)selectGoal();
            break;
        case M::Watch:
            if(age>pause*.6)heading=x>world.width*.5?1:-1;
            if(age>pause && aim!=Aim::Peek)selectGoal();
            break;
        case M::Hunt:
            if(age>pause)selectGoal();
            break;
        case M::Seek: {
            angle=approach(angle,0,dt*390);
            double tx=pickX-43,ty=pickY;
            double d=std::hypot(tx-x,ty-y);
            double u=std::min(1.,dt*std::max(610.,width/5.)/std::max(d,.01));
            x+=(tx-x)*u;y+=(ty-y)*u;
            heading=tx<x?-1:1;
            if(d<2)change(M::Lift);
            break;
        }
        case M::Lift:
            heading=age<.7?1:-1;
            if(age>1.35){
                pose.loot.carry=prize;
                returning=true;
                change(y<=foot+.5?M::Home:M::Fall);
                vx=-90;
            }
            break;
        case M::Home:
            ground(-105,std::max(390.,width/6.),dt);
            if(x< -95)finished=true;
            break;
        }
        if(!returning && mode!=M::Enter && mode!=M::Hide && game==breach::Trip::Plain) x=std::clamp(x,29.,width-29.);
        y=std::clamp(y,foot,high);
        double distance=std::hypot(x-beforeX,y-beforeY);
        pose.speed=(mode==M::Perch&&aim==Aim::Company&&age>.55)||mode==M::Hide?0:std::min(40.,distance/dt*.5);
        pose.clock=std::fmod(pose.clock+dt,180.);
        pose.stride=std::fmod(pose.stride+std::min(distance,dt*258)*.205,6.283185);
        pose.breath=std::fmod(pose.breath+dt*2.7,6.283185);
        pose.blink=std::fmod(elapsed,3.35)<.14?.15:0;
        bool curled=mode==M::Snooze && deadline-elapsed>.8;
        bool lounging=(mode==M::Perch||mode==M::Watch)&&aim==Aim::Company&&age>.55;
        pose.nap=approach(pose.nap,curled?1.:lounging?.48:0.,dt*1.6);
        if(lounging && std::fmod(age,13.)>11.7)pose.blink=.1f;
        if(lounging && ride>0)pose.lean=.7;
        pose.gaze=approach(pose.gaze,heading,dt*9);
        pose.lean=approach(pose.lean,(mode==M::Chase&&dist<125)||(mode==M::Lift&&age<.65)?.95:0,dt*4);
        pose.bliss=approach(pose.bliss,mode==M::Nuzzle?1:0,dt*4);
        pose.alarm=approach(pose.alarm,mode==M::Flinch?1:0,dt*6);
        pose.lag=approach(pose.lag,pose.alarm,dt*4);
        pose.act=mode==M::Hunt?breach::Act::Hunt:breach::Act::Watch;
        pose.age=age;
        double u=cap(mode==M::Hunt?(age-.48)/.68:(elapsed-.48)/.57);
        pose.jump=4*u*(1-u)*(mode==M::Hunt?1:mode==M::Enter?hop:0);
        if(mode==M::Draw && interest>0)pose.lean=.6+.35*std::sin(age*6);
        if(carrying&&game==breach::Trip::Parcel)pose.lean=.85;
    }
};
