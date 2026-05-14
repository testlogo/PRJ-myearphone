#ifdef SUPPORT_MS_EXTENSIONS
#pragma bss_seg(".charlieplex_led.data.bss")
#pragma data_seg(".charlieplex_led.data")
#pragma const_seg(".charlieplex_led.text.const")
#pragma code_seg(".charlieplex_led.text")
#endif
#include "system/includes.h"
#include "gpio.h"
#include "system/timer.h"
#include "app_config.h"
#include "charlieplex_led.h"

#if TCFG_CHARLIEPLEX_LED_ENABLE

// ---------------------------------------------------------------------------
// LED 位掩码（对应 set_level 时写入的 bit 编号）
// ---------------------------------------------------------------------------
#define CP_LED1  BIT(0)   // IO_A → GND
#define CP_LED2  BIT(1)   // IO_B → GND
#define CP_LED3  BIT(2)   // IO_A → IO_B
#define CP_LED4  BIT(3)   // IO_B → IO_A

// ---- 电量映射表 ---------------------------------------
// level 0  → 0b0000
// level 1  → 0b0001  (LED1)
// level 2  → 0b0011  (LED1+LED2)
// level 3  → 0b0111  (LED1+LED2+LED3)
// level 4  → 0b1111  (LED1+LED2+LED3+LED4)
static const u8 g_level_mask_map[] = {
    0x00,   // level 0
    0x01,   // level 1
    0x03,   // level 2
    0x07,   // level 3
    0x0F,   // level 4
};

// ---- 状态机 -------------------------------------------
static u8  g_target_mask = 0;     // 当前目标 LED 掩码
static u16 g_scan_timer = 0;      // 扫描定时器 ID
static u8  g_scan_phase = 0;      // 0/1 交替，用于时间分片

// ---- IO 三态控制 --------------------------------------
static void cp_io_set(u8 io, u8 state)
{
    // state: 0=HZ, 1=HIGH, 2=LOW
    enum gpio_mode mode;
    switch (state) {
    case 1:  mode = PORT_OUTPUT_HIGH; break;
    case 2:  mode = PORT_OUTPUT_LOW;  break;
    default: mode = PORT_HIGHZ;       break;
    }
    gpio_set_mode(IO_PORT_SPILT(io), mode);
}

// ---- 扫描回调（200Hz，每 5ms 调用一次）----------------
static void cp_scan_cb(void *priv)
{
    u8 need_led1 = !!(g_target_mask & CP_LED1);
    u8 need_led3 = !!(g_target_mask & CP_LED3);
    u8 need_led2 = !!(g_target_mask & CP_LED2);
    u8 need_led4 = !!(g_target_mask & CP_LED4);

    if (g_target_mask == 0) {
        // 全部熄灭
        cp_io_set(TCFG_CHARLIEPLEX_LED_IO_A, 0);
        cp_io_set(TCFG_CHARLIEPLEX_LED_IO_B, 0);
        return;
    }

    if (g_scan_phase == 0) {
        // ---- 分片 0：IO_A 作阳极为 LED1 / LED3 供电 ----
        if (need_led3) {
            // LED1 + LED3: IO_A=HIGH, IO_B=LOW
            cp_io_set(TCFG_CHARLIEPLEX_LED_IO_A, 1);
            cp_io_set(TCFG_CHARLIEPLEX_LED_IO_B, 2);
        } else if (need_led1) {
            // 仅 LED1: IO_A=HIGH, IO_B=HZ
            cp_io_set(TCFG_CHARLIEPLEX_LED_IO_A, 1);
            cp_io_set(TCFG_CHARLIEPLEX_LED_IO_B, 0);
        } else {
            cp_io_set(TCFG_CHARLIEPLEX_LED_IO_A, 0);
            cp_io_set(TCFG_CHARLIEPLEX_LED_IO_B, 0);
        }
    } else {
        // ---- 分片 1：IO_B 作阳极为 LED2 / LED4 供电 ----
        if (need_led4) {
            // LED2 + LED4: IO_B=HIGH, IO_A=LOW
            cp_io_set(TCFG_CHARLIEPLEX_LED_IO_A, 2);
            cp_io_set(TCFG_CHARLIEPLEX_LED_IO_B, 1);
        } else if (need_led2) {
            // 仅 LED2: IO_B=HIGH, IO_A=HZ
            cp_io_set(TCFG_CHARLIEPLEX_LED_IO_A, 0);
            cp_io_set(TCFG_CHARLIEPLEX_LED_IO_B, 1);
        } else {
            cp_io_set(TCFG_CHARLIEPLEX_LED_IO_A, 0);
            cp_io_set(TCFG_CHARLIEPLEX_LED_IO_B, 0);
        }
    }

    g_scan_phase ^= 1;  // 翻转分片
}

// ---- 电量等级(0-9) → 4LED 映射表 ------------------------------
// 0(0-4%):灭  1-2(5-24%):1灯  3-5(25-54%):2灯  6-7(55-74%):3灯  8-9(75-100%):4灯
static const u8 g_bat_level_to_led[] = {0, 1, 1, 2, 2, 2, 3, 3, 4, 4};

u8 charlieplex_map_battery_level(u8 phone_level)
{
    if (phone_level >= 10) phone_level = 9;
    return g_bat_level_to_led[phone_level];
}

// ===========================================================================
// 公共 API
// ===========================================================================

void charlieplex_led_init(void)
{
    // 初始化两个 IO 为高阻态（全部灯灭）
    cp_io_set(TCFG_CHARLIEPLEX_LED_IO_A, 0);
    cp_io_set(TCFG_CHARLIEPLEX_LED_IO_B, 0);

    g_target_mask = 0;
    g_scan_phase  = 0;

    // 启动 5ms (200Hz) 扫描定时器
    if (g_scan_timer == 0) {
        g_scan_timer = sys_timer_add(NULL, cp_scan_cb, 5);
    }
}

void charlieplex_led_close(void)
{
    if (g_scan_timer) {
        sys_timer_del(g_scan_timer);
        g_scan_timer = 0;
    }

    // 恢复高阻态，关灯省电
    cp_io_set(TCFG_CHARLIEPLEX_LED_IO_A, 0);
    cp_io_set(TCFG_CHARLIEPLEX_LED_IO_B, 0);

    g_target_mask = 0;
    g_scan_phase  = 0;
}

void charlieplex_led_set_level(u8 level)
{
    if (level > TCFG_CHARLIEPLEX_LED_LEVEL_NUM) {
        level = TCFG_CHARLIEPLEX_LED_LEVEL_NUM;
    }
    g_target_mask = g_level_mask_map[level];
}

#endif // TCFG_CHARLIEPLEX_LED_ENABLE
