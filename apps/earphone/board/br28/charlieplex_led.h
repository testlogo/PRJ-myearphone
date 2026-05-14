#ifndef CHARLIEPLEX_LED_H
#define CHARLIEPLEX_LED_H

#include "typedef.h"

/// 查理复用 2IO+GND 驱动 4LED 电量灯
/// LED1: IO_A -> GND   (IO_A=HIGH 时亮)
/// LED2: IO_B -> GND   (IO_B=HIGH 时亮)
/// LED3: IO_A -> IO_B  (IO_A=HIGH, IO_B=LOW 时亮)
/// LED4: IO_B -> IO_A  (IO_B=HIGH, IO_A=LOW 时亮)
///
/// 内部通过 200Hz 定时轮扫，利用视觉暂留实现任意 LED 组合点亮

void charlieplex_led_init(void);
void charlieplex_led_close(void);

/// @brief 设置电量档位（亮灯数 0~TCFG_CHARLIEPLEX_LED_LEVEL_NUM）
/// @param level  0=全灭, 1~4=依次点亮 LED1~LED4
void charlieplex_led_set_level(u8 level);

/// @brief 将手机协议电量等级(0-9) 转为 LED 亮灯数(0-4)
/// @param phone_level  cur_battery_level 的值(0-9)
/// @return LED亮灯数 0-4
u8 charlieplex_map_battery_level(u8 phone_level);

#endif
