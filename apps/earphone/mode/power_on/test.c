#include "gpio.h"
#include "adc_file.h"
#include "gptimer.h"
#include "app_config.h"
#include "asm/includes.h"

u16 timer_id = 0;
void user_adc_value_scan()
{
    u16 ad_data, ad_voltage;
    ad_voltage = adc_get_voltage(AD_CH_IO_PB5);
    ad_data = adc_get_value(AD_CH_IO_PB5);      //最大分辨率2^10
    printf("ad_value = %d \n", ad_data);        //查看转换后的数字值
    printf("ad_voltage = %d \n", ad_voltage);   //查看电压值
    put_float(ad_voltage);
}

void user_adc_init()
{
    adc_add_sample_ch(AD_CH_IO_PB5);       //初始化ADC
    gpio_set_mode(IO_PORT_SPILT(IO_PORTB_05),PORT_INPUT_PULLUP_10K);

    //如果没有创建过定时器
    if(!timer_id) {
        //创建定时器
        timer_id = sys_timer_add(0, user_adc_value_scan, 100); //100ms 查看一次电压值
    }
}

#if TEST_GPTIMER_ENABLE
u16 user_gptimer_timer = 0;
static void user_open_timer(JL_TIMER_TypeDef *timer, int port, unsigned int frequency, unsigned int duty)
{
    if(GPTIMER_SYS == timer) {
        return ;
    }
    switch ((u32)timer) {
    case (u32)JL_TIMER0 :
        gpio_och_sel_output_signal(port, OUTPUT_CH_SIGNAL_TIMER0_PWM);
        break;
    case (u32)JL_TIMER1 :
        gpio_och_sel_output_signal(port, OUTPUT_CH_SIGNAL_TIMER1_PWM);
        break ;
    case (u32)JL_TIMER2 :
        gpio_och_sel_output_signal(port, OUTPUT_CH_SIGNAL_TIMER2_PWM);
        break;
    case (u32)JL_TIMER3 :
        gpio_och_sel_output_signal(port, OUTPUT_CH_SIGNAL_TIMER3_PWM);
        break;
    case (u32)JL_TIMER4 :
        gpio_och_sel_output_signal(port, OUTPUT_CH_SIGNAL_TIMER4_PWM);
        break;
    case (u32)JL_TIMER5 :
        gpio_och_sel_output_signal(port, OUTPUT_CH_SIGNAL_TIMER5_PWM);
        return ;
    default:
        return;
    }
    u32 u_clk = TCFG_CLOCK_SYS_HZ;
    timer->CON = 0;
    //时钟源选择时钟源
    timer->CON |= (0b110/* 0b111 */ << 10);
    //时钟源再1分频					
    timer->CON |= (0b0000 << 4);
    //清计数值
    timer->CNT = 0;
    //设置周期
    if((u_clk * 10 / frequency) % 10 >= 5) {
        timer->PRD = u_clk / frequency + 1;                   
    } else {
        timer->PRD = u_clk / frequency;
    }
    //设置初始占空比
    timer->PWM = timer->PRD * duty / 10000;
    //计数模式
    timer->CON |= (0b01 << 0);
    //使能
    timer->CON |= BIT(8);
    //设置引脚状态
    gpio_set_mode(IO_PORT_SPILT(port), PORT_OUTPUT_LOW);
}

static void user_close_timer(JL_TIMER_TypeDef *timer, int port, unsigned int frequency, unsigned int duty)
{
    switch ((u32)timer) {
    case (u32)JL_TIMER0 :
        gpio_och_disable_output_signal(port, OUTPUT_CH_SIGNAL_TIMER0_PWM);
        break;
    case (u32)JL_TIMER1 :
        gpio_och_disable_output_signal(port, OUTPUT_CH_SIGNAL_TIMER1_PWM);
        break ;
    case (u32)JL_TIMER2 :
        gpio_och_disable_output_signal(port, OUTPUT_CH_SIGNAL_TIMER2_PWM);
        break;
    case (u32)JL_TIMER3 :
        gpio_och_disable_output_signal(port, OUTPUT_CH_SIGNAL_TIMER3_PWM);
        break;
    case (u32)JL_TIMER4 :
        gpio_och_disable_output_signal(port, OUTPUT_CH_SIGNAL_TIMER4_PWM);
        break;
    case (u32)JL_TIMER5 :
        gpio_och_disable_output_signal(port, OUTPUT_CH_SIGNAL_TIMER5_PWM);
        return ;
    default:
        return;
    }

    timer->CON = 0;
    timer->CNT = 0;
    timer->PRD = 0;
    timer->PWM = 0;
}

void user_timer_duty_set(JL_TIMER_TypeDef *timer, unsigned int duty)
{
    switch ((u32)timer) {
    case (u32)JL_TIMER0 :
    case (u32)JL_TIMER1 :
    case (u32)JL_TIMER2 :
    case (u32)JL_TIMER3 :
    case (u32)JL_TIMER4 :
        timer->PWM =timer->PRD* duty / 10000;
        break;
    case (u32)JL_TIMER5 :
    default:
        return;
    }
    
}

static void pwm_led_timer_func()
{
    static int percentage = 1000; //100.0%
    static unsigned char breath_direction = 0;
    if(breath_direction == 0) {
        // += 1%
        percentage -= 10;
        if(percentage <= 200) {
            percentage = 200;
            breath_direction = !breath_direction;
        }
    } else {
        // -= 1%
        percentage += 10;
        if(percentage >= 1000) {
            percentage = 1000;
            breath_direction = !breath_direction;
        }
    }
    user_timer_duty_set(JL_TIMER3, percentage * 10);
}

void pwm_led_test()
{
    user_open_timer(JL_TIMER3, IO_PORTC_05, 10000, 5000);
    if(!user_gptimer_timer) {
        user_gptimer_timer = sys_timer_add(0, pwm_led_timer_func, 10);
    }
}

// 退出低功耗
static u8 pwm_led_idle_query(void)
{
    return 0;
}

REGISTER_LP_TARGET(pwm_led_t_target) = {
    .name = "pwm_led_t",
    .is_idle = pwm_led_idle_query,
};
#endif

