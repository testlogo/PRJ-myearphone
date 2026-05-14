#ifdef SUPPORT_MS_EXTENSIONS
#pragma bss_seg(".key_msg_handler.data.bss")
#pragma data_seg(".key_msg_handler.data")
#pragma const_seg(".key_msg_handler.text.const")
#pragma code_seg(".key_msg_handler.text")
#endif
#include "key_driver.h"
#include "app_main.h"
#include "init.h"
#include "app_default_msg_handler.h"
#include "a2dp_player.h"
#include "tws_dual_share.h"
#include "low_latency.h"
#include "poweroff.h"
#include "bt_key_func.h"

#if (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_UNICAST_SINK_EN | LE_AUDIO_JL_UNICAST_SINK_EN))
#include "app_le_connected.h"
#endif
#if (TCFG_LE_AUDIO_APP_CONFIG & LE_AUDIO_AURACAST_SINK_EN)
#include "app_le_auracast.h"
#endif


#define LOG_TAG             "[EARPHONE]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
#define LOG_CLI_ENABLE
#include "debug.h"




#if TCFG_ADKEY_ENABLE
    const int adkey_bt_msg_table[10][KEY_ACTION_MAX] = {
    //短按, 长按, hold, 长按抬起,
    //双击, 3击, 4击, 5击,
    //按住3s, 按住5s
    [0] = {
        [KEY_ACTION_CLICK] = APP_MSG_MUSIC_PP,
        [KEY_ACTION_DOUBLE_CLICK] = APP_MSG_CHANGE_MODE,
        //[KEY_ACTION_DOUBLE_CLICK] = APP_MSG_LED_OPEN,
        [KEY_ACTION_HOLD_2_5SEC] = APP_MSG_KEY_POWER_OFF,
        //[KEY_ACTION_HOLD_1SEC] = APP_MSG_CHANGE_MODE,
        // [KEY_ACTION_HOLD_3SEC] = APP_MSG_POWER_OFF,

        
    },

    [1] = {
        [KEY_ACTION_CLICK] = APP_MSG_VOL_UP,
        [KEY_ACTION_LONG] = APP_MSG_MUSIC_NEXT,
    },

    [2] = {
        [KEY_ACTION_CLICK] = KEY_COLOR_BLUE,
        [KEY_ACTION_LONG] = APP_MSG_MUSIC_PREV,

    },
    [3] = {
        [KEY_ACTION_CLICK] = KEY_COLOR_RED,
        [KEY_ACTION_DOUBLE_CLICK] = KEY_COLOR_LED_MODE,
        //[KEY_ACTION_DOUBLE_CLICK] = APP_MSG_LED_OPEN,
        [KEY_ACTION_HOLD_1SEC] = KEY_MSG_KEY_HOLD_1SEC,
        //[KEY_ACTION_HOLD_1SEC] = APP_MSG_CHANGE_MODE,
        [KEY_ACTION_HOLD_3SEC] = APP_MSG_POWER_OFF,


    },

    [4] = {
        [KEY_ACTION_CLICK] = KEY_COLOR_GREEN,
        [KEY_ACTION_LONG] = APP_MSG_MUSIC_NEXT,
        [KEY_ACTION_HOLD_10SEC] = APP_MSG_POWER_OFF,
    },

    [5] = {
        [KEY_ACTION_CLICK] = KEY_COLOR_BLUE,
    },

};

#endif
#if TCFG_IOKEY_ENABLE
const int iokey_bt_msg_table[4][KEY_ACTION_MAX] = {
    [0] = {
        [KEY_ACTION_CLICK] = APP_MSG_MUSIC_PP,
        [KEY_ACTION_DOUBLE_CLICK] = APP_MSG_LED_OPEN,
        [KEY_ACTION_HOLD_1SEC] = APP_MSG_CHANGE_MODE,
        
    },

    [1] = {
        [KEY_ACTION_CLICK] = APP_MSG_VOL_UP,
        [KEY_ACTION_LONG] = APP_MSG_MUSIC_NEXT,
    },

    [2] = {
        [KEY_ACTION_CLICK] = APP_MSG_VOL_DOWN,
        [KEY_ACTION_LONG] = APP_MSG_MUSIC_PREV,

    },
};
#endif

#if TCFG_LP_TOUCH_KEY_ENABLE
const int touch_msg_table[][KEY_ACTION_MAX] = {
    [KEY_POWER] = {
        [KEY_ACTION_CLICK] = APP_MSG_ACTION_CLICK,
        [KEY_ACTION_DOUBLE_CLICK] = APP_MSG_DOUBLE_CLICK,
        [KEY_ACTION_TRIPLE_CLICK] = APP_MSG_TRIPLE_CLICK,
        [KEY_ACTION_FOURTH_CLICK] = APP_MSG_FOURTH_CLICK,
        [KEY_ACTION_FIRTH_CLICK] = APP_MSG_FIRTH_CLICK,
        [KEY_ACTION_LONG] = APP_MSG_KEY_LONG,  
        [KEY_ACTION_HOLD] = APP_MSG_KEY_HOLD,
        [KEY_ACTION_UP] = APP_MSG_KEY_UP,
        // [KEY_ACTION_TWS_FOURTH_CLICK] = APP_MSG_TWS_FOURTH_CLICK,
    },
};
#endif

const struct key_remap_table bt_mode_key_table[] = {
#if TCFG_IOKEY_ENABLE
    { .key_value = KEY_POWER, .remap_table = iokey_bt_msg_table[KEY_POWER] },
    { .key_value = KEY_MODE, .remap_table = iokey_bt_msg_table[KEY_MODE] },
    { .key_value = KEY_NEXT, .remap_table = iokey_bt_msg_table[KEY_NEXT] },
    { .key_value = KEY_PREV, .remap_table = iokey_bt_msg_table[KEY_PREV] },
#endif
#if TCFG_LP_TOUCH_KEY_ENABLE
    { .key_value = KEY_POWER,   .remap_table = touch_msg_table[KEY_POWER] },
#endif

#if TCFG_ADKEY_ENABLE
    { .key_value = KEY_AD_NUM0, .remap_table = adkey_bt_msg_table[0] },
    { .key_value = KEY_AD_NUM1, .remap_table = adkey_bt_msg_table[1] },
    { .key_value = KEY_AD_NUM2, .remap_table = adkey_bt_msg_table[2] },
    { .key_value = KEY_AD_NUM3, .remap_table = adkey_bt_msg_table[3] },
    { .key_value = KEY_AD_NUM4, .remap_table = adkey_bt_msg_table[4] },
    { .key_value = KEY_AD_NUM5, .remap_table = adkey_bt_msg_table[5] },
    { .key_value = KEY_AD_NUM6, .remap_table = adkey_bt_msg_table[6] },
    { .key_value = KEY_AD_NUM7, .remap_table = adkey_bt_msg_table[7] },
    { .key_value = KEY_AD_NUM8, .remap_table = adkey_bt_msg_table[8] },
    { .key_value = KEY_AD_NUM9, .remap_table = adkey_bt_msg_table[9] },
#endif

    { .key_value = 0xff }
};

