#pragma once
#include "driver/i2c_master.h"
#include "controls.h"
namespace listener {
void start(i2c_master_bus_handle_t bus,bool on);
breach::Command heard();
int status();
void enable(bool on);
unsigned hits();
}
