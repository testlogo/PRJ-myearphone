#include "temperature.h"
#include "temperature/device/thermistor.h"
#include "event.h"
#include "asm/charge.h"
#include "timer.h"
#include "app_msg.h"
#include "btstack/avctp_user.h"
#include "btstack/btstack_task.h"

#if TEMPERATURE_DETECTION_ENABLE


static void* temperature_detection_timer = 0;
static unsigned char temperature_detection_active = 0;

static temperature_device_struct temperature_device[] = {
#if THERMISTOR_DEVICE_ENABLE
    [THERMISTOR_DEVICE] = {
        .device_switch = thermistor_device_switch,
        .device_temperature_get = thermistor_temperature_get,
        .device_exist = thermistor_device_exist,
    },
#endif
};

static void temperature_detection_main(unsigned short cycle)
{
    static unsigned char charge_flag = 0xff;

    static int msg[3] = {0, 0, 0};

    
    size_t i = 0;

    if(temperature_device[i].device_exist && temperature_device[i].device_exist()) {
        int current_temperature = temperature_device[i].device_temperature_get();
        r_printf("[temperature.c] %d\n", current_temperature);

        if(get_charge_online_flag()) {
            if(current_temperature >= CHARGE_END_MAXIMUM_TEMPERATURE || (current_temperature <= CHARGE_END_MINIMUM_TEMPERATURE)) {
                msg[0] = APP_MSG_TEMPERATURE_DETECTION_CHARGE_END;
            }

            if(current_temperature >= CHARGE_START_MINIMUM_TEMPERATURE && current_temperature <= CHARGE_START_MAXIMUM_TEMPERATURE) {
                msg[0] = APP_MSG_TEMPERATURE_DETECTION_CHARGE_START;
            }
        } else {
            if(current_temperature >= DISCHARGE_START_MINIMUM_TEMPERATURE && current_temperature <= DISCHARGE_START_MAXIMUM_TEMPERATURE) {
                msg[0] = APP_MSG_TEMPERATURE_DETECTION_AUDIO_START;
            }

            if(current_temperature >= DISCHARGE_END_MAXIMUM_TEMPERATURE || (current_temperature <= DISCHARGE_END_MINIMUM_TEMPERATURE)) {
                msg[0] = APP_MSG_TEMPERATURE_DETECTION_AUDIO_END;
            }
        }

        if(msg[1] != msg[0]) {
            msg[2] = msg[1];
            msg[1] = msg[0];
            r_printf("[temperature.c] msg %d \n", msg[1]);
            app_send_message(msg[1], 0);
        }
    }
    
}

static int temperature_device_msg_handler(int *msg)
{
    switch (msg[0]) {
#if TCFG_USER_TWS_ENABLE
    case MSG_FROM_TWS:
        break;
#endif
    case MSG_FROM_BT_STACK:

        break;
    case MSG_FROM_APP:
        switch (msg[1]) {
        case APP_MSG_TEMPERATURE_DETECTION_CHARGE_END:
            charge_close();
            break;
        case APP_MSG_TEMPERATURE_DETECTION_CHARGE_START:
            charge_start();
            break;
        case APP_MSG_TEMPERATURE_DETECTION_AUDIO_END:
            break;
        case APP_MSG_TEMPERATURE_DETECTION_AUDIO_START:
            break;
        default:
            break;
        }
        break;
    case MSG_FROM_BATTERY:
        break;
    default:
        break;
    }
    return 0;
}

APP_MSG_HANDLER(temperature_device_msg_entry) = {
    .owner      = 0xff,
    .from       = 0xff,
    .handler    = temperature_device_msg_handler,
};


void temperature_device_switch(unsigned char enable)
{

    size_t i = 0;

#if THERMISTOR_POWER_PIN
    if(enable) {
        gpio_set_mode(IO_PORT_SPILT(THERMISTOR_POWER_PIN), PORT_OUTPUT_HIGH);
    }
#endif

    while (TEMPERATURE_DEVICE_END > i) {
        temperature_device->device_switch(enable);
        i++;
    }
    if(i) {
        if(enable) {
            r_printf("[temperature.c] temperature_device_switch %d\n", enable);
            if(!temperature_detection_timer) {
                temperature_detection_timer = usr_timer_add(1000, temperature_detection_main, 1000, 0);
            }

        } else {
            if(temperature_detection_timer) {
                usr_timer_del(temperature_detection_timer);
                temperature_detection_timer = 0;
            }
        }
    }
#if THERMISTOR_POWER_PIN
    if(!enable) {
        gpio_set_mode(IO_PORT_SPILT(THERMISTOR_POWER_PIN), PORT_HIGHZ);
    }
#endif

}


static u8 temperature_detection_idle_query(void)
{
    return !temperature_detection_active;
}

REGISTER_LP_TARGET(temperature_detection_lp_target) = {
    .name = "temperature_detection",
    .is_idle = temperature_detection_idle_query,
};

#else

void temperature_device_switch(unsigned char enable)
{

}
#endif
