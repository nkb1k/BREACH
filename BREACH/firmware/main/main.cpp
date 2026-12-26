// Lichuang Dev S3. Match the project's existing ST7789 orientation and PCA9557 pinout.
#include "crossing.h"
#include "tilt.h"
#include "touch_view.h"
#include "diary.h"
#include "listener.h"
#include "speaker.h"
#include "repertoire.h"
#include "driver/usb_serial_jtag.h"
#include "driver/usb_serial_jtag_vfs.h"
#include <cstdio>
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "feedback.h"
#include "driver/i2c_master.h"
#include "driver/spi_master.h"
#include "esp_attr.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

namespace {
constexpr int stripRows=8;
static_assert(breach::H%stripRows==0);
breach::Frame frame;
Tilt tilt;
DMA_ATTR uint16_t strip[2*stripRows][2*breach::W];
SemaphoreHandle_t done;
esp_lcd_panel_handle_t lcd;
i2c_master_dev_handle_t touch;
i2c_master_bus_handle_t bus;
i2c_master_dev_handle_t expander;
unsigned touchErrors=0;
uint8_t csLevels=0;

i2c_master_dev_handle_t addDevice(i2c_master_bus_handle_t bus, uint8_t addr){
    i2c_device_config_t cfg{};
    cfg.dev_addr_length=I2C_ADDR_BIT_LEN_7;
    cfg.device_address=addr;
    cfg.scl_speed_hz=400000;
    i2c_master_dev_handle_t dev;
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus,&cfg,&dev));
    return dev;
}
void writeReg(i2c_master_dev_handle_t dev,uint8_t reg,uint8_t value) {
    uint8_t data[]={reg,value};
    ESP_ERROR_CHECK(i2c_master_transmit(dev,data,2,100));
}
uint8_t readReg(i2c_master_dev_handle_t dev,uint8_t reg){
    uint8_t value=0;
    ESP_ERROR_CHECK(i2c_master_transmit_receive(dev,&reg,1,&value,1,100));
    return value;
}
bool finished(esp_lcd_panel_io_handle_t,esp_lcd_panel_io_event_data_t*,void*){
    BaseType_t wake=pdFALSE;
    xSemaphoreGiveFromISR(done,&wake);
    return wake==pdTRUE;
}
void setBacklight(unsigned duty){
    static bool configured=false;
    if(!configured){
        ledc_timer_config_t timer{};
        timer.speed_mode=LEDC_LOW_SPEED_MODE;timer.timer_num=LEDC_TIMER_0;
        timer.duty_resolution=LEDC_TIMER_10_BIT;timer.freq_hz=16000;timer.clk_cfg=LEDC_AUTO_CLK;
        ESP_ERROR_CHECK(ledc_timer_config(&timer));
        ledc_channel_config_t channel{};
        channel.gpio_num=GPIO_NUM_42;channel.speed_mode=timer.speed_mode;
        channel.channel=LEDC_CHANNEL_0;channel.timer_sel=timer.timer_num;
        channel.duty=duty;
        ESP_ERROR_CHECK(ledc_channel_config(&channel));
        configured=true;
        return;
    }
    // app_main is the sole writer. The combined operation in IDF 5.5 requires
    // the fade service, which this board doesn't install for static PWM.
    esp_err_t result=ESP_FAIL;
    for(int retry=0;retry<2 && result!=ESP_OK;++retry){
        result=ledc_set_duty(LEDC_LOW_SPEED_MODE,LEDC_CHANNEL_0,duty);
        if(result==ESP_OK)result=ledc_update_duty(LEDC_LOW_SPEED_MODE,LEDC_CHANNEL_0);
    }
    ESP_LOGI("BREACH","output backlight_target=%u status=%s",duty,esp_err_to_name(result));
}
void initBoard(){
    ESP_ERROR_CHECK(gpio_set_direction(GPIO_NUM_42,GPIO_MODE_OUTPUT));
    ESP_ERROR_CHECK(gpio_set_level(GPIO_NUM_42,1)); // Inverted backlight
    ESP_ERROR_CHECK(gpio_set_direction(GPIO_NUM_0,GPIO_MODE_INPUT));
    ESP_ERROR_CHECK(gpio_set_pull_mode(GPIO_NUM_0,GPIO_PULLUP_ONLY));
    i2c_master_bus_config_t cfg{};
    cfg.i2c_port=I2C_NUM_1;
    cfg.sda_io_num=GPIO_NUM_1;
    cfg.scl_io_num=GPIO_NUM_2;
    cfg.clk_source=I2C_CLK_SRC_DEFAULT;
    cfg.glitch_ignore_cnt=7;
    cfg.flags.enable_internal_pullup=true;
    ESP_ERROR_CHECK(i2c_new_master_bus(&cfg,&bus));
    auto io=addDevice(bus,0x19);
    expander=io;
    // CS high, amplifier disabled, camera powered down.
    writeReg(io,1,0x05);
    writeReg(io,3,0xf8);
    vTaskDelay(pdMS_TO_TICKS(150));
    csLevels=(readReg(io,0)&1)<<1;
    spi_bus_config_t spi{};
    spi.mosi_io_num=40;
    spi.miso_io_num=-1;
    spi.sclk_io_num=41;
    spi.quadwp_io_num=-1;
    spi.quadhd_io_num=-1;
    spi.max_transfer_sz=sizeof(strip);
    ESP_ERROR_CHECK(spi_bus_initialize(SPI3_HOST,&spi,SPI_DMA_CH_AUTO));
    done=xSemaphoreCreateBinary();
    ESP_ERROR_CHECK(done?ESP_OK:ESP_ERR_NO_MEM);
    esp_lcd_panel_io_spi_config_t panelIO{};
    panelIO.dc_gpio_num=39;
    panelIO.cs_gpio_num=-1;
    panelIO.pclk_hz=40000000;
    panelIO.spi_mode=2;
    panelIO.trans_queue_depth=4;
    panelIO.lcd_cmd_bits=8;
    panelIO.lcd_param_bits=8;
    panelIO.on_color_trans_done=finished;
    esp_lcd_panel_io_handle_t handle;
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(SPI3_HOST,&panelIO,&handle));
    esp_lcd_panel_dev_config_t panel{};
    panel.reset_gpio_num=-1;
    panel.rgb_ele_order=LCD_RGB_ELEMENT_ORDER_RGB;
    panel.bits_per_pixel=16;
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(handle,&panel,&lcd));
    // Follow Lichuang's BSP: keep CS inactive during panel_reset, then
    // select the panel via the expander before issuing SLPOUT.
    ESP_ERROR_CHECK(esp_lcd_panel_reset(lcd));
    writeReg(io,1,readReg(io,1)&0xfe);
    vTaskDelay(pdMS_TO_TICKS(10));
    csLevels|=readReg(io,0)&1;
    ESP_ERROR_CHECK(esp_lcd_panel_init(lcd));
    vTaskDelay(pdMS_TO_TICKS(50));
    ESP_ERROR_CHECK(esp_lcd_panel_invert_color(lcd,true));
    ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(lcd,true));
    ESP_ERROR_CHECK(esp_lcd_panel_mirror(lcd,true,false));
    if(i2c_master_probe(bus,0x38,50)==ESP_OK)touch=addDevice(bus,0x38);
    else ESP_LOGW("BREACH","No FT5x06, use BOOT after startup");
}
breach::Input sampleInput(){
    if(!gpio_get_level(GPIO_NUM_0))return {-1,true};
    if(!touch)return {};
    // Match the original FT5x06 mirror-X then swap-XY transform.
    uint8_t reg=2,buf[5]{};
    if(i2c_master_transmit_receive(touch,&reg,1,buf,sizeof(buf),12)!=ESP_OK){
        ++touchErrors;
        return {};
    }
    int points=buf[0]&15;
    int column=((buf[3]&15)<<8)|buf[4];
    if(points<1||points>5||column>320)return {};
    int rawX=((buf[1]&15)<<8)|buf[2];
    return {column/2,false,rawX<=240?(240-rawX)/2:-1};
}
// Parse only bounded, complete control lines. Normal IDF logs remain on TX.
void pollHost(breach::Crossing &link,breach::Life &life){
    static char line[64];
    static unsigned used=0;
    char buf[128];
    int count=usb_serial_jtag_read_bytes(buf,sizeof(buf),0);
    for(int i=0;i<count;i++){
        if(buf[i]=='\n'){
            if(used<sizeof(line)){
                line[used]=0;
                unsigned peer,id,value;
                char cmd,extra;
                if(sscanf(line,"X3 %8x %8x %c%c",&peer,&id,&cmd,&extra)==3)
                    link.receive(peer,id,cmd);
                else if(sscanf(line,"X3 %8x %8x %c %8x%c",&peer,&id,&cmd,&value,&extra)==4){
                    link.gift(life,peer,id,cmd,value);
                }
            }
            used=0;
        }else if(used<sizeof(line))line[used++]=buf[i];
    }
}
void present(){
    // 2x nearest-neighbour expansion; never reuse the strip while DMA owns it.
    for(int y=0;y<breach::H;y+=stripRows){
        for(int j=0;j<stripRows;++j){
            for(int x=0;x<breach::W;++x){
                uint16_t c=__builtin_bswap16(frame.pixels[y+j][x]);
                strip[2*j][2*x]=strip[2*j][2*x+1]=c;
                strip[2*j+1][2*x]=strip[2*j+1][2*x+1]=c;
            }
        }
        ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(lcd,0,2*y,2*breach::W,2*(y+stripRows),strip));
        if(y==32 || y==72)tilt.poll();
        ESP_ERROR_CHECK(xSemaphoreTake(done,pdMS_TO_TICKS(200))?ESP_OK:ESP_ERR_TIMEOUT);
    }
}
}

extern "C" void app_main(){
    initBoard();
    usb_serial_jtag_driver_config_t usb=USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&usb));
    usb_serial_jtag_vfs_use_driver();
    if(!tilt.begin(bus))ESP_LOGW("BREACH","IMU unavailable, fixed view");
    breach::View shown{};
    float resetHold=0;
    breach::Crossing link(esp_random());
    int64_t sent=-1000000;
    const int64_t start=esp_timer_get_time();
    int64_t previous=start;
    static breach::Life life(esp_random());
    tilt.attach(life.home.gesture);
    static Diary diary;
    const auto opened=diary.open(life);
    bool listen=diary.listening(),moon=false;
    breach::Controls controls;
    diary.restore(controls);
    auto &volume=controls.volume;
    int64_t saveAt=0;
    speaker::configure(expander,controls.output());
    bool audioStarted=false;
    breach::Repertoire repertoire;
    float volumeHold=0;
    float hold=0;
    ESP_LOGI("BREACH","memory open=%s interactions=%u shelf=%08x",esp_err_to_name(opened),
             unsigned(life.memory.interactions),unsigned(life.loot.shelf));
    int64_t reportStart=start;
    unsigned frames=0;
    bool first=true;
    for(;;){
        const int64_t tick=esp_timer_get_time();
        const int64_t now=(tick-start)/1000;
        const auto choice=life.choices;
        const char phase=link.phase;
        pollHost(link,life);
        tilt.poll();
        auto raw=sampleInput();
        auto before=controls;
        auto cmd=listener::heard();
        if(cmd==breach::Command::Call && !controls.locked)link.call();
        if(!controls.locked)link.speak(life,cmd);
        controls.apply(cmd);
        float dt=float(tick-previous)*.000001f;
        if(controls.block(raw.x>=0,raw.button,dt)){
            raw={};resetHold=hold=volumeHold=0;moon=false;
        }
        static bool drag=false;
        static int startX=0;
        auto &play=life.home.play;
        auto ball=shown.point(play.ball,103,4+play.bounce);
        if(raw.x<0||controls.locked||link.phase!='H')drag=false;
        else if(!drag&&std::abs(raw.x-ball.x)<9&&std::abs(raw.y-ball.y)<8){
            drag=true;startX=raw.x;play.rise=85;
        }
        if(drag){
            if(raw.x-startX>=23)link.play(life,breach::Trip::Ball);
            else play.ball=std::clamp(float(raw.x),33.f,133.f);
            raw={};
        }
        auto input=breach::unproject(raw,shown,&life);
        if(raw.x>=0 && (resetHold>0 || (raw.y>=0&&raw.y<8&&raw.x>=52&&raw.x<=108))){
            if(resetHold<.8f && resetHold+dt>=.8f)tilt.center();
            resetHold+=dt;
            input={};
        }else resetHold=0;
        if(input.x<0){
            if(volumeHold>0 && volumeHold<.85f && volume)speaker::play(repertoire.sample(),life);
            volumeHold=hold=0;moon=false;
        }
        else if(volumeHold || (raw.x<28 && raw.y>=98 && !hold)){
            if(volumeHold<.85f && volumeHold+dt>=.85f){
                if(volume>=5)controls.apply(breach::Command::Mute);
                else{
                    volume=volume<2?2:5;controls.previous=volume;
                    controls.indicator=breach::Command::Louder;controls.feedback=1.55f;
                }
            }
            volumeHold+=dt;
            input={};
        }
        else if(hold || moon || (input.x>=14&&input.x<=46&&input.y>=25&&input.y<=48)){
            hold+=dt;
            if(!moon && hold>=1.1f){
                moon=true;listen=!listen;listener::enable(listen);diary.listen(listen);
            }
            input={};
        }else hold=0;
        if(before.volume!=volume||before.brightness!=controls.brightness)saveAt=now+800;
        if(saveAt && now>=saveAt){diary.output(controls);saveAt=0;}
        if(before.locked!=controls.locked){
            if(controls.locked){
                listener::enable(false);
                speaker::suspend();
            }else{
                speaker::volume(controls.output());
                if(audioStarted)listener::enable(controls.listening(listen));
            }
            diary.output(controls);saveAt=0;
        }else if(before.volume!=volume)speaker::volume(controls.output());
        if(!first && before.duty()!=controls.duty() && (controls.locked||!before.locked))
            setBacklight(controls.duty());
        if(before.locked!=controls.locked || cmd!=breach::Command::None)
            ESP_LOGI("BREACH","control=%u volume=%u brightness=%u locked=%d",unsigned(cmd),volume,controls.brightness,int(controls.locked));
        life.mic=listener::status();
        life.speakerLevel=speaker::ready()?(controls.output()>2?2:int(controls.output()>0)):-1;
        life.singing=speaker::sounding();
        auto reply=life.reply;
        link.locked=controls.locked;
        auto oldJam=play.jam;
        bool wasDone=life.home.done;
        link.tick(life,dt,input);
        if((!oldJam&&play.jam>0)||(oldJam<5&&play.jam>=5))
            ESP_LOGI("BREACH","play27 parcel jam=%d pull=%d",int(100*play.jam),int(100*play.pull));
        if(!wasDone&&life.home.done)
            ESP_LOGI("BREACH","play27 performed=%s theme=%u station=%u growth=%u outfit=%u",life.name(),
                unsigned(play.saved.theme),life.station(),unsigned(play.saved.growth),unsigned(play.saved.costume));
        if(phase!=link.phase || choice!=life.choices)
            ESP_LOGI("BREACH","play27 phase=%c trip=%u act=%s station=%u stage=%u jam=%d",
                link.phase,unsigned(play.trip),life.name(),life.station(),life.stage(),int(play.jam*100));
        auto sound=repertoire.choose(life,link.phase,reply,choice!=life.choices,input);
        if(sound!=breach::Cry::Quiet)speaker::play(sound,life);
        if(life.reply!=reply && life.reply!=breach::Reply::None)
            ESP_LOGI("BREACH","answer=%s familiar=%u",life.response(),unsigned(life.memory.bond));
        previous=tick;
        if(life.choices!=choice){
            ESP_LOGI("BREACH","action=%s mood=%s x=%d target=%d energy=%d curiosity=%d fear=%d trust=%d",
                life.name(),life.mood(),int(life.x),int(life.target),int(life.energy*100),
                int(life.curiosity*100),int(life.fear*100),int(life.trust*100));
        }
        shown=tilt.view();
        if(!controls.locked||first){
            breach::render(frame,life,link.opening,link.away(),shown);
            breach::feedback(frame,controls);
            present();
            if(before.locked && !first)setBacklight(controls.duty());
            ++frames;
        }
        diary.sync(life,now);
        if(first){
            ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(lcd,true));
            vTaskDelay(pdMS_TO_TICKS(50));
            setBacklight(controls.duty());
            first=false;
        }
        if(!audioStarted&&!controls.locked){
            listener::start(bus,controls.listening(listen));
            audioStarted=true;
        }
        // Grant desktop visibility only after the empty room has reached the LCD.
        if(link.linked() && (phase!=link.phase || tick-sent>=210000)){
            printf("X3 %08x %08x %c %u %u %u %08x %02x %08x %u %d %03x 27 %d %u %u %u %u\n",link.peer,link.trip,link.phase,
                   unsigned(life.energy*100),unsigned(life.stride*100),unsigned(life.clock*100),
                   unsigned(life.loot.shelf),unsigned(life.loot.carry),life.memory.summary(),
                   unsigned(life.memory.interactions),int(diary.available()),life.studio.summary(),int(controls.locked),
                   unsigned(play.trip),unsigned(play.saved.corner),unsigned(play.saved.costume),life.stage());
            sent=tick;
        }
        const int64_t elapsed=esp_timer_get_time()-reportStart;
        if(elapsed>=5000000){
            ESP_LOGI("BREACH","uptime_ms=%u lcd_frames=%u interval_ms=%u touch=%s errors=%u inputs=%u cs=%u->%u spi=40MHz center=%04x action=%s playing=%d shelf=%08x mic=%d calls=%u speaker=%d played=%u",
                     unsigned(now),frames,unsigned(elapsed/1000),touch?"detected":"absent",touchErrors,life.presses,
                     unsigned(csLevels>>1),unsigned(csLevels&1),unsigned(frame.pixels[60][80]),
                     life.name(),int(life.playing()),unsigned(life.loot.shelf),life.mic,listener::hits(),
                     life.speakerLevel,speaker::total());
            ESP_LOGI("BREACH","room=%02x%02x%02x%02x palette=%03x z=%d goal=%d bed_ms=%d seat=%d lamp=%d pulls=%u",
                life.studio.pieces[0],life.studio.pieces[1],life.studio.pieces[2],life.studio.pieces[3],
                life.studio.summary(),int(life.z*100),int(life.goalZ*100),int(life.bedTime*1000),
                int(life.seat*100),int(life.lampOn),life.switches);
            ESP_LOGI("BREACH","home=%d rain=%d synced=%d dream=%u decor=%02x hidden=%d loose=%d flight=%d",
                life.home.time.minute,int(life.home.time.rain()),int(life.home.time.expires>0),
                unsigned(life.home.dream),life.home.keeps.motif,int(life.home.keeps.hidden!=0),
                int(life.home.clutter()),int(life.home.flight*100));
            ESP_LOGI("BREACH","output volume=%u brightness=%u locked=%d pwm=%u sky=%u live=%d",
                volume,controls.brightness,int(controls.locked),unsigned(ledc_get_duty(LEDC_LOW_SPEED_MODE,LEDC_CHANNEL_0)),
                life.home.time.sky(),int(life.home.time.live()));
            tilt.report();
            frames=0;
            reportStart+=elapsed;
        }
        int wait=40-int((esp_timer_get_time()-start)/1000-now);
        vTaskDelay(wait>0?pdMS_TO_TICKS(wait):1);
    }
}
