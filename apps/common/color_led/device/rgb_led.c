#include "rgb_led.h"
#include "gptimer.h"
#include "gpio.h"

#if COLOR_LED_RGB_ENABLE


#if defined(CONFIG_CPU_BR23)
static struct rgb_led_device_struct this_device[] = {
    [RGB_LED_RED_OFFSET] = {
        .enable = -1,
        .pins = COLOR_LED_RGB_RPIN,
        .timer = JL_TIMER0,
        .frequency = 50000,
        .channel = CH0_T0_PWM_OUT,
    },
    [RGB_LED_GREEN_OFFSET] = {
        .enable = -1,
        .pins = COLOR_LED_RGB_GPIN,
        .timer = JL_TIMER2,
        .frequency = 50000,
        .channel = CH1_T2_PWM_OUT,
    },
    [RGB_LED_BLUE_OFFSET] = {
        .enable = -1,
        .pins = COLOR_LED_RGB_BPIN,
        .timer = JL_TIMER3,
        .frequency = 50000,
        .channel = CH2_T3_PWM_OUT,
    },
};
#else
static struct rgb_led_device_struct this_device[RGB_LED_END] = {
    [RGB_LED_RED_OFFSET] = {
        .enable = 0,
        .pins = COLOR_LED_RGB_RPIN,
        .timer = JL_TIMER0,
        .frequency = 50000,
    },
    [RGB_LED_GREEN_OFFSET] = {
        .enable = 0,
        .pins = COLOR_LED_RGB_GPIN,
        .timer = JL_TIMER2,
        .frequency = 50000,
    },
    [RGB_LED_BLUE_OFFSET] = {
        .enable = 0,
        .pins = COLOR_LED_RGB_BPIN,
        .timer = JL_TIMER3,
        .frequency = 50000,
    },
};
#endif


struct rgb_led_variable_struct this_variable = {
    .color = {
        0
    },
};

static void rgb_led_open_timer(unsigned char led)
{
    if(this_device[led].enable != 1 && led < RGB_LED_END) {
        if(GPTIMER_SYS == this_device[led].timer) {
            return ;
        }
        switch ((u32)this_device[led].timer) {
        case (u32)JL_TIMER0 :
            gpio_och_sel_output_signal(this_device[led].pins, OUTPUT_CH_SIGNAL_TIMER0_PWM);
            break;
        case (u32)JL_TIMER1 :
            gpio_och_sel_output_signal(this_device[led].pins, OUTPUT_CH_SIGNAL_TIMER1_PWM);
            break ;
        case (u32)JL_TIMER2 :
            gpio_och_sel_output_signal(this_device[led].pins, OUTPUT_CH_SIGNAL_TIMER2_PWM);
            break;
        case (u32)JL_TIMER3 :
            gpio_och_sel_output_signal(this_device[led].pins, OUTPUT_CH_SIGNAL_TIMER3_PWM);
            break;
        case (u32)JL_TIMER4 :
            gpio_och_sel_output_signal(this_device[led].pins, OUTPUT_CH_SIGNAL_TIMER4_PWM);
            break;
        case (u32)JL_TIMER5 :
            gpio_och_sel_output_signal(this_device[led].pins, OUTPUT_CH_SIGNAL_TIMER5_PWM);
            return ;
        default:
            return;
        }
        u32 u_clk = TCFG_CLOCK_SYS_HZ;
        this_device[led].timer->CON = 0;
        //时钟源选择时钟源
        this_device[led].timer->CON |= (0b110/* 0b111 */ << 10);
        //时钟源再1分频					
        this_device[led].timer->CON |= (0b0000 << 4);
        //清计数值
        this_device[led].timer->CNT = 0;
        //设置周期
        if((u_clk * 10 / this_device[led].frequency) % 10 >= 5) {
            this_device[led].timer->PRD = u_clk / this_device[led].frequency + 1;                   
        } else {
            this_device[led].timer->PRD = u_clk / this_device[led].frequency;
        }
        //设置初始占空比
        this_device[led].timer->PWM = (this_device[led].timer->PRD * this_variable.color[led]) / 255;
        //计数模式
        this_device[led].timer->CON |= (0b01 << 0);
        //使能
        this_device[led].timer->CON |= BIT(8);
        //设置引脚状态
        gpio_set_mode(IO_PORT_SPILT(this_device[led].pins), PORT_OUTPUT_LOW);

        this_device[led].enable = 1;
    }
}

static void rgb_led_close_timer(unsigned char led)
{
    if(this_device[led].enable && led < RGB_LED_END) {
#if defined(CONFIG_CPU_BR23)
        gpio_set_die(this_device[led].pins, 0);
        gpio_set_pull_up(this_device[led].pins, 0);
        gpio_set_pull_down(this_device[led].pins, 0);
        gpio_set_direction(this_device[led].pins, 1);
        // gpio_set_output_value(this_device[led].pins, 0);
        this_device[led].timer->CON = 0;
        this_device[led].timer->CNT = 0;
        this_device[led].timer->PRD = 0;
        this_device[led].timer->PWM = 0;
#else
        switch ((u32)this_device[led].timer) {
        case (u32)JL_TIMER0 :
            gpio_och_disable_output_signal(this_device[led].pins, OUTPUT_CH_SIGNAL_TIMER0_PWM);
            break;
        case (u32)JL_TIMER1 :
            gpio_och_disable_output_signal(this_device[led].pins, OUTPUT_CH_SIGNAL_TIMER1_PWM);
            break ;
        case (u32)JL_TIMER2 :
            gpio_och_disable_output_signal(this_device[led].pins, OUTPUT_CH_SIGNAL_TIMER2_PWM);
            break;
        case (u32)JL_TIMER3 :
            gpio_och_disable_output_signal(this_device[led].pins, OUTPUT_CH_SIGNAL_TIMER3_PWM);
            break;
        case (u32)JL_TIMER4 :
            gpio_och_disable_output_signal(this_device[led].pins, OUTPUT_CH_SIGNAL_TIMER4_PWM);
            break;
        case (u32)JL_TIMER5 :
            gpio_och_disable_output_signal(this_device[led].pins, OUTPUT_CH_SIGNAL_TIMER5_PWM);
            return ;
        default:
            return;
        }

        this_device[led].timer->CON = 0;
        this_device[led].timer->CNT = 0;
        this_device[led].timer->PRD = 0;
        this_device[led].timer->PWM = 0;

        this_device[led].enable = 0;
#endif
    }
}

static void rgb_led_set_color(unsigned char color[RGB_LED_END])
{
    for(size_t i = 0; i < RGB_LED_END; i++) {
        if(this_device[i].enable) {
            this_device[i].timer->PWM = (this_device[i].timer->PRD * color[i]) / 255;
        }
    }
}

void rgb_led_enable()
{

}

void rgb_led_disable()
{

}

void rgb_led_send_cache()
{
    rgb_led_set_color(this_variable.color);
}

void rgb_led_write_cache(unsigned char color[RGB_LED_END])
{
    if(color) {
        memcpy(this_variable.color, color, RGB_LED_END);
    } else {
        memset(this_variable.color, 0, RGB_LED_END);
    }
    
    for(size_t i = 0; i < RGB_LED_END; i++) {
        if(this_variable.color[i]) {
            rgb_led_open_timer(i);
        } else {
            rgb_led_close_timer(i);
        }
    }
}

#endif

