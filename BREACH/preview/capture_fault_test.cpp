#include <cstdint>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <utility>
using esp_err_t=int;using nvs_handle_t=unsigned;
enum {ESP_OK=0,ESP_ERR_INVALID_STATE,ESP_ERR_INVALID_SIZE,ESP_ERR_NVS_NOT_FOUND,ESP_ERR_TIMEOUT,NVS_READWRITE,ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_DATA_NVS};
struct esp_partition_t {unsigned address=0x9000,size=0x4000;};
esp_partition_t part;
auto esp_partition_find_first(int,int,const char*){return &part;}
int nvs_flash_init_partition_ptr(esp_partition_t*){return ESP_OK;}
int nvs_open(const char*,int,unsigned *h){*h=1;return ESP_OK;}
int nvs_get_blob(unsigned,const char*,void*,size_t *sz){*sz=1;return ESP_OK;}
int nvs_set_blob(...){assert(false); return -1;}
uint8_t muted=1;uint16_t output21=0x8a55;
int nvs_get_u8(unsigned,const char*key,uint8_t *v){assert(!strcmp(key,"muted"));*v=muted;return ESP_OK;}
int nvs_get_u16(unsigned,const char*,uint16_t *v){*v=output21;return ESP_OK;}
int nvs_set_u8(unsigned,const char*,uint8_t v){muted=v;return ESP_OK;}
int nvs_set_u16(unsigned,const char*,uint16_t v){output21=v;return ESP_OK;}
int nvs_commit(unsigned){return 0;}
void log_stub(...){}
const char* esp_err_to_name(int){return "";}
#define ESP_LOGI log_stub
#define ESP_LOGW log_stub
#define ESP_LOGE log_stub
#include "diary.h"
using i2c_master_bus_handle_t=void*;using i2c_master_dev_handle_t=void*;
using i2s_chan_handle_t=void*;
#include "speaker.h"
#include "listener.h"
enum {MALLOC_CAP_INTERNAL,MALLOC_CAP_8BIT,I2C_NUM_1,GPIO_NUM_38,GPIO_NUM_14,GPIO_NUM_13,GPIO_NUM_45,GPIO_NUM_12,I2S_GPIO_UNUSED,ESP_MN_PREFIX,ESP_MN_CHINESE,ESP_MN_STATE_DETECTING,ESP_MN_STATE_DETECTED,ESP_MN_STATE_TIMEOUT,pdPASS};
enum Case { COLD_OFF, READ_FAIL, PARTIAL, TIMEOUT, RECOVER, ADC_FAIL, RX_FAIL, DICT_FAIL, MUTING, SET_FAIL };
Case mode;
bool activeRX=false,activeADC=false,activeTX=false;
int reads=0,writes=0,opens=0,waits=0,dict=0;
struct i2s_chan_config_t { int dma_desc_num,dma_frame_num;bool auto_clear_after_cb; };
struct i2s_std_config_t { int clk_cfg;struct {bool left_align;}slot_cfg;struct{int mclk,bclk,ws,din,dout;}gpio_cfg;};
using i2s_tdm_config_t=i2s_std_config_t;
#define I2S_CHANNEL_DEFAULT_CONFIG(...) {}
#define I2S_STD_CLK_DEFAULT_CONFIG(...) 0
#define I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(...) {}
#define I2S_TDM_CLK_DEFAULT_CONFIG(...) 0
#define I2S_TDM_PHILIPS_SLOT_DEFAULT_CONFIG(...) {}
int i2s_new_channel(i2s_chan_config_t*,void**tx,void**rx){*tx=(void*)1;*rx=(void*)2;return 0;}
int i2s_channel_enable(void *ch){if(ch==(void*)2){if(mode==RX_FAIL)return -1;activeRX=true;}else activeTX=true;return 0;}
int i2s_channel_disable(void *ch){assert(ch==(void*)2&&activeRX);activeRX=false;return 0;}
int i2s_channel_read(void *ch,void *buf,int len,size_t *got,int){
 assert(ch==(void*)2&&activeRX&&activeADC);
 ++reads;assert(reads<50);
 memset(buf,1,len);*got=len;
 if(mode==MUTING&&reads==2)listener::enable(false);
 if(mode==PARTIAL|| (mode==RECOVER && reads==2)){*got=len/2;return 0;}
 if(mode==TIMEOUT|| (mode==RECOVER && (reads==1||reads>=4)))return ESP_ERR_TIMEOUT;
 if(mode==DICT_FAIL ||mode==RECOVER||(mode==MUTING&&reads<3))return 0;
 return -1;
}
int i2s_channel_init_std_mode(...){return 0;}int i2s_channel_init_tdm_mode(...){return 0;}
int i2c_master_probe(...){return 0;}
struct audio_codec_i2c_cfg_t{int port,addr;void *bus_handle;};
struct audio_codec_ctrl_if_t{int write_reg(const audio_codec_ctrl_if_t*,int reg,int,void *data,int)const{writes++; if(reg==6&&*static_cast<unsigned char*>(data)==7)activeADC=false;return 0;}}ctrl;
struct es7210_codec_cfg_t{const audio_codec_ctrl_if_t*ctrl_if;int mic_selected;};
struct esp_codec_dev_sample_info_t{int bits_per_sample,channel,channel_mask,sample_rate;};
struct audio_codec_if_t{
 int enable(const audio_codec_if_t*,bool v)const{if(mode==ADC_FAIL)return -1;activeADC=v;return 0;}
 int set_fs(...)const{return mode==SET_FAIL?-1:0;}int set_mic_gain(...)const{return 0;}
}adc;
auto es7210_codec_new(...){++opens;activeADC=true;return &adc;}
auto audio_codec_new_i2c_ctrl(...){return &ctrl;}
namespace speaker{void init(i2c_master_bus_handle_t,void*){assert(activeTX);}bool sounding(){return false;}uint32_t stoppedMs(){return 0;}}
struct Model{
 void* create(...){return this;}
 void clean(...){}
 int get_samp_rate(...){return 16000;}
 int get_samp_chunksize(...){return 512;}
 void set_det_threshold(...){}
 int detect(...){return ESP_MN_STATE_DETECTED;}
 int num=1,command_id[1]={1};float prob[1]={1};
 Model* get_results(...){return this;}
}model;
auto esp_srmodel_init(...){return &model;}
auto esp_srmodel_filter(...){static char name[]="x";return name;}
auto esp_mn_handle_from_name(...){return &model;}
int esp_mn_commands_clear(...){return 0;}
int esp_mn_commands_add(...){return 0;}
void* esp_mn_commands_update(...){++dict;if(mode==DICT_FAIL && dict==3)return &model;return nullptr;}
std::vector<std::pair<void*,size_t>> buffers;
void* heap_caps_calloc(size_t n,size_t b,int){auto mem=calloc(n,b);buffers.push_back({mem,n*b});return mem;}
int64_t esp_timer_get_time(){return 1000000+reads*32000;}
int pdMS_TO_TICKS(int n){return n;}
void vTaskDelay(int){
 ++waits;assert(waits==1&&activeTX&&!activeADC&&!activeRX);
 if(mode==COLD_OFF)assert(opens==0);else assert(mode==MUTING);
 listener::enable(true);
}
void vTaskDelete(...){}
int xTaskCreatePinnedToCore(...){return pdPASS;}
#include "listener.cpp"
int main(){
 Diary d;breach::Life life(42);
 assert(d.open(life)==ESP_ERR_INVALID_STATE&&!d.available());
 breach::Controls c;d.restore(c);assert(c.locked&&!d.listening()&&c.volume==5);
 d.sync(life,31000);
 c.locked=false;d.output(c);d.listen(true);
 assert(d.listening()&&output21==0xa55);
 puts("damaged diary leaves lock/mute settings independently readable and writable");
 for(auto m:{COLD_OFF,READ_FAIL,PARTIAL,TIMEOUT,RECOVER,ADC_FAIL,RX_FAIL,DICT_FAIL,MUTING,SET_FAIL}){
  mode=m;activeTX=false;reads=writes=opens=waits=dict=0;
  listener::enable(m!=COLD_OFF);
  listener::worker(nullptr);
  assert(!activeRX&&!activeADC&&activeTX);
  assert(listener::status()==-2&&listener::heard()==breach::Command::None);
  assert(opens==1);
  for(auto f:buffers){auto bytes=static_cast<uint8_t*>(f.first);assert(std::all_of(bytes,bytes+f.second,[](uint8_t b){return !b;}));free(f.first);}
  buffers.clear();
  if(m==RECOVER)assert(reads==6);
  if(m==DICT_FAIL)assert(dict==3);
  if(m==PARTIAL||m==TIMEOUT)assert(reads==3);
  if(m==COLD_OFF||m==MUTING)assert(waits==1);
  printf("case=%d read=%d waits=%d emergencyWrites=%d OK\n",int(m),reads,waits,writes);
 }
}
