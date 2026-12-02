#ifndef _BOARD_CONFIG_H_
#define _BOARD_CONFIG_H_

// OpenCat DIY robot dog: ESP32-S3-DevKitC-1 (N16R8)
// Audio wiring matches bread-compact-wifi (INMP441 + MAX98357A, simplex I2S).
// OpenCat itself uses I2C 8/9, GPIO 1/2/10/11/12/14/17/18 (see src/OpenCat.h, DIY_S3_PCA9685).

#include <driver/gpio.h>

#define AUDIO_INPUT_SAMPLE_RATE  16000
#define AUDIO_OUTPUT_SAMPLE_RATE 24000

#define AUDIO_I2S_MIC_GPIO_WS   GPIO_NUM_4
#define AUDIO_I2S_MIC_GPIO_SCK  GPIO_NUM_5
#define AUDIO_I2S_MIC_GPIO_DIN  GPIO_NUM_6
#define AUDIO_I2S_SPK_GPIO_DOUT GPIO_NUM_7
#define AUDIO_I2S_SPK_GPIO_BCLK GPIO_NUM_15
#define AUDIO_I2S_SPK_GPIO_LRCK GPIO_NUM_16

#define BUILTIN_LED_GPIO        GPIO_NUM_48  // DevKitC-1 v1.0 RGB LED (v1.1 boards: GPIO_NUM_38)
#define BOOT_BUTTON_GPIO        GPIO_NUM_0

// 2S Li-ion pack, as measured by OpenCat on GPIO 1
#define BATTERY_EMPTY_VOLTAGE   6.8f
#define BATTERY_FULL_VOLTAGE    8.4f
#define BATTERY_ABSENT_VOLTAGE  4.8f  // below this OpenCat assumes USB power only

#endif // _BOARD_CONFIG_H_
