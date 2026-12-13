/* Everest ES8388 audio codec (on the M5Stack Audio Module), set up over I2C
 * as an I2S slave: 8 kHz, 16-bit, ADC (mouthpiece) and DAC (earpiece). */
#ifndef HP_ES8388_H
#define HP_ES8388_H

#include "driver/i2c_master.h"

int es8388_init(i2c_master_bus_handle_t bus, int input_lin2, int adc_gain_3db);

#endif
