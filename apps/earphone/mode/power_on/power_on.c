#include "system/includes.h"
#include "app_action.h"
#include "app_main.h"
#include "tone_player.h"
#include "app_tone.h"
#include "app_default_msg_handler.h"


#define LOG_TAG             "[APP_POWER_ON]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
/* #define LOG_DUMP_ENABLE */
#define LOG_CLI_ENABLE
#include "debug.h"


 void user_timer_func()
 {
    static u8 key_flag = 0;
   static char sw_flag = 0;
   
   
   
  
//     gpio_set_mode(IO_PORT_SPILT(IO_PORTB_02), PORT_INPUT_PULLUP_LEVEL1);
//     int gpio_read(u32 gpio);
    
//     if(gpio_read(IO_PORTB_02) == 0)
//     {
//         if(key_flag) {
//             key_flag = 0;
//             sw_flag =!sw_flag;

//             switch (sw_flag){
//             case 1:
//                 /* code */
//                 gpio_set_mode(IO_PORT_SPILT(IO_PORTB_04), PORT_OUTPUT_HIGH);
//                 break;
//             case 0:
//                 /* code */
//                 gpio_set_mode(IO_PORT_SPILT(IO_PORTB_04), PORT_OUTPUT_LOW);
//                 break;
//             default:
//                 break;
//             }
//         }
//     }
//     else
//     {
//         key_flag = 1;

//     }
    
    
}


//*----------------------------------------------------------------------------*/
/**@brief   开机启动
  @param    无
  @return
  @note
 */
/*----------------------------------------------------------------------------*/

//u8 i=1;
// float adu(enum AD_CH ch,u8 i)
// {
//     int v0=0;
//     float rx=0;
//     v0=adc_get_voltage(ch);
//     if(v0>=2800)
//     {
//         rx=-1;
//         return -1;
//     }
//     switch (i)
//     {
//     case 0:
//         rx=(10000*v0)/(2800-v0);//上拉
//         break;
//     case 1:
//         rx=((2800*10000)/v0)-10000;//下拉
//     }
//     return rx;
// }

// #include "system/includes.h"
// u16 timer_id = 0;

// void user_adc_value_scan(void *priv)
//    {
//     u16 ad_data,advoltage;
//     advoltage=adc_get_voltage(AD_CH_IO_PB5);
//     ad_data=adc_get_value(AD_CH_IO_PB5);
//     float rx=0;
//     rx=adu(AD_CH_IO_PB5,i);

//     printf("advoltage:%d\n",advoltage);
//     extern void put_float(double rx);
//     put_float(rx);

//    }
// void user_adc_init()
// {
//     adc_add_sample_ch(AD_CH_IO_PB5);
//     switch (i)
//     {
//     case 0:
//     gpio_set_mode(IO_PORT_SPILT(IO_PORTB_05), PORT_INPUT_PULLUP_10K);
//         break;
    
//     case 1:
//     gpio_set_mode(IO_PORT_SPILT(IO_PORTB_05), PORT_INPUT_PULLDOWN_10K);
//         break;
//     }
//     //gpio_set_mode(IO_PORT_SPILT(IO_PORTB_05), PORT_INPUT_PULLUP_10K);
//     if(!timer_id)
//     {
//         timer_id = sys_timer_add(0, user_adc_value_scan, 100);
//     }
    
// }




static void poweron_task_start()
{
//     #if TEST_GPTIMER_ENABLE 
//     extern void pwm_led_test();
//     pwm_led_test();
//  #endif


    // user_adc_init();
    //sys_timer_add(0, user_timer_func, 300);
    //uart_demo();
    

#if (APP_TEST_ENABLE == 1)
extern void test_demo();
    test_demo();
#endif // APP_TEST_ENABLE

#if TCFG_APP_BT_EN
    app_send_message(APP_MSG_GOTO_MODE, APP_MODE_BT);
    
#else
    app_send_message(APP_MSG_GOTO_NEXT_MODE, 0);
#endif
}













static int poweron_tone_play_end_callback(void *priv, enum stream_event event)
{
    if (!app_in_mode(APP_MODE_POWERON)) {
        return 0;
    }

    if (event == STREAM_EVENT_STOP) {
        poweron_task_start();
    }
    return 0;
}

static int poweron_mode_init()
{
    log_info("power on");

    if (app_var.play_poweron_tone) {
        int ret = play_tone_file_callback(get_tone_files()->power_on, NULL, poweron_tone_play_end_callback);
        if (ret != 0) {
            log_error("power on tone play err!!!");
            poweron_task_start();
        }
    } else {
        poweron_task_start();
    }
    app_send_message(APP_MSG_ENTER_MODE, APP_MODE_POWERON);
    return 0;
}

static int poweron_mode_msg_handler(int *msg)
{
    return 0;
}

static int poweron_mode_try_exit()
{
    //上电提示音播放结束前不退出模式
#if TCFG_BT_BACKGROUND_ENABLE
    if (tone_player_runing()) {
        return 1;
    } else {
        return 0;
    }
#else
    return 0;
#endif
}

static int poweron_mode_exit()
{
    log_info("exit power on mode");
    app_send_message(APP_MSG_EXIT_MODE, APP_MODE_POWERON);

    return 0;
}

struct app_mode *app_enter_poweron_mode(int arg)
{
    int msg[16];
    struct app_mode *next_mode;

    poweron_mode_init();

    while (1) {
        printf_lite("power on mode loop\n");
        if (!app_get_message(msg, ARRAY_SIZE(msg), NULL)) {
            continue;
        }

        next_mode = app_mode_switch_handler(msg);
        if (next_mode) {
            break;
        }

        switch (msg[0]) {
        case MSG_FROM_APP:
        printf_lite("powermode: MSG_FROM_APP\n");
            break;
        case MSG_FROM_DEVICE:
        printf_lite("powermode: MSG_FROM_DEVICE\n");
            break;
        }
        
        app_default_msg_handler(msg);
    }
    printf_lite("power on mode exit\n");
    poweron_mode_exit();

    return next_mode;
}

static const struct app_mode_ops poweron_mode_ops = {
    .try_exit       = poweron_mode_try_exit,
};

/*
 * 注册power_on模式
 */
REGISTER_APP_MODE(poweron_mode) = {
    .name 	= APP_MODE_POWERON,
    .index  = 0xff,
    .ops 	= &poweron_mode_ops,
};

