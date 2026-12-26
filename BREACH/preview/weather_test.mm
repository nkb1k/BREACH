#import <AppKit/AppKit.h>
#include "crossing.h"
#include "feedback.h"
#include "capture.h"
#include "../mac/presence.h"
#include <cassert>
#include <cstring>
static void report(NSString*){}
#include "../mac/weather.h"
using namespace breach;
int main(int argc,char**){
    @autoreleasepool {
        FallbackLocation city;
        assert(!city.parse(nil));
        assert(!city.parse(@{}));
        assert(!city.parse(@{@"Name":@"Test",@"Latitude":@(-91),@"Longitude":@0}));
        assert(city.parse(@{@"Name":@"Test",@"Latitude":@35.36,@"Longitude":@(-122.12)}));
        assert(city.lat==35.4 && city.lon==-122.1);
        Forecast f;
        auto sample=[](NSString *s){return [s dataUsingEncoding:NSUTF8StringEncoding];};
        auto body=sample(@"{\"current\":{\"time\":1797935400,\"temperature_2m\":-0.5,\"weather_code\":0,\"is_day\":0}}");
        assert(f.decode(body,1797935522));
        assert(f.temperature==-.5 && f.packet(1797935522));
        assert(!f.packet(1797939000)&&!f.decode(body,1797939000));
        assert(!f.decode(sample(@"[]"),1797935400));
        assert(!f.decode(sample(@"{\"current\":{\"weather_code\":null}}"),1797935400));
        Life s(65);
        s.studio.restore(0x175d4e6a);s.loot.shelf=0x175d4e6a;
        s.step(.04f);
        auto &t=s.home.time;
        Crossing c(23);c.receive(55,0,'P');
        c.gift(s,55,23,'E',ActivityClock::packet(730,20590,0,Presence::Active));
        c.gift(s,55,24,'W',f.packet(1797935522));assert(!t.live());
        c.gift(s,55,23,'W',f.packet(1797935522));assert(t.live()&&!t.sun());
        assert(!t.rain());t.observe(LocalTime::pack(61,true,3));assert(t.rain());
        t.tick(3);assert(!t.live()&&!t.rain());
        t.observe(0xffffffff);assert(!t.live());
        unsigned codes[]={0,2,3,45,65,73,95};
        Controls controls;
        for(unsigned i=0;i<7;i++){
            c.gift(s,55,23,'W',LocalTime::pack(codes[i],true,200));
            assert(t.sky()==i);
            Frame frame{};
            render(frame,s,0,false,View::project(0,0));
            if(argc>1)fwrite(&frame,sizeof frame,1,stdout);
        }
        t.weather=1;assert(!t.rain()&&!t.live());t.weather=2;assert(t.rain());
        for(int i=1;i<=phraseCount;i++){
            assert(recognize(i,.9f,true)==vocabulary[i-1].command);
            assert(recognize(i,.09f,true)==Command::None);
            assert(std::strlen(vocabulary[i-1].text)<63);
            for(int j=1;j<i;j++)assert(std::strcmp(vocabulary[i-1].text,vocabulary[j-1].text));
            assert(recognize(i,.75f,false)==Command::None);
        }
        auto hear=[](const char *phrase,float score){
            for(int i=0;i<phraseCount;i++)if(!std::strcmp(vocabulary[i].text,phrase))
                return recognize(i+1,score,true);
            assert(false);return Command::None;
        };
        assert(hear("xiao sheng dian",.15f)==Command::Quieter);
        assert(hear("da sheng yi dian",.11f)==Command::Louder);
        assert(hear("ping mu tiao an dian",.11f)==Command::Dimmer);
        // First 026 USB run matched key 20 at 12% and key 120 at 13%.
        assert(hear("liang yi dian",.12f)==Command::Brighter);
        assert(hear("ping mu tiao liang yi dian",.13f)==Command::Brighter);
        assert(hear("an yi dian",.11f)==Command::Dimmer);
        assert(hear("liang dian",.19f)==Command::None);
        assert(hear("an dian",.25f)==Command::Dimmer);
        assert(hear("ba yin liang tiao dao zui da",.15f)==Command::None);
        assert(hear("yin liang la man",.19f)==Command::None);
        assert(hear("suo ping",.39f)==Command::None);
        assert(hear("guan bi ping mu",.28f)==Command::None);
        assert(hear("jing yin",.39f)==Command::None);
        Controls preset;
        assert(preset.apply(hear("ba yin liang tiao dao zui da",.21f))&&preset.volume==5&&preset.volumeBar());
        assert(preset.apply(hear("ba yin liang tiao dao zui xiao",.23f))&&preset.volume==1&&preset.volumeBar());
        assert(preset.apply(hear("zheng chang yin liang",.23f))&&preset.volume==2&&preset.volumeBar());
        assert(preset.apply(hear("ba liang du tiao dao zui di",.22f))&&preset.brightness==1&&!preset.volumeBar());
        assert(preset.apply(hear("ba ping mu tiao dao zui liang",.22f))&&preset.brightness==10&&!preset.volumeBar());
        assert(preset.volume==2);
        if(argc==1)puts("Voice: distinct aliases, step floors, maximum volume guard, preset levels, icons and lock guards OK");
        for(float score:{.27f,.29f,.34f,.49f,.75f})assert(recognize(1,score,true)==Command::Call);
        assert(recognize(3,.30f,true)==Command::None);
        assert(recognize(28,.44f,true)==Command::Lock);
        assert(recognize(22,.17f,true)==Command::Dimmer);
        assert(recognize(22,.17f,false)==Command::None);
        int16_t buffer[3*512]{},chunk[512]{};
        ReplyTail tail{buffer,512};
        for(int i=1;i<=7;i++){
            std::fill_n(chunk,512,i);
            tail.push(chunk);
        }
        int seq=5;
        tail.drain([&](int16_t *pcm){
            assert(pcm[0]==seq&&pcm[511]==seq);++seq;
        });
        assert(seq==8&&!tail.used);
        for(auto value:buffer)assert(!value);
        CaptureGain agc;
        int16_t v[]={-21,20};
        assert(agc.apply(v,2,21,true)==72&&v[0]==-1512);
        for(int i=1;i<=32768;i++){
            int16_t amp=int16_t(-i);
            int gain=agc.apply(&amp,1,i,false);
            assert(gain<=32&&amp==-i*gain);
            amp=int16_t(-i);gain=agc.apply(&amp,1,i,true);
            assert(gain<=72&&amp==-i*gain);
        }
        if(argc==1)puts("Mic: observed scores, short lock guard, command gain, 96ms tail ordering and clear, all 32768 peak levels OK");
        // Replay first-board results, including a short lock false positive guard.
        assert(recognize(28,.32f,true)==Command::None);
        assert(recognize(22,.23f,true)==Command::Dimmer);
        assert(recognize(18,.32f,true)==Command::Brighter);
        assert(controls.apply(recognize(22,.23f,true))&&controls.duty()==102);
        assert(controls.apply(recognize(18,.32f,true))&&controls.duty()==0);
        if(argc==1)puts("Board score replay: key 22 at .23 -> PWM 102, key 18 at .32 -> PWM 0, short lock rejected at .32");
        NameGate gate;
        for(int i=1;i<=phraseCount;i++){
            auto cmd=vocabulary[i-1].command;
            if(cmd==Command::Call)continue;
            assert(gate.accept(cmd,0)==Command::None);
            assert(gate.accept(Command::Call,1000)==Command::Call);
            assert(gate.accept(cmd,250000)==Command::None);
            gate.afterReply(1600000);
            assert(gate.ready(1600000)&&!gate.ready(9600000));
            assert(gate.accept(cmd,9599999)==cmd);
            assert(gate.accept(cmd,9600000)==Command::None&&!gate.open());
            gate.accept(Command::Call,10000000);
            assert(gate.accept(cmd,18450000)==Command::None&&!gate.open());
            gate.accept(Command::Call,20000000);gate.reset();
            assert(gate.accept(cmd,22000000)==Command::None);
        }
        if(argc==1)puts("Name gate: all controls require a call, reply guard, 8s timeout, single-use, mic off OK");
        auto &b=controls;
        for(int j=0;j<15;j++)b.apply(Command::Louder);
        assert(b.volume==5);b.apply(Command::Mute);assert(!b.volume);
        b.apply(Command::Restore);assert(b.volume==5);b.apply(Command::Quieter);assert(b.volume==4);
        for(int j=0;j<14;j++)b.apply(Command::Dimmer);
        assert(b.brightness==1&&b.duty()==922);
        b.apply(Command::Full);assert(!b.duty());
        b.apply(Command::Lock);assert(b.locked&&b.duty()==1024&&!b.apply(Command::Mute));
        assert(!b.output()&&!b.listening(true)&&!b.listening(false));
        for(int j=0;j<500;j++)assert(b.block(true,false,.04f)&&b.locked);
        for(auto &v:vocabulary)assert(!b.apply(v.command)&&b.locked);
        Controls reboot;
        assert(reboot.restore(b.packed())&&reboot.locked&&!reboot.output()&&!reboot.listening(true));
        assert(reboot.block(false,true,.05f)&&reboot.locked);
        assert(reboot.block(false,false,.05f)&&reboot.locked);
        assert(reboot.block(false,true,.05f)&&!reboot.locked);
        assert(reboot.output()==4&&reboot.listening(true)&&!reboot.listening(false));
        assert(!reboot.duty()&&reboot.block(false,true,.04f)&&reboot.block(false,false,.04f));
        assert(!reboot.block(false,false,.04f));
        assert(b.block(false,true,.05f)&&!b.locked);
        assert(b.output()==4&&b.listening(true)&&b.brightness==10);
        assert(!reboot.restore(65535));
        for(int v=0;v<=5;v++)for(int light=1;light<=10;light++)for(bool pref:{false,true}){
            Controls u;
            u.volume=v;u.brightness=light;
            u.apply(Command::Lock);assert(!u.output()&&!u.listening(pref));
            assert(u.block(false,false,.04f)&&u.locked);
            assert(u.block(false,true,.04f)&&!u.locked);
            assert(int(u.output())==v&&u.listening(pref)==pref&&int(u.brightness)==light);
        }
        c.locked=true;c.receive(55,23,'G');c.tick(s,.04f,{});assert(c.phase=='H');
        t.weather=0;t.observe(LocalTime::pack(0,false,1000));
        for(int i=0;i<4;i++)b.apply(Command::Dimmer);
        Frame frame{};
        render(frame,s,0,false,View::project(0,0));feedback(frame,b);
        if(argc>1)fwrite(&frame,sizeof frame,1,stdout);
        else printf("Weather: JSON, age, USB, overrides and 7 skies OK. %d voice phrases, mute/restore, PWM, lock across reboot, no touch/voice wake, BOOT only, 120 audio/backlight restores, travel block OK\n",phraseCount);
    }
}
