#include "gpio.h"
#include "argb_led.h"
#include "color_led/color_led.h"
#include "clock_manager/clock_manager.h"


#if COLOR_LED_ARGB_ENABLE

#if COLOR_LED_ARGB_LEDC
#include "asm/ledc.h"
static unsigned char volatile display_buffer[COLOR_LED_ARGB_NUMBER * 3] __attribute__((aligned(4)));
LEDC_PLATFORM_DATA_BEGIN(argb_led)
    .index = 0,
    .port = COLOR_LED_ARGB_DATA_PINS,
    .idle_level = 0,
    .out_inv = 0,
    .bit_inv = 1,
    .t_unit = t_42ns,
    .t1h_cnt = 24,
    .t1l_cnt = 7,
    .t0h_cnt = 7,
    .t0l_cnt = 24,
    .t_rest_cnt = 20000,
    .cbfun = NULL,
LEDC_PLATFORM_DATA_END()
#elif COLOR_LED_ARGB_SPI
#include "spi.h"
static struct spi_platform_data spi_data = {
    .port = {
        IO_PORTA_08, //clk any io
        COLOR_LED_ARGB_DATA_PINS, //do any io
        IO_PORTA_07, //di any io
        -1, //d2 any io
        -1, //d3 any io
        -1, //cs any io(主机不操作cs)
    },
    .role = SPI_ROLE_MASTER,
    .mode = SPI_MODE_BIDIR_1BIT,//SPI_MODE_UNIDIR_2BIT,//SPI_MODE_BIDIR_1BIT,
    .bit_mode = SPI_FIRST_BIT_MSB,
    .cpol = 0,//clk level in idle state:0:low,  1:high
    .cpha = 0,//sampling edge:0:first,  1:second
    .ie_en = 0, //ie enbale:0:disable,  1:enable
    .irq_priority = 3,
    .spi_isr_callback = NULL,  //spi isr callback
#if ARGB_DATA_LITE_MODE
    .clk  = 2400000L,
#else
    .clk  = 8000000L,
#endif
};

#if ARGB_DATA_LITE_MODE
static unsigned char volatile display_buffer[COLOR_LED_ARGB_NUMBER * 24] __attribute__((aligned(4)));
#else
static unsigned char volatile display_buffer[COLOR_LED_ARGB_NUMBER * 24 * 2] __attribute__((aligned(4)));
#endif

#else
static unsigned char volatile display_buffer[COLOR_LED_ARGB_NUMBER * 3];

static void argb_led_pins_init()
{
    COLOR_LED_ARGB_DATA_PORT->DIR &= ~COLOR_LED_ARGB_DATA_GPIO;
    COLOR_LED_ARGB_DATA_PORT->DIE |= COLOR_LED_ARGB_DATA_GPIO;
}

static void argb_led_pins_uninit()
{
    COLOR_LED_ARGB_DATA_PORT->DIR |= COLOR_LED_ARGB_DATA_GPIO;
    COLOR_LED_ARGB_DATA_PORT->DIE &= ~COLOR_LED_ARGB_DATA_GPIO;
}

AT(.volatile_ram_code)
static void inline argb_led_send_high()
{
    volatile unsigned char delay = 0;
    // gpio_write_port(IO_PORT_SPILT(COLORFUL_LIGHTS_DATA_PINS), 1);
    COLOR_LED_ARGB_DATA_PORT->OUT |= COLOR_LED_ARGB_DATA_GPIO;
    delay = 12;
    while (delay--) { \
        asm("nop"); \
    }

    // asm volatile("nop");
    // asm volatile("nop");
    // asm volatile("nop");
    // asm volatile("nop");
    // asm volatile("nop");
    // asm volatile("nop");
    // gpio_write_port(IO_PORT_SPILT(COLORFUL_LIGHTS_DATA_PINS), 0);
    COLOR_LED_ARGB_DATA_PORT->OUT &= ~COLOR_LED_ARGB_DATA_GPIO;
    // asm volatile("nop");
    // asm volatile("nop");
    // asm volatile("nop");
    delay = 4;
    while (delay--) { \
        asm("nop"); \
    }
}

AT(.volatile_ram_code)
static void inline argb_led_send_low()
{
    volatile unsigned char delay = 0;
    // gpio_write_port(IO_PORT_SPILT(COLORFUL_LIGHTS_DATA_PINS), 1);
    COLOR_LED_ARGB_DATA_PORT->OUT |= COLOR_LED_ARGB_DATA_GPIO;
    delay = 3;
    while (delay--) { \
        asm("nop"); \
    }
    // asm volatile("nop");
    // asm volatile("nop");
    // asm volatile("nop");
    // gpio_write_port(IO_PORT_SPILT(COLORFUL_LIGHTS_DATA_PINS), 0);
    COLOR_LED_ARGB_DATA_PORT->OUT &= ~COLOR_LED_ARGB_DATA_GPIO;
    // asm volatile("nop");
    // asm volatile("nop");
    // asm volatile("nop");
    // asm volatile("nop");
    // asm volatile("nop");
    // asm volatile("nop");
    // asm volatile("nop");
    delay = 14;
    while (delay--) { \
        asm("nop"); \
    }
}
#endif


void argb_led_enable()
{
#if COLOR_LED_ARGB_LEDC
    clock_alloc("argb_led", 160 * 1000000);
    ledc_init(&argb_led);
#elif COLOR_LED_ARGB_SPI
    clock_alloc("argb_led", 160 * 1000000);
    spi_open(COLOR_LED_ARGB_SPI_ID, &spi_data);
#else
    clock_lock("sys", clk_get_max_frequency());
    argb_led_pins_init();
#endif
}

void argb_led_disable()
{
#if COLOR_LED_ARGB_LEDC
    clock_free("argb_led");
    ledc_uninit(&argb_led);
#elif COLOR_LED_ARGB_SPI
    clock_free("argb_led");
    spi_deinit(COLOR_LED_ARGB_SPI_ID);
#else
    argb_led_pins_uninit();
#endif
}

void argb_led_write_cache(unsigned char data[COLOR_LED_ARGB_NUMBER * 3])
{
    unsigned short i, j;
#if COLOR_LED_ARGB_LEDC
    if(data) {
        for (i = 0; i < COLOR_LED_ARGB_NUMBER; i++) {
            display_buffer[0 + 3 * i] = data[i + 0 * COLOR_LED_ARGB_NUMBER];
            display_buffer[1 + 3 * i] = data[i + 1 * COLOR_LED_ARGB_NUMBER];
            display_buffer[2 + 3 * i] = data[i + 2 * COLOR_LED_ARGB_NUMBER];
        }
        // memcpy(display_buffer, data, sizeof(display_buffer));
    } else {
        memset(display_buffer, 0, sizeof(display_buffer));
    }
#elif COLOR_LED_ARGB_SPI

#if ARGB_DATA_LITE_MODE
    if (data) {
        for (i = 0; i < COLOR_LED_ARGB_NUMBER; i++) {
            for (j = 0; j < 8; j++) {
                if (data[i] << j & 0x80) {
                    display_buffer[24 * i + j] = ARGB_SEND_HIGH;
                } else {
                    display_buffer[24 * i + j] = ARGB_SEND_LOW;
                }
            }
            for (j = 0; j < 8; j++) {
                if (data[COLOR_LED_ARGB_NUMBER + i] << j & 0x80) {
                    display_buffer[24 * i + 8 + j] = ARGB_SEND_HIGH;
                } else {
                    display_buffer[24 * i + 8 + j] = ARGB_SEND_LOW;
                }
            }
            for (j = 0; j < 8; j++) {
                if (data[COLOR_LED_ARGB_NUMBER * 2 + i] << j & 0x80) {
                    display_buffer[24 * i + 16 + j] = ARGB_SEND_HIGH;
                } else {
                    display_buffer[24 * i + 16 + j] = ARGB_SEND_LOW;
                }
            }
        }
    } else {
        memset(display_buffer, ARGB_SEND_LOW, sizeof(display_buffer));
    }
#else
    if (data) {
        for (i = 0; i < COLOR_LED_ARGB_NUMBER; i++) {
            for (j = 0; j < 8; j++) {
                if (data[i] << j & 0x80) {
                    display_buffer[48 * i + j * 2 + 0] = (unsigned char)(ARGB_SEND_HIGH >> 8);
                    display_buffer[48 * i + j * 2 + 1] = (unsigned char)(ARGB_SEND_HIGH);
                }
                else {
                    display_buffer[48 * i + j * 2 + 0] = (unsigned char)(ARGB_SEND_LOW >> 8);
                    display_buffer[48 * i + j * 2 + 1] = (unsigned char)(ARGB_SEND_LOW);
                }
            }
            for (j = 0; j < 8; j++) {
                if (data[COLOR_LED_ARGB_NUMBER + i] << j & 0x80) {
                    display_buffer[48 * i + 16 + j * 2 + 0] = (unsigned char)(ARGB_SEND_HIGH >> 8);
                    display_buffer[48 * i + 16 + j * 2 + 1] = (unsigned char)(ARGB_SEND_HIGH);
                }
                else {
                    display_buffer[48 * i + 16 + j * 2 + 0] = (unsigned char)(ARGB_SEND_LOW >> 8);
                    display_buffer[48 * i + 16 + j * 2 + 1] = (unsigned char)(ARGB_SEND_LOW);
                }
            }
            for (j = 0; j < 8; j++) {
                if (data[COLOR_LED_ARGB_NUMBER * 2 + i] << j & 0x80) {
                    display_buffer[48 * i + 32 + j * 2 + 0] = (unsigned char)(ARGB_SEND_HIGH >> 8);
                    display_buffer[48 * i + 32 + j * 2 + 1] = (unsigned char)(ARGB_SEND_HIGH);
                }
                else {
                    display_buffer[48 * i + 32 + j * 2 + 0] = (unsigned char)(ARGB_SEND_LOW >> 8);
                    display_buffer[48 * i + 32 + j * 2 + 1] = (unsigned char)(ARGB_SEND_LOW);
                }
            }
        }
    } else {
        for (i = 0; i < COLOR_LED_ARGB_NUMBER; i++) {
            for (j = 0; j < 8; j++) {
                display_buffer[48 * i + j * 2 + 0] = (unsigned char)(ARGB_SEND_LOW >> 8);
                display_buffer[48 * i + j * 2 + 1] = (unsigned char)(ARGB_SEND_LOW);
            }
            for (j = 0; j < 8; j++) {
                display_buffer[48 * i + 16 + j * 2 + 0] = (unsigned char)(ARGB_SEND_LOW >> 8);
                display_buffer[48 * i + 16 + j * 2 + 1] = (unsigned char)(ARGB_SEND_LOW);
            }
            for (j = 0; j < 8; j++) {
                display_buffer[48 * i + 32 + j * 2 + 0] = (unsigned char)(ARGB_SEND_LOW >> 8);
                display_buffer[48 * i + 32 + j * 2 + 1] = (unsigned char)(ARGB_SEND_LOW);
            }
        }
    }
#endif

#else
    if(data) {
        for (i = 0; i < COLOR_LED_ARGB_NUMBER; i++) {
            display_buffer[0 + 3 * i] = data[i + 0 * COLOR_LED_ARGB_NUMBER];
            display_buffer[1 + 3 * i] = data[i + 1 * COLOR_LED_ARGB_NUMBER];
            display_buffer[2 + 3 * i] = data[i + 2 * COLOR_LED_ARGB_NUMBER];
        }
    } else {
        memset(display_buffer, 0, sizeof(display_buffer));
    }
    // r_printf("%s", __func__);
    // put_buf(display_buffer, sizeof(display_buffer));
#endif
}

void argb_led_send_cache()
{
#if COLOR_LED_ARGB_LEDC
    ledc_send_rgbbuf_isr(argb_led.index, display_buffer, COLOR_LED_ARGB_NUMBER, 0);
#elif COLOR_LED_ARGB_SPI
#if ARGB_DATA_LITE_MODE
    spi_dma_transmit_for_isr(COLOR_LED_ARGB_SPI_ID, display_buffer, COLOR_LED_ARGB_NUMBER * 24, 0);
#else
    spi_dma_transmit_for_isr(COLOR_LED_ARGB_SPI_ID, display_buffer, COLOR_LED_ARGB_NUMBER * 24 * 2, 0);
#endif
#else
    local_irq_disable();
    int i = 0, j = 0;
    for(i = 0; i < COLOR_LED_ARGB_NUMBER * 3; i++) {
        for(j = 0; j < 8; j++) {
            if(display_buffer[i] & BIT(7-j)) {
                argb_led_send_high();
            } else {
                argb_led_send_low();
            }
        }
    }
    local_irq_enable();
#endif
}

void argb_led_send_cache_blocking()
{
#if COLOR_LED_ARGB_LEDC
    ledc_send_rgbbuf_isr(argb_led.index, display_buffer, COLOR_LED_ARGB_NUMBER, 0);
    os_time_dly(5);
#elif COLOR_LED_ARGB_SPI
#if ARGB_DATA_LITE_MODE
    for (int i = 0; i < COLOR_LED_ARGB_NUMBER * 24; i++) {
        spi_send_byte(COLOR_LED_ARGB_SPI_ID, display_buffer[i]);
    }
#else
    for (int i = 0; i < COLOR_LED_ARGB_NUMBER * 24 * 2; i++) {
        spi_send_byte(COLOR_LED_ARGB_SPI_ID, display_buffer[i]);
    }
#endif
    // Wait for SPI FIFO to drain and ensure LED reset period (>280us)
    os_time_dly(2);
#else
    local_irq_disable();
    int i = 0, j = 0;
    for(i = 0; i < COLOR_LED_ARGB_NUMBER * 3; i++) {
        for(j = 0; j < 8; j++) {
            if(display_buffer[i] & BIT(7-j)) {
                argb_led_send_high();
            } else {
                argb_led_send_low();
            }
        }
    }
    local_irq_enable();
#endif
}

#endif
