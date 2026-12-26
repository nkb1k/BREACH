#pragma once
#include "breach.h"
#include "controls.h"
#include <cstring>
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_partition.h"
#include "esp_log.h"

// One versioned blob. NVS checks integrity and handles page rotation.
// Never erase a partition on init failure, and never touch legacy OTA metadata.
class Diary {
    struct Entry {
        uint32_t version=8;
        uint32_t shelf=0;
        breach::Memory memory;
    };
    esp_partition_t area{};
    nvs_handle_t handle=0;
    Entry saved{};
    breach::Studio lastStudio{};
    breach::Keeps lastKeeps{};
    breach::Habits lastHabits{};
    int64_t nextWrite=0;
    // A damaged diary must not override a valid screen lock or mic preference.
    bool settingsReady=false;
    bool ready=false;
public:
    esp_err_t open(breach::Life &s){
        const auto *nvs=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_DATA_NVS,"nvs");
        if(!nvs || nvs->address!=0x9000 || nvs->size<0x4000)return ESP_ERR_INVALID_SIZE;
        area=*nvs;
        area.size=0x4000; // Shared extent of the original and BREACH partition maps.
        esp_err_t err=nvs_flash_init_partition_ptr(&area);
        if(err!=ESP_OK)return err;
        err=nvs_open("breach08",NVS_READWRITE,&handle);
        if(err!=ESP_OK)return err;
        settingsReady=true;
        Entry entry{};
        size_t size=sizeof entry;
        err=nvs_get_blob(handle,"diary",&entry,&size);
        if(err==ESP_OK){
            if(size!=sizeof entry || entry.version!=8 || !entry.memory.valid() ||
               !breach::Keepsakes::validShelf(entry.shelf))return ESP_ERR_INVALID_STATE;
            saved=entry;
            s.memory=entry.memory;
            s.loot.shelf=entry.shelf;
            s.trust=s.memory.trustBase();
        }else if(err!=ESP_ERR_NVS_NOT_FOUND)return err;
        // Keep the original version-8 diary readable by 015.
        size=sizeof lastStudio;
        if(nvs_get_blob(handle,"studio16",&lastStudio,&size)!=ESP_OK ||
           size!=sizeof lastStudio||!lastStudio.valid())lastStudio={};
        s.studio=lastStudio;
        s.studio.restore(s.loot.shelf);
        size=sizeof lastKeeps;
        if(nvs_get_blob(handle,"home20",&lastKeeps,&size)!=ESP_OK ||
           size!=sizeof lastKeeps||!lastKeeps.valid())lastKeeps={};
        s.home.keeps=lastKeeps;
        for(int i=3;i>=0;--i)s.home.keeps.remember((s.loot.shelf>>(i*8))&255);
        size=sizeof lastHabits;
        if(nvs_get_blob(handle,"habits27",&lastHabits,&size)!=ESP_OK ||
           size!=sizeof lastHabits || !lastHabits.valid())lastHabits={};
        s.home.play.saved=lastHabits;
        ready=true;
        return ESP_OK;
    }
    void sync(const breach::Life &s,int64_t ms){
        if(!ready || ms<nextWrite)return;
        Entry entry{8,s.loot.shelf,s.memory};
        bool changed=std::memcmp(&lastStudio,&s.studio,sizeof lastStudio)!=0;
        bool room=std::memcmp(&lastKeeps,&s.home.keeps,sizeof lastKeeps)!=0;
        auto &habits=s.home.play.saved;
        bool learned=std::memcmp(&habits,&lastHabits,sizeof habits)!=0;
        if(!learned && !room && !changed && saved.shelf==entry.shelf && saved.memory.interactions==entry.memory.interactions &&
            saved.memory.summary()==entry.memory.summary() &&
            std::equal(saved.memory.likes,saved.memory.likes+8,entry.memory.likes))return;
        esp_err_t err=nvs_set_blob(handle,"diary",&entry,sizeof entry);
        if(err==ESP_OK&&changed)err=nvs_set_blob(handle,"studio16",&s.studio,sizeof s.studio);
        if(err==ESP_OK&&room)err=nvs_set_blob(handle,"home20",&s.home.keeps,sizeof lastKeeps);
        if(err==ESP_OK&&learned)err=nvs_set_blob(handle,"habits27",&habits,sizeof habits);
        if(err==ESP_OK)err=nvs_commit(handle);
        nextWrite=ms+15000;
        if(err==ESP_OK){saved=entry;lastStudio=s.studio;lastKeeps=s.home.keeps;lastHabits=habits;}
        ESP_LOGI("BREACH","memory saved=%s interactions=%u shelf=%08x",esp_err_to_name(err),
                 unsigned(saved.memory.interactions),unsigned(saved.shelf));
        if(err!=ESP_OK)ready=false;
    }
    bool available() const {return ready;}
    bool listening() const {
        uint8_t muted=0;
        if(settingsReady)nvs_get_u8(handle,"muted",&muted);
        return muted==0;
    }
    void listen(bool on){
        if(settingsReady && nvs_set_u8(handle,"muted",!on)==ESP_OK)nvs_commit(handle);
    }
    void restore(breach::Controls &c)const{
        if(!settingsReady)return;
        uint16_t value=0;
        if(nvs_get_u16(handle,"output21",&value)!=ESP_OK || !c.restore(value)){
            uint8_t old=1;
            if(nvs_get_u8(handle,"replyVol",&old)==ESP_OK && old<=2){
                c.volume=old==2?5:old*2;
                if(c.volume)c.previous=c.volume;
            }
        }
    }
    void output(const breach::Controls &c){
        if(!settingsReady)return;
        auto err=nvs_set_u16(handle,"output21",c.packed());
        if(err==ESP_OK)err=nvs_commit(handle);
        if(err!=ESP_OK)ESP_LOGW("BREACH","settings save %s",esp_err_to_name(err));
    }
};
