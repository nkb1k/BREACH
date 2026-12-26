#include "speaker.h"
#include <atomic>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "esp_codec_dev_defaults.h"

namespace speaker {
using namespace breach;
static QueueHandle_t queue;
static i2s_chan_handle_t output;
static i2c_master_dev_handle_t expander;
static const audio_codec_if_t *dac;
static std::atomic<unsigned> level{0},count{0};
static std::atomic<bool> active{false},available{false};
static std::atomic<uint32_t> stopped{0};
uint32_t stoppedMs(){return stopped.load();}
static Voice voice;
static int32_t block[2*160];
static const char *tag="BREACH";
void volume(unsigned value){level=std::min(value,5u);}
void configure(i2c_master_dev_handle_t io,unsigned value){expander=io;volume(value);}
bool sounding(){return active.load();}
bool ready(){return available.load();}
unsigned total(){return count.load();}
bool play(Cry cry,const Life &pet){
    if(!ready() || !level || sounding() || cry==Cry::Quiet || cry>=Cry::Count)return false;
    Utterance u{cry,esp_random(),pet.energy,pet.memory.bond};
    return xQueueOverwrite(queue,&u)==pdTRUE;
}
static bool amp(bool enable){
    uint8_t reg=1,state=0;
    if(i2c_master_transmit_receive(expander,&reg,1,&state,1,80)!=ESP_OK)return false;
    uint8_t pair[]={1,uint8_t((state&~2u)|(enable?2u:0u))};
    if(i2c_master_transmit(expander,pair,2,80)!=ESP_OK)return false;
    return i2c_master_transmit_receive(expander,&reg,1,&state,1,80)==ESP_OK && state==pair[1];
}
void suspend(){
    volume(0);
    if(queue)xQueueReset(queue);
    bool off=amp(false);
    if(!off)off=amp(false);
    int muted=dac?dac->mute(dac,true):0;
    ESP_LOGI(tag,"speaker suspended ampOff=%d muted=%d",int(off),int(muted==0));
}
static bool writeBlock(){
    size_t bytes=0;
    return i2s_channel_write(output,block,sizeof block,&bytes,150)==ESP_OK && bytes==sizeof block;
}
static bool silence(){
    std::fill_n(block,320,0);
    // Flush all seven DMA buffers before switching the analogue stage.
    for(int i=0;i<9;i++)if(!writeBlock())return false;
    return true;
}
static bool utter(const Utterance &u){
    voice.begin(u);
    int samples=voice.length();
    if(dac->mute(dac,true)!=0 || !silence())return false;
    if(!level)return true;
    if(!amp(true))return false;
    vTaskDelay(pdMS_TO_TICKS(50));
    if(!level)return true;
    if(dac->mute(dac,false)!=0)return false;
    int gain=0;
    for(int at=0;at<samples;at+=160){
        unsigned requested=level.load();
        constexpr int gainSteps[]={0,12288,24576,36864,51200,65536};
        int target=gainSteps[requested];
        if(!target && !gain)break;
        for(int i=0;i<160;i++){
            // Two 32-bit slots share the four-slot 16-bit microphone clock.
            int32_t pcm=voice.sample();
            gain+=std::clamp(target-gain,-128,128);
            block[2*i]=block[2*i+1]=pcm*gain;
        }
        if(!writeBlock())return false;
    }
    if(!silence() || dac->mute(dac,true)!=0)return false;
    vTaskDelay(pdMS_TO_TICKS(40));
    return true;
}
static void worker(void*){
    Utterance u{};
    for(;;){
        if(xQueueReceive(queue,&u,portMAX_DELAY)!=pdTRUE || !level)continue;
        active=true;
        bool ok=utter(u);
        bool off=amp(false);
        if(!off)off=amp(false);
        stopped=uint32_t(esp_timer_get_time()/1000);
        if(ok && off)++count;
        else {dac->mute(dac,true);available=false;}
        ESP_LOGI(tag,"sound=%s volume=%u ok=%d ampOff=%d played=%u",cryName(u.cry),level.load(),ok,off,count.load());
        // The DAC has been drained and muted for 40 ms already. One more mic
        // frame covers residual switching noise after the amplifier turns off.
        vTaskDelay(pdMS_TO_TICKS(32));active=false;
    }
}
static bool setup(i2c_master_bus_handle_t bus,i2s_chan_handle_t tx){
    output=tx;
    if(!output||!expander||!amp(false))return false;
    if(i2c_master_probe(bus,ES8311_CODEC_DEFAULT_ADDR>>1,100)!=ESP_OK)return false;
    audio_codec_i2c_cfg_t control{};
    control.port=I2C_NUM_1;control.addr=ES8311_CODEC_DEFAULT_ADDR;control.bus_handle=bus;
    es8311_codec_cfg_t cfg{};
    cfg.ctrl_if=audio_codec_new_i2c_ctrl(&control);
    cfg.gpio_if=audio_codec_new_gpio();
    cfg.codec_mode=ESP_CODEC_DEV_WORK_MODE_DAC;
    cfg.use_mclk=true;cfg.pa_pin=-1;
    cfg.hw_gain.pa_voltage=5.f;cfg.hw_gain.codec_dac_voltage=3.3f;
    if(!cfg.ctrl_if||!cfg.gpio_if)return false;
    dac=es8311_codec_new(&cfg);
    if(!dac)return false;
    esp_codec_dev_sample_info_t fmt{};
    fmt.bits_per_sample=16;fmt.channel=2;fmt.sample_rate=16000;
    if(dac->set_fs(dac,&fmt)!=0||dac->enable(dac,true)!=0||
       dac->mute(dac,true)!=0||dac->set_vol(dac,-18.f)!=0)return false;
    queue=xQueueCreate(1,sizeof(Utterance));
    voice.init();
    return queue && xTaskCreatePinnedToCore(worker,"chirp",5120,nullptr,5,nullptr,1)==pdPASS;
}
void init(i2c_master_bus_handle_t bus,i2s_chan_handle_t tx){
    available=setup(bus,tx);
    ESP_LOGI(tag,"speaker ready=%d volume=%u",int(ready()),level.load());
}
}
