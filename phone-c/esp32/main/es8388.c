/* ES8388 register setup, following Everest's user guide and the sequence in
 * Espressif's esp-adf es8388 driver (I2S slave, 16-bit Philips, MCLK = 256 x fs).
 * Not yet tried on hardware: the input pair (LIN1 or LIN2) and the gains are
 * menuconfig settings until the M5Stack module has been measured. */
#include "es8388.h"

#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define ADDR 0x10

enum {
  CONTROL1 = 0x00, CONTROL2 = 0x01, CHIPPOWER = 0x02, ADCPOWER = 0x03, DACPOWER = 0x04,
  MASTERMODE = 0x08, ADCCONTROL1 = 0x09, ADCCONTROL2 = 0x0A, ADCCONTROL3 = 0x0B,
  ADCCONTROL4 = 0x0C, ADCCONTROL5 = 0x0D, ADCCONTROL8 = 0x10, ADCCONTROL9 = 0x11,
  DACCONTROL1 = 0x17, DACCONTROL2 = 0x18, DACCONTROL3 = 0x19, DACCONTROL4 = 0x1A,
  DACCONTROL5 = 0x1B, DACCONTROL16 = 0x26, DACCONTROL17 = 0x27, DACCONTROL20 = 0x2A,
  DACCONTROL21 = 0x2B, DACCONTROL23 = 0x2D, DACCONTROL24 = 0x2E, DACCONTROL25 = 0x2F,
};

static i2c_master_dev_handle_t dev;

static int wr(uint8_t reg, uint8_t val) {
  uint8_t b[2] = {reg, val};
  return i2c_master_transmit(dev, b, 2, 100) == ESP_OK ? 0 : -1;
}

int es8388_init(i2c_master_bus_handle_t bus, int input_lin2, int adc_gain_3db) {
  i2c_device_config_t cfg = {.dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = ADDR, .scl_speed_hz = 100000};
  if (i2c_master_bus_add_device(bus, &cfg, &dev) != ESP_OK) return -1;
  int e = 0;
  e |= wr(DACCONTROL3, 0x04);  /* mute the DAC while setting up */
  e |= wr(CONTROL2, 0x50);
  e |= wr(CHIPPOWER, 0x00);
  e |= wr(MASTERMODE, 0x00);   /* slave: the ESP32 drives MCLK, BCLK and LRCK */
  /* DAC -> LOUT1/ROUT1 (the headphone side of the jack) */
  e |= wr(DACPOWER, 0xC0);
  e |= wr(CONTROL1, 0x12);
  e |= wr(DACCONTROL1, 0x18);  /* 16-bit I2S */
  e |= wr(DACCONTROL2, 0x02);  /* single speed, MCLK/LRCK = 256 */
  e |= wr(DACCONTROL16, 0x00);
  e |= wr(DACCONTROL17, 0x90); /* left DAC to left mixer, 0 dB */
  e |= wr(DACCONTROL20, 0x90);
  e |= wr(DACCONTROL21, 0x80); /* ADC and DAC share LRCK */
  e |= wr(DACCONTROL23, 0x00);
  e |= wr(DACCONTROL4, 0x00);  /* DAC digital volume 0 dB */
  e |= wr(DACCONTROL5, 0x00);
  e |= wr(DACCONTROL24, 0x1E); /* LOUT1 volume, 0 dB */
  e |= wr(DACCONTROL25, 0x1E);
  e |= wr(DACPOWER, 0x3C);     /* power up the DAC and its outputs */
  /* ADC <- LIN1/RIN1 or LIN2/RIN2 (the mic side of the jack) */
  e |= wr(ADCPOWER, 0xFF);
  uint8_t g = (uint8_t)(adc_gain_3db & 0x0F);
  e |= wr(ADCCONTROL1, (uint8_t)(g << 4 | g)); /* PGA gain, 3 dB steps */
  e |= wr(ADCCONTROL2, input_lin2 ? 0x50 : 0x00);
  e |= wr(ADCCONTROL3, 0x02);
  e |= wr(ADCCONTROL4, 0x0C);  /* 16-bit I2S */
  e |= wr(ADCCONTROL5, 0x02);  /* MCLK/LRCK = 256 */
  e |= wr(ADCCONTROL8, 0x00);  /* ADC digital volume 0 dB */
  e |= wr(ADCCONTROL9, 0x00);
  e |= wr(ADCPOWER, 0x09);     /* power up the ADC */
  vTaskDelay(pdMS_TO_TICKS(10));
  e |= wr(DACCONTROL3, 0x00);  /* unmute */
  if (e) printf("es8388: no answer on I2C address 0x10: check SDA/SCL and power\n");
  return e ? -1 : 0;
}
