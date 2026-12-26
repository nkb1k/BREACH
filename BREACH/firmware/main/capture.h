#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>

namespace breach {
// Feed only a short tail from the DAC drain into the freshly reset command decoder.
// No audio survives a mute, a lock or a return to the name vocabulary.
struct ReplyTail {
    static constexpr int frames=3;
    int16_t *samples;
    int width,used=0,next=0;
    void reset(){
        if(samples)std::memset(samples,0,frames*width*sizeof(int16_t));
        used=next=0;
    }
    void push(const int16_t *pcm){
        if(!samples)return;
        std::memcpy(samples+next*width,pcm,width*sizeof(int16_t));
        next=(next+1)%frames;used=std::min(used+1,frames);
    }
    template<typename Feed> void drain(Feed feed){
        for(int i=0;i<used;i++)feed(samples+((next+frames-used+i)%frames)*width);
        reset();
    }
};
struct CaptureGain {
    int envelope=0;
    int apply(int16_t *pcm,int n,int peak,bool commands){
        envelope=std::max(peak,envelope*96/100);
        int gain=std::clamp(24576/std::max(1,envelope),1,commands?72:32);
        for(int i=0;i<n;i++)pcm[i]=int16_t(int(pcm[i])*gain);
        return gain;
    }
};
}
