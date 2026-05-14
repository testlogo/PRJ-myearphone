#ifndef RGB_LED_HEADER
#define RGB_LED_HEADER

#include "app_config.h"
#include "asm/includes.h"


enum {
    RGB_LED_RED_OFFSET = 0,
    RGB_LED_GREEN_OFFSET,
    RGB_LED_BLUE_OFFSET,
    RGB_LED_END,
} ;

struct rgb_led_device_struct {
    unsigned char enable;
    unsigned int pins;
    JL_TIMER_TypeDef* timer;
    unsigned short frequency;
#if defined(CONFIG_CPU_BR23)
    unsigned char channel;
#endif
} ;

struct rgb_led_variable_struct {
    unsigned char color[RGB_LED_END];
} ;
void rgb_led_enable();
void rgb_led_disable();
void rgb_led_send_cache();
void rgb_led_write_cache(unsigned char color[RGB_LED_END]);

#endif

