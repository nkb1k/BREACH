#pragma once
#include "breach.h"
#include "controls.h"

namespace breach {
// The board owns the only Life. The desktop may draw only on M or C.
struct Crossing {
    explicit Crossing(uint32_t first):trip(first){}
    char phase='H'; // Home, Outbound, Mac, Calling, Inbound
    unsigned peer=0,trip;
    float quiet=10,age=0,wait=4,opening=0;
    void receive(unsigned client,unsigned id,char cmd);
    void gift(Life &s,unsigned client,unsigned id,char cmd,unsigned value);
    void tick(Life& life,float dt,Input input);
    void call(){called=true;}
    void speak(Life &s,Command c);
    bool play(Life &s,Trip mode);
    bool locked=false;
    bool modern=false;
    bool linked() const {return peer && quiet<2.5f;}
    bool away() const {return phase=='M'||phase=='C';}
private:
    bool called=false;
    Command deferred=Command::None;
    Trip next=Trip::Plain;
    unsigned learned=0,swatch=0;
    void change(char next){phase=next;age=0;}
    bool automatic=false, requested=false, pressed=false, extended=false;
    float homeX=0;
};
}
