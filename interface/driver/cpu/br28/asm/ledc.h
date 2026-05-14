#ifndef ASM_LEDC_H
#define ASM_LEDC_H

#include "typedef.h"

enum ledc_time_unit {
    t_42ns = 0,
    t_84ns,
    t_167ns,
    t_333ns,
    t_667ns,
    t_1333ns,
    t_2667ns,
    t_5333ns,
};

typedef void (*ledc_cb_t)(void *priv);

struct ledc_platform_data {
    int index;
    int port;
    int idle_level;
    int out_inv;
    int bit_inv;
    enum ledc_time_unit t_unit;
    int t1h_cnt;
    int t1l_cnt;
    int t0h_cnt;
    int t0l_cnt;
    int t_rest_cnt;
    ledc_cb_t cbfun;
};

#define LEDC_PLATFORM_DATA_BEGIN(name) const struct ledc_platform_data name = {
#define LEDC_PLATFORM_DATA_END() };

void ledc_init(const struct ledc_platform_data *arg);
void ledc_uninit(const struct ledc_platform_data *arg);
void ledc_rgb_to_buf(u8 r, u8 g, u8 b, u8 *buf, int idx);
void ledc_send_rgbbuf_isr(u8 index, u8 *rgbbuf, u32 led_num, u16 again_cnt);

#endif
