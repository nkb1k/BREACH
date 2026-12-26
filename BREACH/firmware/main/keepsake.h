#pragma once
#include <stdint.h>

namespace breach {
// Upper nibble: prop family. Lower nibble: palette and detail variation.
// Newest prop occupies the low byte. Only the four visible slots are saved.
struct Keepsakes {
    uint32_t shelf=0;
    uint8_t carry=0;
    float toss=0;
    static bool valid(unsigned code){return code>=16 && code<144;}
    static bool validShelf(uint32_t v){
        for(;v;v>>=8)if(!valid(v&255))return false;
        return true;
    }
    void deposit(){
        if(!valid(carry))return;
        shelf=(shelf<<8)|carry;
        carry=0;
        toss=1;
    }
};
}
