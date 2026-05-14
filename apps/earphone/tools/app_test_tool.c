#include "app_config.h"
#include "system/includes.h"
#include "app_msg.h"
#include "app_main.h"
#include "battery_manager.h"
#include "audio_manager.h"
#include "bt_tws.h"
#include "app_default_msg_handler.h"

// 提前声明，避免隐式声明导致类型冲突
const char *app_msg_str(int msg);
const char *key_action_str(int action);

static const struct key_remap_table *get_key_table_for_mode(int mode) {
    switch (mode) {
#if TCFG_APP_BT_EN
    case APP_MODE_BT: return bt_mode_key_table;
#endif
#if TCFG_APP_MUSIC_EN
    case APP_MODE_MUSIC: return music_mode_key_table;
#endif
#if TCFG_APP_IDLE_EN
    case APP_MODE_IDLE: return idle_mode_key_table;
#endif
#if TCFG_APP_LINEIN_EN
    case APP_MODE_LINEIN: return linein_mode_key_table;
#endif
#if TCFG_APP_PC_EN
    case APP_MODE_PC: return pc_mode_key_table;
#endif
    default: return NULL;
    }
}

static void print_key_with_msg(int key_value, int key_action, int mode, char *buf, int buf_size) {
    int len = snprintf(buf, buf_size, "KEY(value=%d,action=%s(%d))",
                     key_value, key_action_str(key_action), key_action);

    if (mode == APP_MODE_POWERON) return;

    const struct key_remap_table *table = get_key_table_for_mode(mode);
    if (!table) return;

    for (int i = 0; table[i].key_value != 0; i++) {
        if (table[i].key_value == key_value) {
            if (table[i].remap_table && key_action >= 1 && key_action <= 14) {
                int msg = table[i].remap_table[key_action];
                if (msg) {
                    len += snprintf(buf + len, buf_size - len, " → %s", app_msg_str(msg));
                }
            } else if (table[i].remap_func) {
                len += snprintf(buf + len, buf_size - len, " → (dynamic)");
            }
            break;
        }
    }
}

const char *tws_msg_str(int msg) {
    switch (msg) {
    case TWS_SYNC_VOL: return "TWS_SYNC_VOL";
    case TWS_SYNC_VBAT: return "TWS_SYNC_VBAT";
    case TWS_SYNC_CHG: return "TWS_SYNC_CHG";
    case TWS_SYNC_CALL_VOL: return "TWS_SYNC_CALL_VOL";
    case TWS_SYNC_PBG_INFO: return "TWS_SYNC_PBG_INFO";
    case TWS_APP_DATA_SEND: return "TWS_APP_DATA_SEND";
    case TWS_AI_DMA_RAND: return "TWS_AI_DMA_RAND";
    case TWS_DATA_SEND: return "TWS_DATA_SEND";
    case TWS_UPDATE_START: return "TWS_UPDATE_START";
    case TWS_UPDATE_RESULT_EXCHANGE: return "TWS_UPDATE_RESULT_EXCHANGE";
    case TWS_UPDATE_OVER: return "TWS_UPDATE_OVER";
    case TWS_UPDATE_OVER_CONFIRM: return "TWS_UPDATE_OVER_CONFIRM";
    case TWS_UPDATE_OVER_CONFIRM_REQ: return "TWS_UPDATE_OVER_CONFIRM_REQ";
    case TWS_UPDATE_OVER_CONFIRM_RES: return "TWS_UPDATE_OVER_CONFIRM_RES";
    case TWS_UPDATE_VERIFY: return "TWS_UPDATE_VERIFY";
    case TWS_AI_A2DP_DROP_FRAME_CTL: return "TWS_AI_A2DP_DROP_FRAME_CTL";
    default: return "TWS_UNKNOWN";
    }
}

const char *audio_msg_str(int msg) {
    switch (msg) {
    case AUDIO_EVENT_VOL_MAX: return "AUDIO_EVENT_VOL_MAX";
    case AUDIO_EVENT_VOL_MIN: return "AUDIO_EVENT_VOL_MIN";
    case AUDIO_EVENT_ANC_ON: return "AUDIO_EVENT_ANC_ON";
    case AUDIO_EVENT_ANC_OFF: return "AUDIO_EVENT_ANC_OFF";
    case AUDIO_EVENT_ANC_TRANS: return "AUDIO_EVENT_ANC_TRANS";
    case AUDIO_EVENT_A2DP_START: return "AUDIO_EVENT_A2DP_START";
    case AUDIO_EVENT_A2DP_STOP: return "AUDIO_EVENT_A2DP_STOP";
    case AUDIO_EVENT_ESCO_START: return "AUDIO_EVENT_ESCO_START";
    case AUDIO_EVENT_ESCO_STOP: return "AUDIO_EVENT_ESCO_STOP";
    default: return "AUDIO_UNKNOWN";
    }
}

const char *msg_from_str(int from) {
    switch (from) {
    case MSG_FROM_KEY: return "MSG_FROM_KEY";
    case MSG_FROM_TWS: return "MSG_FROM_TWS";
    case MSG_FROM_BT_STACK: return "MSG_FROM_BT_STACK";
    case MSG_FROM_BT_HCI: return "MSG_FROM_BT_HCI";
    case MSG_FROM_EARTCH: return "MSG_FROM_EARTCH";
    case MSG_FROM_BATTERY: return "MSG_FROM_BATTERY";
    case MSG_FROM_CHARGE_STORE: return "MSG_FROM_CHARGE_STORE";
    case MSG_FROM_TESTBOX: return "MSG_FROM_TESTBOX";
    case MSG_FROM_ANCBOX: return "MSG_FROM_ANCBOX";
    case MSG_FROM_CHARGE_CLIBRATION: return "MSG_FROM_CHARGE_CLIBRATION";
    case MSG_FROM_PWM_LED: return "MSG_FROM_PWM_LED";
    case MSG_FROM_TONE: return "MSG_FROM_TONE";
    case MSG_FROM_APP: return "MSG_FROM_APP";
    case MSG_FROM_AUDIO: return "MSG_FROM_AUDIO";
    case MSG_FROM_OTA: return "MSG_FROM_OTA";
    case MSG_FROM_CI_UART: return "MSG_FROM_CI_UART";
    case MSG_FROM_CDC: return "MSG_FROM_CDC";
    case MSG_FROM_CDC_DATA: return "MSG_FROM_CDC_DATA";
    case MSG_FROM_CFGTOOL_TWS_SYNC: return "MSG_FROM_CFGTOOL_TWS_SYNC";
    case MSG_FROM_DEVICE: return "MSG_FROM_DEVICE";
    case MSG_FROM_RCSP: return "MSG_FROM_RCSP";
    case MSG_FROM_RCSP_BT: return "MSG_FROM_RCSP_BT";
    case MSG_FROM_TWS_UPDATE_NEW: return "MSG_FROM_TWS_UPDATE_NEW";
    case MSG_FROM_IOT: return "MSG_FROM_IOT";
    case MSG_FROM_BIG: return "MSG_FROM_BIG";
    case MSG_FROM_CIG: return "MSG_FROM_CIG";
    case MSG_FROM_NET_BT: return "MSG_FROM_NET_BT";
    default: return "UNKNOWN";
    }
}

const char *app_msg_str(int msg) {
    switch (msg) {
    case APP_MSG_NULL: return "APP_MSG_NULL";
    case APP_MSG_LED_OPEN: return "APP_MSG_LED_OPEN";
    case APP_MSG_LED_CLOSE: return "APP_MSG_LED_CLOSE";
    case APP_MSG_WRITE_RESFILE_START: return "APP_MSG_WRITE_RESFILE_START";
    case APP_MSG_WRITE_RESFILE_STOP: return "APP_MSG_WRITE_RESFILE_STOP";
    case APP_MSG_POWER_KEY_LONG: return "APP_MSG_POWER_KEY_LONG";
    case APP_MSG_POWER_KEY_HOLD: return "APP_MSG_POWER_KEY_HOLD";
    case APP_MSG_SYS_TIMER: return "APP_MSG_SYS_TIMER";
    case APP_MSG_POWER_ON: return "APP_MSG_POWER_ON";
    case APP_MSG_POWER_OFF: return "APP_MSG_POWER_OFF";
    case APP_MSG_SOFT_POWEROFF: return "APP_MSG_SOFT_POWEROFF";
    case APP_MSG_GOTO_MODE: return "APP_MSG_GOTO_MODE";
    case APP_MSG_GOTO_NEXT_MODE: return "APP_MSG_GOTO_NEXT_MODE";
    case APP_MSG_CHANGE_MODE: return "APP_MSG_CHANGE_MODE";
    case APP_MSG_ENTER_MODE: return "APP_MSG_ENTER_MODE";
    case APP_MSG_EXIT_MODE: return "APP_MSG_EXIT_MODE";
    case APP_MSG_STATUS_INIT_OK: return "APP_MSG_STATUS_INIT_OK";
    case APP_MSG_BT_GET_CONNECT_ADDR: return "APP_MSG_BT_GET_CONNECT_ADDR";
    case APP_MSG_BT_OPEN_PAGE_SCAN: return "APP_MSG_BT_OPEN_PAGE_SCAN";
    case APP_MSG_BT_CLOSE_PAGE_SCAN: return "APP_MSG_BT_CLOSE_PAGE_SCAN";
    case APP_MSG_BT_ENTER_SNIFF: return "APP_MSG_BT_ENTER_SNIFF";
    case APP_MSG_BT_EXIT_SNIFF: return "APP_MSG_BT_EXIT_SNIFF";
    case APP_MSG_BT_A2DP_PAUSE: return "APP_MSG_BT_A2DP_PAUSE";
    case APP_MSG_BT_A2DP_STOP: return "APP_MSG_BT_A2DP_STOP";
    case APP_MSG_BT_A2DP_PLAY: return "APP_MSG_BT_A2DP_PLAY";
    case APP_MSG_BT_A2DP_START: return "APP_MSG_BT_A2DP_START";
    case APP_MSG_BT_PAGE_DEVICE: return "APP_MSG_BT_PAGE_DEVICE";
    case APP_MSG_BT_IN_PAGE_MODE: return "APP_MSG_BT_IN_PAGE_MODE";
    case APP_MSG_BT_IN_PAIRING_MODE: return "APP_MSG_BT_IN_PAIRING_MODE";
    case APP_MSG_BT_A2DP_OPEN_MEDIA_SUCCESS: return "APP_MSG_BT_A2DP_OPEN_MEDIA_SUCCESS";
    case APP_MSG_BT_STOP_A2DP_SLIENCE: return "APP_MSG_BT_STOP_A2DP_SLIENCE";
    case APP_MSG_LE_AUDIO_MODE: return "APP_MSG_LE_AUDIO_MODE";
    case APP_MSG_LE_AUDIO_CALL_OPEN: return "APP_MSG_LE_AUDIO_CALL_OPEN";
    case APP_MSG_LE_AUDIO_CALL_CLOSE: return "APP_MSG_LE_AUDIO_CALL_CLOSE";
    case APP_MSG_BT_OPEN_DUT: return "APP_MSG_BT_OPEN_DUT";
    case APP_MSG_BT_CLOSE_DUT: return "APP_MSG_BT_CLOSE_DUT";
    case APP_MSG_CALL_ANSWER: return "APP_MSG_CALL_ANSWER";
    case APP_MSG_HID_CONTROL: return "APP_MSG_HID_CONTROL";
    case APP_MSG_CALL_THREE_WAY_ANSWER1: return "APP_MSG_CALL_THREE_WAY_ANSWER1";
    case APP_MSG_CALL_THREE_WAY_ANSWER2: return "APP_MSG_CALL_THREE_WAY_ANSWER2";
    case APP_MSG_CALL_SWITCH: return "APP_MSG_CALL_SWITCH";
    case APP_MSG_CALL_HANGUP: return "APP_MSG_CALL_HANGUP";
    case APP_MSG_CALL_LAST_NO: return "APP_MSG_CALL_LAST_NO";
    case APP_MSG_OPEN_SIRI: return "APP_MSG_OPEN_SIRI";
    case APP_MSG_CLOSE_SIRI: return "APP_MSG_CLOSE_SIRI";
    case APP_MSG_LOW_LANTECY: return "APP_MSG_LOW_LANTECY";
    case APP_MSG_SEND_A2DP_PLAY_CMD: return "APP_MSG_SEND_A2DP_PLAY_CMD";
    case APP_MSG_A2DP_NO_ENERGY: return "APP_MSG_A2DP_NO_ENERGY";
    case APP_MSG_TWS_PAIRED: return "APP_MSG_TWS_PAIRED";
    case APP_MSG_TWS_UNPAIRED: return "APP_MSG_TWS_UNPAIRED";
    case APP_MSG_TWS_PAIR_SUSS: return "APP_MSG_TWS_PAIR_SUSS";
    case APP_MSG_TWS_CONNECTED: return "APP_MSG_TWS_CONNECTED";
    case APP_MSG_TWS_WAIT_PAIR: return "APP_MSG_TWS_WAIT_PAIR";
    case APP_MSG_TWS_START_PAIR: return "APP_MSG_TWS_START_PAIR";
    case APP_MSG_TWS_START_CONN: return "APP_MSG_TWS_START_CONN";
    case APP_MSG_TWS_WAIT_CONN: return "APP_MSG_TWS_WAIT_CONN";
    case APP_MSG_TWS_START_PAIR_AND_CONN_PROCESS: return "APP_MSG_TWS_START_PAIR_AND_CONN_PROCESS";
    case APP_MSG_TWS_POWERON_PAIR_TIMEOUT: return "APP_MSG_TWS_POWERON_PAIR_TIMEOUT";
    case APP_MSG_TWS_POWERON_CONN_TIMEOUT: return "APP_MSG_TWS_POWERON_CONN_TIMEOUT";
    case APP_MSG_TWS_START_PAIR_TIMEOUT: return "APP_MSG_TWS_START_PAIR_TIMEOUT";
    case APP_MSG_TWS_START_CONN_TIMEOUT: return "APP_MSG_TWS_START_CONN_TIMEOUT";
    case APP_MSG_TWS_POWER_OFF: return "APP_MSG_TWS_POWER_OFF";
    case APP_MSG_VOL_UP: return "APP_MSG_VOL_UP";
    case APP_MSG_VOL_DOWN: return "APP_MSG_VOL_DOWN";
    case APP_MSG_MAX_VOL: return "APP_MSG_MAX_VOL";
    case APP_MSG_MIN_VOL: return "APP_MSG_MIN_VOL";
    case APP_MSG_MIC_OPEN: return "APP_MSG_MIC_OPEN";
    case APP_MSG_MIC_CLOSE: return "APP_MSG_MIC_CLOSE";
    case APP_MSG_ESCO_UNCLE_VOICE: return "APP_MSG_ESCO_UNCLE_VOICE";
    case APP_MSG_ESCO_GODDESS_VOICE: return "APP_MSG_ESCO_GODDESS_VOICE";
    case APP_MSG_ANC_SWITCH: return "APP_MSG_ANC_SWITCH";
    case APP_MSG_ANC_ON: return "APP_MSG_ANC_ON";
    case APP_MSG_ANC_OFF: return "APP_MSG_ANC_OFF";
    case APP_MSG_ANC_TRANS: return "APP_MSG_ANC_TRANS";
    case APP_MSG_EAR_ADAPTIVE_OPEN: return "APP_MSG_EAR_ADAPTIVE_OPEN";
    case APP_MSG_SPATIAL_EFFECT_SWITCH: return "APP_MSG_SPATIAL_EFFECT_SWITCH";
    case APP_MSG_SPEAK_TO_CHAT_SWITCH: return "APP_MSG_SPEAK_TO_CHAT_SWITCH";
    case APP_MSG_WAT_CLICK_SWITCH: return "APP_MSG_WAT_CLICK_SWITCH";
    case APP_MSG_WIND_DETECT_SWITCH: return "APP_MSG_WIND_DETECT_SWITCH";
    case APP_MSG_ADAPTIVE_VOL_SWITCH: return "APP_MSG_ADAPTIVE_VOL_SWITCH";
    case APP_MSG_FIT_DET_SWITCH: return "APP_MSG_FIT_DET_SWITCH";
    case APP_MSG_IMU_TRIM_START: return "APP_MSG_IMU_TRIM_START";
    case APP_MSG_IMU_TRIM_STOP: return "APP_MSG_IMU_TRIM_STOP";
    case APP_MSG_SMART_VOICE_EVENT: return "APP_MSG_SMART_VOICE_EVENT";
    case APP_MSG_VOL_CHANGED: return "APP_MSG_VOL_CHANGED";
    case APP_MSG_SWITCH_SOUND_EFFECT: return "APP_MSG_SWITCH_SOUND_EFFECT";
    case APP_MSG_SPK_EQ_TEST: return "APP_MSG_SPK_EQ_TEST";
    case APP_MSG_VOCAL_REMOVE: return "APP_MSG_VOCAL_REMOVE";
    case APP_MSG_EQ_CHANGED: return "APP_MSG_EQ_CHANGED";
    case APP_MSG_MUTE_CHANGED: return "APP_MSG_MUTE_CHANGED";
    case APP_MSG_SYS_MUTE: return "APP_MSG_SYS_MUTE";
    case APP_MSG_MIC_EFFECT_ON_OFF: return "APP_MSG_MIC_EFFECT_ON_OFF";
    case APP_MSG_SWITCH_MIC_EFFECT: return "APP_MSG_SWITCH_MIC_EFFECT";
    case APP_MSG_EARTCH_IN_EAR: return "APP_MSG_EARTCH_IN_EAR";
    case APP_MSG_EARTCH_OUT_EAR: return "APP_MSG_EARTCH_OUT_EAR";
    case APP_MSG_KEY_TONE: return "APP_MSG_KEY_TONE";
    case APP_MSG_KEY_POWER_OFF: return "APP_MSG_KEY_POWER_OFF";
    case APP_MSG_KEY_POWER_OFF_HOLD: return "APP_MSG_KEY_POWER_OFF_HOLD";
    case APP_MSG_KEY_POWER_OFF_RELEASE: return "APP_MSG_KEY_POWER_OFF_RELEASE";
    case APP_MSG_KEY_POWER_OFF_INSTANTLY: return "APP_MSG_KEY_POWER_OFF_INSTANTLY";
    case APP_MSG_LINEIN_START: return "APP_MSG_LINEIN_START";
    case APP_MSG_MUSIC_PP: return "APP_MSG_MUSIC_PP";
    case APP_MSG_MUSIC_PREV: return "APP_MSG_MUSIC_PREV";
    case APP_MSG_MUSIC_NEXT: return "APP_MSG_MUSIC_NEXT";
    case APP_MSG_MUSIC_CHANGE_DEV: return "APP_MSG_MUSIC_CHANGE_DEV";
    case APP_MSG_MUSIC_AUTO_NEXT_DEV: return "APP_MSG_MUSIC_AUTO_NEXT_DEV";
    case APP_MSG_MUSIC_PLAYE_NEXT_FOLDER: return "APP_MSG_MUSIC_PLAYE_NEXT_FOLDER";
    case APP_MSG_MUSIC_PLAYE_PREV_FOLDER: return "APP_MSG_MUSIC_PLAYE_PREV_FOLDER";
    case APP_MSG_MUSIC_PLAY_FIRST: return "APP_MSG_MUSIC_PLAY_FIRST";
    case APP_MSG_MUSIC_PLAY_REC_FOLDER_SWITCH: return "APP_MSG_MUSIC_PLAY_REC_FOLDER_SWITCH";
    case APP_MSG_MUSIC_MOUNT_PLAY_START: return "APP_MSG_MUSIC_MOUNT_PLAY_START";
    case APP_MSG_MUSIC_PLAY_START: return "APP_MSG_MUSIC_PLAY_START";
    case APP_MSG_MUSIC_PLAY_START_BY_SCLUST: return "APP_MSG_MUSIC_PLAY_START_BY_SCLUST";
    case APP_MSG_MUSIC_PLAY_START_BY_DEV: return "APP_MSG_MUSIC_PLAY_START_BY_DEV";
    case APP_MSG_MUSIC_FR: return "APP_MSG_MUSIC_FR";
    case APP_MSG_MUSIC_FF: return "APP_MSG_MUSIC_FF";
    case APP_MSG_MUSIC_DEC_ERR: return "APP_MSG_MUSIC_DEC_ERR";
    case APP_MSG_MUSIC_PLAYER_END: return "APP_MSG_MUSIC_PLAYER_END";
    case APP_MSG_MUSIC_CHANGE_REPEAT: return "APP_MSG_MUSIC_CHANGE_REPEAT";
    case APP_MSG_MUSIC_SPEED_UP: return "APP_MSG_MUSIC_SPEED_UP";
    case APP_MSG_MUSIC_SPEED_DOWN: return "APP_MSG_MUSIC_SPEED_DOWN";
    case APP_MSG_MUSIC_PLAYER_AB_REPEAT_SWITCH: return "APP_MSG_MUSIC_PLAYER_AB_REPEAT_SWITCH";
    case APP_MSG_MUSIC_MUTE: return "APP_MSG_MUSIC_MUTE";
    case APP_MSG_MUSIC_CHANGE_EQ: return "APP_MSG_MUSIC_CHANGE_EQ";
    case APP_MSG_MUSIC_PLAY_BY_NUM: return "APP_MSG_MUSIC_PLAY_BY_NUM";
    case APP_MSG_MUSIC_PLAY_START_AT_DEST_TIME: return "APP_MSG_MUSIC_PLAY_START_AT_DEST_TIME";
    case APP_MSG_MUSIC_FILE_NUM_CHANGED: return "APP_MSG_MUSIC_FILE_NUM_CHANGED";
    case APP_MSG_MUSIC_PLAY_STATUS: return "APP_MSG_MUSIC_PLAY_STATUS";
    case APP_MSG_REPEAT_MODE_CHANGED: return "APP_MSG_REPEAT_MODE_CHANGED";
    case APP_MSG_PITCH_UP: return "APP_MSG_PITCH_UP";
    case APP_MSG_PITCH_DOWN: return "APP_MSG_PITCH_DOWN";
    case APP_MSG_REC_PP: return "APP_MSG_REC_PP";
    case APP_MSG_ENC_START: return "APP_MSG_ENC_START";
    case APP_MSG_REVERB_OPNE: return "APP_MSG_REVERB_OPNE";
    case APP_MSG_MIC_VOL_UP: return "APP_MSG_MIC_VOL_UP";
    case APP_MSG_MIC_VOL_DOWN: return "APP_MSG_MIC_VOL_DOWN";
    case APP_MSG_MIC_BASS_UP: return "APP_MSG_MIC_BASS_UP";
    case APP_MSG_MIC_BASS_DOWN: return "APP_MSG_MIC_BASS_DOWN";
    case APP_MSG_MIC_TREBLE_UP: return "APP_MSG_MIC_TREBLE_UP";
    case APP_MSG_MIC_TREBLE_DOWN: return "APP_MSG_MIC_TREBLE_DOWN";
    case APP_MSG_ACTION_CLICK: return "APP_MSG_ACTION_CLICK";
    case APP_MSG_DOUBLE_CLICK: return "APP_MSG_DOUBLE_CLICK";
    case APP_MSG_TRIPLE_CLICK: return "APP_MSG_TRIPLE_CLICK";
    case APP_MSG_FOURTH_CLICK: return "APP_MSG_FOURTH_CLICK";
    case APP_MSG_FIRTH_CLICK: return "APP_MSG_FIRTH_CLICK";
    case APP_MSG_KEY_LONG: return "APP_MSG_KEY_LONG";
    case APP_MSG_KEY_HOLD: return "APP_MSG_KEY_HOLD";
    case KEY_MSG_KEY_HOLD_1SEC: return "KEY_MSG_KEY_HOLD_1SEC";
    case KEY_MSG_KEY_HOLD_3SEC: return "KEY_MSG_KEY_HOLD_3SEC";
    case KEY_MSG_KEY_HOLD_4SEC: return "KEY_MSG_KEY_HOLD_4SEC";
    case KEY_MSG_KEY_HOLD_5SEC: return "KEY_MSG_KEY_HOLD_5SEC";
    case KEY_MSG_KEY_HOLD_6SEC: return "KEY_MSG_KEY_HOLD_6SEC";
    case KEY_MSG_KEY_HOLD_10SEC: return "KEY_MSG_KEY_HOLD_10SEC";
    case KEY_MSG_KEY_UP: return "KEY_MSG_KEY_UP";
    case KEY_COLOR_LED_MODE: return "KEY_COLOR_LED_MODE";
    case KEY_COLOR_RED: return "KEY_COLOR_RED";
    case KEY_COLOR_GREEN: return "KEY_COLOR_GREEN";
    case KEY_COLOR_BLUE: return "KEY_COLOR_BLUE";
    case APP_MSG_TEMPERATURE_DETECTION_CHARGE_END: return "APP_MSG_TEMPERATURE_DETECTION_CHARGE_END";
    case APP_MSG_TEMPERATURE_DETECTION_CHARGE_START: return "APP_MSG_TEMPERATURE_DETECTION_CHARGE_START";
    case APP_MSG_TEMPERATURE_DETECTION_AUDIO_END: return "APP_MSG_TEMPERATURE_DETECTION_AUDIO_END";
    case APP_MSG_TEMPERATURE_DETECTION_AUDIO_START: return "APP_MSG_TEMPERATURE_DETECTION_AUDIO_START";
    case APP_MSG_IR_NUM0: return "APP_MSG_IR_NUM0";
    case APP_MSG_IR_NUM1: return "APP_MSG_IR_NUM1";
    case APP_MSG_IR_NUM2: return "APP_MSG_IR_NUM2";
    case APP_MSG_IR_NUM3: return "APP_MSG_IR_NUM3";
    case APP_MSG_IR_NUM4: return "APP_MSG_IR_NUM4";
    case APP_MSG_IR_NUM5: return "APP_MSG_IR_NUM5";
    case APP_MSG_IR_NUM6: return "APP_MSG_IR_NUM6";
    case APP_MSG_IR_NUM7: return "APP_MSG_IR_NUM7";
    case APP_MSG_IR_NUM8: return "APP_MSG_IR_NUM8";
    case APP_MSG_IR_NUM9: return "APP_MSG_IR_NUM9";
    case APP_MSG_INPUT_FILE_NUM: return "APP_MSG_INPUT_FILE_NUM";
    default: return "APP_MSG_UNKNOWN";
    }
}

const char *app_mode_str(int mode) {
    switch (mode) {
    case APP_MODE_POWERON: return "APP_MODE_POWERON";
    case APP_MODE_IDLE: return "APP_MODE_IDLE";
    case APP_MODE_BT: return "APP_MODE_BT";
    case APP_MODE_MUSIC: return "APP_MODE_MUSIC";
    case APP_MODE_LINEIN: return "APP_MODE_LINEIN";
    case APP_MODE_PC: return "APP_MODE_PC";
    default: return "MODE_UNKNOWN";
    }
}

const char *battery_msg_str(int msg) {
    switch (msg) {
    case BAT_MSG_LOWPOWER: return "BAT_MSG_LOWPOWER";
    case BAT_MSG_CHARGE_START: return "BAT_MSG_CHARGE_START";
    case BAT_MSG_CHARGE_FULL: return "BAT_MSG_CHARGE_FULL";
    case BAT_MSG_CHARGE_CLOSE: return "BAT_MSG_CHARGE_CLOSE";
    case BAT_MSG_CHARGE_ERR: return "BAT_MSG_CHARGE_ERR";
    case BAT_MSG_CHARGE_LDO5V_OFF: return "BAT_MSG_CHARGE_LDO5V_OFF";
    case POWER_EVENT_POWER_NORMAL: return "POWER_EVENT_POWER_NORMAL";
    case POWER_EVENT_POWER_WARNING: return "POWER_EVENT_POWER_WARNING";
    case POWER_EVENT_POWER_LOW: return "POWER_EVENT_POWER_LOW";
    case POWER_EVENT_POWER_CHANGE: return "POWER_EVENT_POWER_CHANGE";
    case POWER_EVENT_SYNC_TWS_VBAT_LEVEL: return "POWER_EVENT_SYNC_TWS_VBAT_LEVEL";
    case POWER_EVENT_POWER_CHARGE: return "POWER_EVENT_POWER_CHARGE";
    default: return "BAT_UNKNOWN";
    }
}

static const char *key_act_table[] = {
    [0] = "UNKNOWN",
    [1] = "CLICK",
    [2] = "DOUBLE_CLICK",
    [3] = "TRIPLE_CLICK",
    [4] = "FOURTH_CLICK",
    [5] = "FIRTH_CLICK",
    [6] = "LONG",
    [7] = "HOLD",
    [8] = "HOLD_1SEC",
    [9] = "HOLD_3SEC",
    [10] = "HOLD_4SEC",
    [11] = "HOLD_5SEC",
    [12] = "HOLD_6SEC",
    [13] = "HOLD_10SEC",
    [14] = "UP",
};

const char *key_action_str(int action) {
    if (action >= 0 && action < (int)(sizeof(key_act_table)/sizeof(key_act_table[0]))) {
        return key_act_table[action];
    }
    return "UNKNOWN";
}

void print_key_msg(int msg1) {
    int key_value = (msg1 >> 8) & 0xff;
    int key_action = msg1 & 0xff;
    printf_lite("KEY: value=%d, action=%s(%d) (raw=0x%x)", key_value, key_action_str(key_action), key_action, msg1);
}

void print_msg_info(int msg0, int msg1, int msg2, int mode_name) {
    const char *msg1_str;
    char msg1_buf[64] = {0};

    if (msg0 == MSG_FROM_BATTERY) {
        msg1_str = battery_msg_str(msg1);
    } else if (msg0 == MSG_FROM_AUDIO) {
        msg1_str = audio_msg_str(msg1);
    } else if (msg0 == MSG_FROM_TWS) {
        msg1_str = tws_msg_str(msg1);
    } else if (msg0 == MSG_FROM_KEY) {
        // 按键消息：查表显示动作和对应的消息
        int key_value = (msg1 >> 8) & 0xff;
        int key_action = msg1 & 0xff;
        print_key_with_msg(key_value, key_action, mode_name, msg1_buf, sizeof(msg1_buf));
        msg1_str = msg1_buf;
    } else {
        msg1_str = app_msg_str(msg1);
    }

    printf_lite("app_default_msg_handler: msg[0]=%s(%d), msg[1]=%s(%d), msg[2]=%d, current_mode=%s(%d)\n",
           msg_from_str(msg0), msg0, msg1_str, msg1, msg2, app_mode_str(mode_name), mode_name);
}