
#ifndef ARGB_LED_HEADER
#define ARGB_LED_HEADER
#include "app_config.h"

#define  ARGB_DATA_LITE_MODE            1

#if ARGB_DATA_LITE_MODE
#define ARGB_SEND_HIGH                  0x0f
#define ARGB_SEND_LOW                   0x01
#else
#define ARGB_SEND_HIGH                  0xff00
#define ARGB_SEND_LOW                   0xe000
#endif

#define ARGB_LED_RED_OFFSET             (COLOR_LED_ARGB_NUMBER*1)
#define ARGB_LED_GREEN_OFFSET           (COLOR_LED_ARGB_NUMBER*0)
#define ARGB_LED_BLUE_OFFSET            (COLOR_LED_ARGB_NUMBER*2)

// struct color_led_device_ops * argb_led_ops_get();
void argb_led_enable();
void argb_led_disable();
void argb_led_send_cache();
void argb_led_send_cache_blocking();
void argb_led_write_cache(unsigned char data[COLOR_LED_ARGB_NUMBER * 3]);
#endif

