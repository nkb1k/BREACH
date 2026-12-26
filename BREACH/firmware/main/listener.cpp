#include "listener.h"
#include "capture.h"
#include "speaker.h"
#include <atomic>
#include <algorithm>
#include <cstdlib>
#include "esp_timer.h"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "driver/i2s_tdm.h"
#include "esp_codec_dev_defaults.h"
#include "esp_mn_models.h"
#include "esp_mn_speech_commands.h"
#include "model_path.h"

namespace listener {
using namespace breach;
static std::atomic<bool> on{true};
static std::atomic<Command> pending{Command::None};
static std::atomic<int> state{0};
static std::atomic<unsigned> calls{0};
static const char *tag="BREACH";
Command heard(){auto c=pending.exchange(Command::None);return on.load()?c:Command::None;}
int status(){return state.load();}
void enable(bool enabled){on=enabled;pending=Command::None;}
unsigned hits(){return calls.load();}

// ES7210 open powers the mic channels before the codec marks itself enabled.
// If setup fails partway through, enable(false) alone may be a no-op. Use the
// ES7210 stop sequence only on that terminal error path.
static void powerDownOnError(const audio_codec_ctrl_if_t *ctrl){
    uint8_t regs[][2]={{0x47,0xff},{0x48,0xff},{0x49,0xff},{0x4a,0xff},
                       {0x4b,0xff},{0x4c,0xff},{0x40,0xc0},{0x01,0x7f},{0x06,0x07}};
    bool ok=true;
    for(auto &r:regs)if(ctrl->write_reg(ctrl,r[0],1,&r[1],1)!=0)ok=false;
    if(!ok)ESP_LOGE(tag,"cannot confirm ES7210 power down");
}

static bool run(i2c_master_bus_handle_t bus){
    auto list=esp_srmodel_init("model");
    if(!list)return false;
    char *name=esp_srmodel_filter(list,ESP_MN_PREFIX,ESP_MN_CHINESE);
    if(!name)return false;
    auto net=esp_mn_handle_from_name(name);
    if(!net)return false;
    auto data=net->create(name,9000);
    if(!data || net->get_samp_rate(data)!=16000)return false;
    NameGate gate;
    bool commands=false;
    auto select=[&](bool controls){
        net->clean(data);
        if(esp_mn_commands_clear()!=ESP_OK)return false;
        unsigned count=0;
        for(int i=0;i<phraseCount;i++){
            if((vocabulary[i].command!=Command::Call)!=controls)continue;
            if(esp_mn_commands_add(i+1,vocabulary[i].text)!=ESP_OK)return false;
            ++count;
        }
        if(esp_mn_commands_update()!=nullptr)return false;
        net->clean(data);
        net->set_det_threshold(data,controls?commandFloor:nameFloor);
        commands=controls;
        ESP_LOGI(tag,"output listening=%s phrases=%u",commands?"commands":"name",count);
        return true;
    };
    // Validate both dictionaries at boot, before enabling the microphone.
    if(!select(true)||!select(false))return false;
    const int n=net->get_samp_chunksize(data);
    if(n<=0||n>1600)return false;
    auto raw=static_cast<int16_t*>(heap_caps_calloc(n*4,2,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
    auto mono=static_cast<int16_t*>(heap_caps_calloc(n,2,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
    if(!mono||!raw)return false;
    ReplyTail tail{static_cast<int16_t*>(heap_caps_calloc(n*ReplyTail::frames,sizeof(int16_t),MALLOC_CAP_8BIT)),n};
    CaptureGain inputGain;
    i2s_chan_handle_t rx=nullptr,tx=nullptr;
    i2s_chan_config_t channel=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0,I2S_ROLE_MASTER);
    channel.dma_desc_num=7;channel.dma_frame_num=160;
    channel.auto_clear_after_cb=true;
    if(i2s_new_channel(&channel,&tx,&rx)!=ESP_OK)return false;
    i2s_std_config_t out{};
    out.clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(16000);
    out.slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_32BIT,I2S_SLOT_MODE_STEREO);
    out.gpio_cfg.mclk=GPIO_NUM_38;
    out.gpio_cfg.bclk=GPIO_NUM_14;
    out.gpio_cfg.ws=GPIO_NUM_13;
    out.gpio_cfg.dout=GPIO_NUM_45;
    out.gpio_cfg.din=I2S_GPIO_UNUSED;
    if(i2s_channel_init_std_mode(tx,&out)!=ESP_OK)return false;
    i2s_tdm_config_t tdm{};
    tdm.clk_cfg=I2S_TDM_CLK_DEFAULT_CONFIG(16000);
    tdm.slot_cfg=I2S_TDM_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,
        I2S_SLOT_MODE_STEREO,i2s_tdm_slot_mask_t(15));
    tdm.slot_cfg.left_align=false;
    tdm.gpio_cfg.mclk=GPIO_NUM_38;
    tdm.gpio_cfg.bclk=GPIO_NUM_14;
    tdm.gpio_cfg.ws=GPIO_NUM_13;
    tdm.gpio_cfg.din=GPIO_NUM_12;
    tdm.gpio_cfg.dout=I2S_GPIO_UNUSED;
    if(i2s_channel_init_tdm_mode(rx,&tdm)!=ESP_OK)return false;
    if(i2s_channel_enable(tx)!=ESP_OK)return false;
    speaker::init(bus,tx);
    // ES7210 open powers the mic. Defer it while still allowing TX for touch.
    const audio_codec_if_t *adc=nullptr;
    es7210_codec_cfg_t cfg{};
    auto openMic=[&]{
        if(i2c_master_probe(bus,0x41,100)!=ESP_OK)return false;
        audio_codec_i2c_cfg_t i2c{};
        i2c.port=I2C_NUM_1;i2c.addr=0x82;i2c.bus_handle=bus;
        cfg.ctrl_if=audio_codec_new_i2c_ctrl(&i2c);
        if(!cfg.ctrl_if)return false;
        cfg.mic_selected=15;
        adc=es7210_codec_new(&cfg);
        esp_codec_dev_sample_info_t format{};
        format.bits_per_sample=16;format.channel=4;format.channel_mask=1;format.sample_rate=16000;
        if(!adc||adc->set_fs(adc,&format)!=0||adc->set_mic_gain(adc,30)!=0){
            powerDownOnError(cfg.ctrl_if);return false;
        }
        ESP_LOGI(tag,"voice ready model=%s phrases=%u samples=%d",name,phraseCount,n);
        return true;
    };
    int64_t next=0,report=0;
    int peak=0,recent=0,warmup=0,windowPeak=0;
    unsigned chunks=0,readErrors=0;
    bool running=false,blocked=false,micStarted=false;
    int selfPeak=0;
    auto stop=[&]{
        auto rxOff=running?i2s_channel_disable(rx):ESP_OK;
        int micOff=micStarted?adc->enable(adc,false):0;
        for(int i=0;i<2 && micOff!=0;i++)micOff=adc->enable(adc,false);
        if(!micStarted||micOff!=0)powerDownOnError(cfg.ctrl_if);
        ESP_LOGI(tag,"capture stopped rx=%d adc=%d",int(rxOff),micOff);
        running=micStarted=blocked=false;
        gate.reset();tail.reset();inputGain={};pending=Command::None;
        std::fill_n(raw,n*4,0);std::fill_n(mono,n,0);
        peak=recent=windowPeak=selfPeak=0;chunks=readErrors=0;
        net->clean(data);
        return rxOff==ESP_OK && micOff==0;
    };
    for(;;){
        if(!on.load()){
            if(running){
                if(!stop())return false;
                if(commands&&!select(false))return false;
            }
            state=-1;
            vTaskDelay(pdMS_TO_TICKS(70));continue;
        }
        if(!running){
            if(!adc&&!openMic())return false;
            if(i2s_channel_enable(rx)!=ESP_OK)break;
            running=true;
            if(adc->enable(adc,true)!=0)break;
            micStarted=true;
            if(!on.load())continue;
            warmup=8000;recent=0;state=1;
            report=esp_timer_get_time()+5000000;
        }
        size_t got=0;
        auto read=i2s_channel_read(rx,raw,n*8,&got,400);
        if(!on.load())continue;
        if(read!=ESP_OK||got!=size_t(n*8)){
            if((read!=ESP_ERR_TIMEOUT && read!=ESP_OK)||++readErrors>=3)break;
            // Drop discontinuous speech rather than joining fragments.
            net->clean(data);tail.reset();inputGain={};recent=0;
            continue;
        }
        readErrors=0;
        if(warmup>0){warmup-=n;continue;}
        // ES7210 slot 0 is the physical mic. Never send audio to USB or flash.
        int level=0;
        for(int i=0;i<n;i++){
            mono[i]=raw[4*i];level=std::max(level,std::abs(int(mono[i])));
        }
        peak=std::max(peak,level);
        ++chunks;
        auto now=esp_timer_get_time();
        if(now>=report){
            ESP_LOGI(tag,"output audio_frames=%u peak=%d calls=%u commands=%d",chunks,peak,calls.load(),int(commands));
            report=now+5000000;peak=0;chunks=0;
        }
        gate.tick(now);
        if(gate.open()!=commands){
            if(commands)ESP_LOGI(tag,"output window_closed peak=%d",windowPeak);
            if(!select(gate.open()))break;
            recent=0;windowPeak=0;inputGain={};tail.reset();
        }
        if(speaker::sounding()){
            if(!blocked){net->clean(data);selfPeak=0;blocked=true;}
            selfPeak=std::max(selfPeak,level);
            if(commands)tail.push(mono);
            recent=0;inputGain={};continue;
        }
        if(blocked){
            auto delay=uint32_t(now/1000)-speaker::stoppedMs();
            ESP_LOGI(tag,"output mic_ready guard_ms=%u buffered_ms=%d localPeak=%d commands=%d",
                unsigned(delay),tail.used*n/16,selfPeak,int(commands));
            blocked=false;recent=0;gate.afterReply(now);
            // Only command mode gets this pre-roll. Never feed a reply to the
            // wake vocabulary or accept a command from buffered frames alone.
            if(commands&&gate.ready(now)&&on.load()){
                tail.drain([&](int16_t *block){
                    int top=0;
                    for(int i=0;i<n;i++)top=std::max(top,std::abs(int(block[i])));
                    inputGain.apply(block,n,top,true);
                    if(net->detect(data,block)!=ESP_MN_STATE_DETECTING)net->clean(data);
                });
            }else tail.reset();
        }
        if(now<next||(commands&&!gate.ready(now)))continue;
        if(commands)windowPeak=std::max(windowPeak,level);
        recent=level>=(commands?18:24)?35200:std::max(0,recent-n);
        int gain=inputGain.apply(mono,n,level,commands);
        auto result=net->detect(data,mono);
        if(result==ESP_MN_STATE_DETECTED){
            auto r=net->get_results(data);
            if(r && r->num>0){
                int id=r->command_id[0];
                float score=r->prob[0];
                Command cmd=gate.accept(recognize(id,score,recent>0),now);
                ESP_LOGI(tag,"voice key=%d score=%d command=%u mode=%s gain=%d recent=%d",
                    id,int(score*100),unsigned(cmd),commands?"command":"name",gain,int(recent>0));
                if(cmd!=Command::None && on.load()){
                    if(cmd==Command::Call)++calls;
                    recent=0;
                    pending=cmd;
                    next=now+(cmd==Command::Call?450000:560000);
                }
            }
            net->clean(data);
        }else if(result==ESP_MN_STATE_TIMEOUT)net->clean(data);
    }
    stop();
    return false;
}
static void worker(void *bus){
    if(!run(static_cast<i2c_master_bus_handle_t>(bus))){
        ESP_LOGE(tag,"voice offline");state=-2;
    }
    vTaskDelete(nullptr);
}
void start(i2c_master_bus_handle_t bus,bool enabled){
    on=enabled;
    if(xTaskCreatePinnedToCore(worker,"listen",12288,bus,4,nullptr,1)!=pdPASS)state=-2;
}
}
