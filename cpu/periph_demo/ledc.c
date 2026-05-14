#ifdef SUPPORT_MS_EXTENSIONS
#pragma bss_seg(".ledc.data.bss")
#pragma data_seg(".ledc.data")
#pragma const_seg(".ledc.text.const")
#pragma code_seg(".ledc.text")
#endif

#include "system/includes.h"
#include "gpio.h"
#include "asm/ledc.h"
#include "clock_manager/clock_manager.h"

#define LEDC_MAX_INDEX 2

static struct {
    const struct ledc_platform_data *pdata;
    u32 port;
    u32 pin;
    u8 *dma_buf;
    u32 buf_len;
} ledc_dev[LEDC_MAX_INDEX];

AT(.volatile_ram_code)
static void ledc_send_bit_high(u32 port, u32 pin_mask, int t1h, int t1l)
{
    volatile int i;
    __PORT(port)->OUT |= pin_mask;
    for (i = 0; i < t1h; i++) {
        asm("nop");
    }
    __PORT(port)->OUT &= ~pin_mask;
    for (i = 0; i < t1l; i++) {
        asm("nop");
    }
}

AT(.volatile_ram_code)
static void ledc_send_bit_low(u32 port, u32 pin_mask, int t0h, int t0l)
{
    volatile int i;
    __PORT(port)->OUT |= pin_mask;
    for (i = 0; i < t0h; i++) {
        asm("nop");
    }
    __PORT(port)->OUT &= ~pin_mask;
    for (i = 0; i < t0l; i++) {
        asm("nop");
    }
}

AT(.volatile_ram_code)
static void ledc_send_byte(u32 port, u32 pin_mask, u8 data, int t1h, int t1l, int t0h, int t0l, int bit_inv, int out_inv)
{
    int i;
    u8 bit;

    if (bit_inv) {
        data = ~data;
    }

    for (i = 7; i >= 0; i--) {
        bit = (data >> i) & 0x01;
        if (out_inv) {
            if (bit) {
                ledc_send_bit_low(port, pin_mask, t0h, t0l);
            } else {
                ledc_send_bit_high(port, pin_mask, t1h, t1l);
            }
        } else {
            if (bit) {
                ledc_send_bit_high(port, pin_mask, t1h, t1l);
            } else {
                ledc_send_bit_low(port, pin_mask, t0h, t0l);
            }
        }
    }
}

AT(.volatile_ram_code)
static void ledc_send_data(u32 port, u32 pin_mask, u8 *data, u32 len, int t1h, int t1l, int t0h, int t0l, int bit_inv, int out_inv)
{
    u32 i;
    local_irq_disable();
    for (i = 0; i < len; i++) {
        ledc_send_byte(port, pin_mask, data[i], t1h, t1l, t0h, t0l, bit_inv, out_inv);
    }
    local_irq_enable();
}

void ledc_init(const struct ledc_platform_data *arg)
{
    int idx = arg->index;
    int port_num = arg->port / 16;
    int pin_num = arg->port % 16;

    if (idx >= LEDC_MAX_INDEX) {
        return;
    }

    ledc_dev[idx].pdata = arg;
    ledc_dev[idx].port = port_num;
    ledc_dev[idx].pin = BIT(pin_num);

    gpio_init(port_num, &(struct gpio_config){
        .pin = BIT(pin_num),
        .mode = PORT_OUTPUT_LOW,
        .hd = PORT_DRIVE_STRENGT_24p0mA,
    });

    if (arg->idle_level) {
        gpio_write(arg->port, 1);
    } else {
        gpio_write(arg->port, 0);
    }

    clock_alloc("ledc", 160 * 1000000);
}

void ledc_uninit(const struct ledc_platform_data *arg)
{
    int idx = arg->index;
    int port_num = arg->port / 16;
    int pin_num = arg->port % 16;

    gpio_deinit(port_num, BIT(pin_num));
    clock_free("ledc");

    if (idx < LEDC_MAX_INDEX) {
        ledc_dev[idx].pdata = NULL;
    }
}

void ledc_rgb_to_buf(u8 r, u8 g, u8 b, u8 *buf, int idx)
{
    buf[idx * 3 + 0] = g;
    buf[idx * 3 + 1] = r;
    buf[idx * 3 + 2] = b;
}

void ledc_send_rgbbuf_isr(u8 index, u8 *rgbbuf, u32 led_num, u16 again_cnt)
{
    int idx = index;
    u16 again;
    int t1h, t1l, t0h, t0l;

    if (idx >= LEDC_MAX_INDEX || !ledc_dev[idx].pdata) {
        return;
    }

    const struct ledc_platform_data *pdata = ledc_dev[idx].pdata;

    t1h = pdata->t1h_cnt;
    t1l = pdata->t1l_cnt;
    t0h = pdata->t0h_cnt;
    t0l = pdata->t0l_cnt;

    for (again = 0; again < (again_cnt ? again_cnt : 1); again++) {
        ledc_send_data(ledc_dev[idx].port, ledc_dev[idx].pin, rgbbuf, led_num * 3,
                       t1h, t1l, t0h, t0l, pdata->bit_inv, pdata->out_inv);

        if (pdata->t_rest_cnt > 0) {
            volatile int i;
            for (i = 0; i < pdata->t_rest_cnt; i++) {
                asm("nop");
            }
        }
    }

    if (pdata->cbfun) {
        pdata->cbfun(NULL);
    }
}
