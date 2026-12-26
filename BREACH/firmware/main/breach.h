#pragma once
#include <stdint.h>
#include "keepsake.h"
#include "memory.h"
#include "studio.h"
#include "view.h"
#include "home.h"

namespace breach {
constexpr int W=160, H=120;
using Color=uint16_t;
struct Frame { Color pixels[H][W]; };

enum class Act { Watch, Roam, Window, Inspect, Hunt, Nest, Sleep, Approach, Purr, Startle, Flee, Hide, Hobby, Desk, Lamp, Storage, Scene };
enum class Reply { None, Yawn, Peek, Listen, Bounce, Cuddle, Busy };
struct Input {
    int x=-1; // Logical screen column. -1 means released.
    bool button=false;
    int y=-1;
    float depth=0;
    Studio::Place furniture=Studio::None;
};
struct Life {
    explicit Life(uint32_t seed);
    Keepsakes loot;
    Memory memory;
    Studio studio;
    Home home;
    bool scene(Scene a) const {return act==Act::Scene && home.scene==a;}
    bool atGlass() const {return act==Act::Scene &&
        (scene(Scene::Glass)||scene(Scene::Welcome)||scene(Scene::Climb)||scene(Scene::Pillow)||scene(Scene::Wait)||scene(Scene::Knock)||scene(Scene::Spy)||scene(Scene::Reunion));}
    float gestureTime()const{return std::min(arrived,dwell-arrived);}
    unsigned favourite() const;
    void perform(Scene action);
    unsigned stage()const{return memory.interactions>=60?3:memory.interactions>=24?2:memory.interactions>=8?1:0;}
    unsigned station()const;
    int rack(int i)const{
        if(!home.play.saved.tucked || loot.toss)return i;
        int last=3;
        while(last>0 && !(loot.shelf>>(last*8)))--last;
        return i<=last?last-i:i;
    }
    void rememberAction();
    bool leisure();
    void habits(float dt,bool touched);
    void everyday(float dt,bool touched);
    void startDream();
    bool routine();
    float z=0,goalZ=0,zSpeed=0;
    Reply reply=Reply::None;
    float reaction=0;
    int mic=0;
    int speakerLevel=-1;
    bool singing=false;
    void answer();
    const char *response() const;
    float remembered=0;
    void step(float dt,Input input={});
    const char* name() const;
    const char* mood() const;
    Act act=Act::Watch;
    int slot=-1;
    unsigned object() const {return act==Act::Hobby && slot>=0 && slot<4 ? (loot.shelf>>(slot*8))&255 : 0;}
    float playTime() const {return arrived-.85f;}
    float playLeft() const {return dwell-.85f-arrived;}
    bool playing() const {return object() && playTime()>=0 && playLeft()>0;}
    float energy=.84f, curiosity=.72f, fear=0, trust=.36f;
    float x=73, target=73, speed=0, gaze=1, stride=0, clock=0;
    // Seconds along the climb and tuck sequence, independent of a sleepy blink.
    static constexpr float bedsideX=52, settleTime=1.85f, tuckedTime=2.65f;
    float bedTime=0;
    float seat=0, lampLevel=1;
    bool lampOn=true;
    unsigned switches=0;
    bool usingDesk() const {return act==Act::Desk && seat>=1;}
    bool usingFurniture() const {return act==Act::Desk||act==Act::Lamp||act==Act::Storage;}
    float pullTime() const;
    float rummage() const;
    float nap=0, lean=0, alarm=0, lag=0, bliss=0, jump=0, blink=0;
    float age=0, arrived=0, breath=0;
    unsigned presses=0, choices=0;
private:
    friend struct Crossing;
    void settle(float at);
    uint32_t state;
    float random(float lo,float hi);
    void begin(Act next,float to,float pause);
    void decide();
    void use(Act activity);
    void interact();
    // Transient only. A fresh time sync, not an NVS entry, establishes bedtime.
    bool scheduledSleep=false;
    float attention=0;
    Act previous=Act::Watch;
    float lampWait=15,deskWait=0,storageWait=0;
    bool relight=false,bedPull=false;
    void notice(Memory::Event e);
    float learnWait=0;
    bool invited=false,chosen=false;
    void borrow(int index);
    int chooseSlot();
    bool fresh=false;
    unsigned lastKind=0;
    float pace=0,dwell=0,blinkIn=1,held=0,quiet=10;
    int taps=0;
    bool down=false, rubbed=false;
};
void render(Frame &frame, const Life &life, float opening=0, bool away=false, View view=View::project(0,0));
void sprite(Frame &frame, const Life &life);
void drawItem(Frame &frame,int x,int y,unsigned code,bool sparkle);
}
