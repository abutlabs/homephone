/* The handset on the ESP32: the ES8388 codec over I2S, 8 kHz, 20 ms frames.
 * The shared part (tones, jitter buffer, sending the mic) is posix/audio_common.c. */
#include <stdio.h>
#include <string.h>

#include "audio.h"
#include "driver/i2c_master.h"
#include "driver/i2s_std.h"
#include "es8388.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hp_g711.h"
#include "sdkconfig.h"

static i2s_chan_handle_t tx, rx;
static hp_tone_gen pips = {HP_TONE_PIPS, 0};
static int mock;

static void task(void *arg) {
  (void)arg;
  int16_t mic[HP_FRAME], ear[HP_FRAME];
  size_t n;
  TickType_t last = xTaskGetTickCount();
  for (;;) {
    if (mock) {
      hp_tone_fill(&pips, mic, HP_FRAME);
      audio_step(mic, ear);
      vTaskDelayUntil(&last, pdMS_TO_TICKS(20));
      continue;
    }
    /* Reading paces the loop: the codec delivers 160 samples every 20 ms. */
    if (i2s_channel_read(rx, mic, sizeof mic, &n, portMAX_DELAY) != ESP_OK) continue;
    audio_step(mic, ear);
    i2s_channel_write(tx, ear, sizeof ear, &n, portMAX_DELAY);
  }
}

int audio_start(const char *hint, int use_mock) {
  (void)hint;
  mock = use_mock;
  if (!mock) {
    i2c_master_bus_config_t bus_cfg = {
        .i2c_port = I2C_NUM_0, .sda_io_num = CONFIG_HP_PIN_I2C_SDA, .scl_io_num = CONFIG_HP_PIN_I2C_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7, .flags.enable_internal_pullup = true};
    i2c_master_bus_handle_t bus;
    if (i2c_new_master_bus(&bus_cfg, &bus) != ESP_OK) return -1;

    i2s_chan_config_t chan = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    chan.dma_frame_num = HP_FRAME;
    if (i2s_new_channel(&chan, &tx, &rx) != ESP_OK) return -1;
    i2s_std_config_t std = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(HP_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
        .gpio_cfg = {.mclk = CONFIG_HP_PIN_I2S_MCLK, .bclk = CONFIG_HP_PIN_I2S_BCLK, .ws = CONFIG_HP_PIN_I2S_WS,
                     .dout = CONFIG_HP_PIN_I2S_DOUT, .din = CONFIG_HP_PIN_I2S_DIN},
    };
    std.clk_cfg.mclk_multiple = I2S_MCLK_MULTIPLE_256; /* 2.048 MHz, what the ES8388 expects */
    if (i2s_channel_init_std_mode(tx, &std) != ESP_OK || i2s_channel_init_std_mode(rx, &std) != ESP_OK) return -1;
    i2s_channel_enable(tx);
    i2s_channel_enable(rx);
#ifdef CONFIG_HP_CODEC_INPUT_LIN2
    int lin2 = 1;
#else
    int lin2 = 0;
#endif
    if (es8388_init(bus, lin2, CONFIG_HP_CODEC_ADC_GAIN) != 0) return -1;
  }
  return xTaskCreatePinnedToCore(task, "audio", 6144, NULL, 10, NULL, 1) == pdPASS ? 0 : -1;
}

void audio_stop(void) {}
