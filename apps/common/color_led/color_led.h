#ifndef COLOR_LED_HEADER
#define COLOR_LED_HEADER

#include "app_config.h"
#include "device/argb_led.h"
#include "device/rgb_led.h"


typedef enum {
#if COLOR_LED_ARGB_ENABLE
    ARGB_LED_DEVICE,
#endif
#if COLOR_LED_RGB_ENABLE
    RGB_LED_DEVICE,
#endif
    LED_DEVICE,
} led_device_list;

typedef enum {
    COLOR_LED_EFFECT_NULL,
    COLOR_LED_EFFECT_ON,
    COLOR_LED_EFFECT_BREATHE,
    COLOR_LED_EFFECT_RUNNING_LIGHT,
} led_effect_list;

enum {
    // 红色
    COLOR_RED,
    // 绿色
    COLOR_GREEN,
    // 蓝色
    COLOR_BLUE,
    // 青色
    COLOR_CYAN,
    // 紫色
    COLOR_PURPLE,
    // 黄色
    COLOR_YELLOW,
    // 白色
    COLOR_WHITE,
    // 无色
    COLOR_NULL,
};

struct color_led_effect_struct {
    unsigned int effect;
    unsigned int value;
    unsigned char display_color[COLOR_LED_ARGB_NUMBER * 3];
    unsigned char user_color[COLOR_LED_ARGB_NUMBER * 3];
    unsigned char user_mode;
};

struct color_led_device_ops {
    void (*send_cache)(void);
    int (*write_cache)(unsigned char* data);
    void (*enable)(void);
    void (*disable)(void);
};

struct color_led_public {
    unsigned char enable;
    void (*display_handler)(unsigned int);
    void* display_timer;
    unsigned char display_flag;
    // struct color_led_device_ops *device_ops;
};

void color_led_disable();
void color_led_enable();

void color_led_set_effect(unsigned int effect);
void color_led_user_effect(unsigned int effect, unsigned char user_color[COLOR_LED_ARGB_NUMBER * 3], unsigned int value);
void color_led_running_light_config(unsigned int value);
unsigned char color_led_effect_get();
unsigned char color_led_state_get();
#endif

