#pragma once
#include "voice.h"
#include "driver/i2c_master.h"
#include "driver/i2s_std.h"
namespace speaker {
void configure(i2c_master_dev_handle_t io,unsigned volume);
void init(i2c_master_bus_handle_t bus,i2s_chan_handle_t tx);
void volume(unsigned value);
void suspend();
bool play(breach::Cry cry,const breach::Life &pet);
bool sounding();
uint32_t stoppedMs();
bool ready();
unsigned total();
}
