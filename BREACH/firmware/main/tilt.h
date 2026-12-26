#pragma once
#include "motion.h"
#include "home.h"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

class Tilt {
    i2c_master_dev_handle_t dev=nullptr;
    breach::Motion motion;
    breach::Gesture *gestures=nullptr;
    breach::Axes initialUp{};
    breach::Calibration calibration;
    bool calibrated=false;
    void calibrate(){
        if(!calibration.add(acc,rate))return;
        calibrated=true;
        motion.bias=calibration.bias();
        motion.center(calibration.gravity());
        initialUp=breach::Motion::unit(calibration.gravity());
        ESP_LOGI("BREACH","QMI8658 stable samples=%u bias=%d,%d,%d mdps",calibration.n,
            int(1000*motion.bias.x),int(1000*motion.bias.y),int(1000*motion.bias.z));
    }
    breach::Axes acc{},rate{};
    unsigned errors=0,reads=0,failures=0;
    int64_t last=0;
    int minX=0,maxX=0,minY=0,maxY=0;
    bool write(uint8_t reg,uint8_t val){
        uint8_t data[]{reg,val};
        return i2c_master_transmit(dev,data,2,12)==ESP_OK;
    }
    bool read(uint8_t reg,uint8_t *p,unsigned n){
        return i2c_master_transmit_receive(dev,&reg,1,p,n,12)==ESP_OK;
    }
    bool sample(){
        int16_t v[6];
        if(!read(0x35,reinterpret_cast<uint8_t*>(v),sizeof v))return false;
        acc={v[0]/8192.f,v[1]/8192.f,v[2]/8192.f};
        rate={v[3]/64.f,v[4]/64.f,v[5]/64.f};
        return v[0]||v[1]||v[2];
    }
public:
    bool begin(i2c_master_bus_handle_t bus){
        i2c_device_config_t cfg{};
        cfg.dev_addr_length=I2C_ADDR_BIT_LEN_7;cfg.scl_speed_hz=400000;
        cfg.device_address=0x6a;
        if(i2c_master_probe(bus,cfg.device_address,20)!=ESP_OK ||
           i2c_master_bus_add_device(bus,&cfg,&dev)!=ESP_OK)return false;
        uint8_t id=0;
        if(!read(0,&id,1)||id!=5||!write(0x60,0xb0))return false;
        vTaskDelay(pdMS_TO_TICKS(150));
        // QMI8658, auto-increment, +/-4 g and +/-512 dps at 250 Hz.
        // Leave self-test bits low. Some revisions ACK during soft reset
        // before settings stick, so check both control bits and fresh data.
        bool ready=false;
        for(int retry=0;retry<3&&!ready;retry++){
            if(!write(8,0)||!write(2,0x40)||!write(3,0x15)||!write(4,0x55)||!write(8,3))continue;
            vTaskDelay(pdMS_TO_TICKS(120));
            uint8_t regs[9]{},status=0;
            if(!read(0,regs,sizeof regs)||!read(0x2e,&status,1))continue;
            ready=regs[0]==5&&regs[2]==0x40&&regs[3]==0x15&&regs[4]==0x55&&
                  (regs[8]&3)==3&&sample();
            ESP_LOGI("BREACH","imu init=%d id=%02x rev=%02x ctrl=%02x,%02x,%02x,%02x status=%02x ready=%d",
                retry,regs[0],regs[1],regs[2],regs[3],regs[4],regs[8],status,int(ready));
        }
        if(!ready)return false;
        for(int i=0;i<32;i++){
            vTaskDelay(pdMS_TO_TICKS(10));
            if(sample())calibrate();
        }
        if(!calibrated){
            motion.center(acc);
            ESP_LOGI("BREACH","QMI8658 waiting for steady hold");
        }
        last=esp_timer_get_time();
        return true;
    }
    void attach(breach::Gesture &g){gestures=&g;}
    void poll(){
        if(!last)return;
        int64_t now=esp_timer_get_time();
        if(now-last<6500)return;
        float dt=(now-last)*1e-6f;last=now;
        if(!sample()){
            ++errors;
            if(++failures>=6){
                last=0;
                // Drop the last orientation together with the failed sensor.
                if(gestures)*gestures={};
            }
            return;
        }
        ++reads;failures=0;
        if(!calibrated)calibrate();
        else {
            motion.step(acc,rate,dt);
            if(gestures){
                auto a=motion.screen(acc);
                float norm=sqrtf(acc.x*acc.x+acc.y*acc.y+acc.z*acc.z);
                float up=acc.x*initialUp.x+acc.y*initialUp.y+acc.z*initialUp.z;
                auto w=motion.bias;
                float spin=std::max({fabsf(rate.x-w.x),fabsf(rate.y-w.y),fabsf(rate.z-w.z)});
                gestures->sample(a.x,up,spin,fabsf(norm-1),dt);
                gestures->tilt=std::max(gestures->tilt,std::clamp((hypotf(motion.ex,motion.ey)-.08f)*2.5f,0.f,1.f));
            }
        }
    }
    void center(){if(last){motion.center(acc);initialUp=breach::Motion::unit(acc);}}
    breach::View view(){
        auto v=last?motion.view():breach::View::project(0,0);
        minX=std::min(minX,v.back.x);maxX=std::max(maxX,v.back.x);
        minY=std::min(minY,v.back.y);maxY=std::max(maxY,v.back.y);
        return v;
    }
    void report(){
        ESP_LOGI("BREACH","imu=%d reads=%u errors=%u mg=%d,%d,%d up=%d normal=%d backX=%d..%d backY=%d..%d",
            int(last!=0),reads,errors,int(acc.x*1000),int(acc.y*1000),int(acc.z*1000),motion.up,motion.normal,
            minX,maxX,minY,maxY);
        auto o=view().back;
        minX=maxX=o.x;minY=maxY=o.y;
    }
};
