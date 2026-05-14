#include "color_led.h"
#include "timer.h"
#include "system/includes.h"


#if COLOR_LED_ENABLE

static struct color_led_effect_struct this_effect = {
    .effect = 0,
    .display_color = {0},
    .user_color = {0},
};

static struct color_led_device_ops this_device_ops[] = {
#if COLOR_LED_ARGB_ENABLE
    [ARGB_LED_DEVICE] = {
        .enable = argb_led_enable,
        .disable = argb_led_disable,
        .write_cache = argb_led_write_cache,
        .send_cache = argb_led_send_cache,
    },
#endif

#if COLOR_LED_RGB_ENABLE
    [RGB_LED_DEVICE] = {
        .enable = rgb_led_enable,
        .disable = rgb_led_disable,
        .write_cache = rgb_led_write_cache,
        .send_cache = rgb_led_send_cache,
    },
#endif
};

static struct color_led_public this_public = {
    .enable = 0,
    .display_handler = 0,
    .display_timer = 0,
    // .device_ops = this_device_ops,
};

static const int color_list[] = {
    //红
    [COLOR_RED] = 0XFF0000,
    //绿
    [COLOR_GREEN] = 0X00FF00,
    //蓝
    [COLOR_BLUE] = 0X0000FF,
    //青
    [COLOR_CYAN] = 0x00FFFF,
    //紫
    [COLOR_PURPLE] = 0xFF00FF,
    //黄
    [COLOR_YELLOW] = 0xFFFF00,
    //白
    [COLOR_WHITE] = 0XFFFFFF,
    //无
    [COLOR_NULL] = 0X000000
};

// 游戏：多灯珠移动消除
#define GAME_PULSE_MAX 3
#define GAME_BULLET_MAX 3
#define GAME_COLOR_MAX 3

struct game_pulse {
    unsigned char active;
    unsigned char pos;
    unsigned char color_idx;
};

static struct game_pulse game_pulses[GAME_PULSE_MAX] = {{0}};
static struct game_pulse bullet_pulses[GAME_BULLET_MAX] = {{0}};
static unsigned char game_move_counter = 0;
static int game_eliminate_idx = -1;  // 按键消除的灯珠索引，-1表示无

static const unsigned char game_color_table[GAME_COLOR_MAX][3] = {
    {0xFF, 0x00, 0x00}, // 红
    {0x00, 0xFF, 0x00}, // 绿
    {0x00, 0x00, 0xFF}, // 蓝
};

//
static void color_led_write_cache(unsigned int device, unsigned char data[COLOR_LED_ARGB_NUMBER * 3])
{
    if(this_public.enable && device < LED_DEVICE) {
        this_device_ops[device].write_cache(data);
    }
}

static void color_led_send_cache(unsigned int device)
{
    if(this_public.enable && device < LED_DEVICE) {
        this_device_ops[device].send_cache();
    }
}

static void color_led_display_handler(void* p)
{
    if(this_public.display_handler) {
        this_public.display_handler(this_public.display_flag);
    }
    this_public.display_flag = 0;
    for(unsigned int device = 0; device < LED_DEVICE; device++) {
        color_led_send_cache(device);
    }
}

void color_led_enable()
{
    if(!this_public.enable && LED_DEVICE) {
#if COLOR_LED_POWER_PINS && (defined COLOR_LED_POWER_PINS)
        gpio_set_pull_down(COLOR_LED_POWER_PINS, 0);
        gpio_set_pull_up(COLOR_LED_POWER_PINS, 0);
        gpio_direction_output(COLOR_LED_POWER_PINS, 1);
#endif
        os_time_dly(10);
        for(unsigned int i = 0;  i < LED_DEVICE; i++) {
            this_device_ops[i].enable();
        }

        if(!this_public.display_timer) {
            this_public.display_timer = (void*)sys_timer_add(0, color_led_display_handler, 50);
        }
        r_printf("color_led_enable\n");
        this_public.enable = 1;
    }
}
void color_led_clear(void)
{
    memset(this_effect.display_color, 0, COLOR_LED_ARGB_NUMBER * 3);

#if COLOR_LED_ARGB_ENABLE
    color_led_write_cache(ARGB_LED_DEVICE, this_effect.display_color);
    color_led_send_cache(ARGB_LED_DEVICE);
#endif

#if COLOR_LED_RGB_ENABLE
    {
        unsigned char rgb_color[3] = {0, 0, 0};
        color_led_write_cache(RGB_LED_DEVICE, rgb_color);
        color_led_send_cache(RGB_LED_DEVICE);
    }
#endif
}
void color_led_disable()
{
    if(this_public.enable && LED_DEVICE) {
        // 发送清屏数据并等待LED锁存
        color_led_clear();
        os_time_dly(10);

        for(unsigned int i = 0;  i < LED_DEVICE; i++) {
            this_device_ops[i].disable();
        }
#if COLOR_LED_POWER_PINS && (defined COLOR_LED_POWER_PINS)
        gpio_set_pull_down(COLOR_LED_POWER_PINS, 0);
        gpio_set_pull_up(COLOR_LED_POWER_PINS, 0);
        gpio_direction_output(COLOR_LED_POWER_PINS, 1);
#endif
        if(this_public.display_timer) {
            sys_timer_del(this_public.display_timer);
            this_public.display_timer = 0;
        }
        r_printf("color_led_disable\n");
        this_public.enable = 0;
    }
}

unsigned char color_led_state_get()
{
    return this_public.enable;
}






static void color_led_on_function(unsigned int flag)
{
    unsigned char color[3] = {};
    static unsigned int counter = 0;
    color[0] = (unsigned char)(color_list[this_effect.value] >> 16);
    color[1] = (unsigned char)(color_list[this_effect.value] >> 8 );
    color[2] = (unsigned char)(color_list[this_effect.value]);

    if(this_effect.user_mode) {
        memcpy(this_effect.display_color, this_effect.user_color, COLOR_LED_ARGB_NUMBER * 3);
    } else {
        memset(&this_effect.display_color[ARGB_LED_RED_OFFSET], color[0], COLOR_LED_ARGB_NUMBER);
        memset(&this_effect.display_color[ARGB_LED_GREEN_OFFSET], color[1], COLOR_LED_ARGB_NUMBER);
        memset(&this_effect.display_color[ARGB_LED_BLUE_OFFSET], color[2], COLOR_LED_ARGB_NUMBER);
    }
    counter++;
    if(counter > 20) {
        counter = 0;
        this_effect.value++;
        if(this_effect.value >= COLOR_NULL) {
            this_effect.value = 0;
        }
    }


#if COLOR_LED_ARGB_ENABLE
    color_led_write_cache(ARGB_LED_DEVICE, this_effect.display_color);
#endif

#if COLOR_LED_RGB_ENABLE
    // RGB 无用户自定义模式
    if(!this_effect.user_mode) {
        color_led_write_cache(RGB_LED_DEVICE, color);
    } else {
        color[RGB_LED_RED_OFFSET] = this_effect.user_color[ARGB_LED_RED_OFFSET];
        color[RGB_LED_GREEN_OFFSET] = this_effect.user_color[ARGB_LED_GREEN_OFFSET];
        color[RGB_LED_BLUE_OFFSET] = this_effect.user_color[ARGB_LED_BLUE_OFFSET];
        color_led_write_cache(RGB_LED_DEVICE, color);
    }
#endif
}

static void color_led_breathe_function(unsigned int flag)
{
    static char percentage = 100;
    static char direction = 0;
    static char delay = 0;
    char speed = this_effect.value & 0xff;
    char index = (this_effect.value >> 8) & 0xff;
    char color[3];
    if(flag) {
        delay = 0;
        percentage = 100;
        direction = -1;
    }
    if(direction == -1) {
        percentage -= speed;
        if(percentage <= 2) {
            percentage = 2;
            direction = 0;
            delay = 2;
        }
    }

    if(direction == 1) {
        percentage += speed;
        if(percentage >= 100) {
            percentage = 100;
            direction = 0;
            delay = 2;
        }
    }


    if(delay && !direction) {
        delay--;
        if(!delay){
            if(percentage >= 100) {
                direction = -1;
            }
            if(percentage <= 2) {
                direction = 1;
            }
        }
    }
    color[0] = (unsigned char)(color_list[index] >> 16) * percentage / 100;
    color[1] = (unsigned char)(color_list[index] >> 8 )* percentage / 100;
    color[2] = (unsigned char)(color_list[index])* percentage / 100;
    if(this_effect.user_mode) {
        for(size_t i = 0; i < COLOR_LED_ARGB_NUMBER; i++) {
            this_effect.display_color[i] = this_effect.user_color[i] * percentage / 100;
        }
    } else {
        memset(&this_effect.display_color[ARGB_LED_RED_OFFSET], color[0], COLOR_LED_ARGB_NUMBER);
        memset(&this_effect.display_color[ARGB_LED_GREEN_OFFSET], color[1], COLOR_LED_ARGB_NUMBER);
        memset(&this_effect.display_color[ARGB_LED_BLUE_OFFSET], color[2], COLOR_LED_ARGB_NUMBER);
    }

#if COLOR_LED_ARGB_ENABLE
    color_led_write_cache(ARGB_LED_DEVICE, this_effect.display_color);
#endif

#if COLOR_LED_RGB_ENABLE
    // RGB 无用户自定义模式
    if(!this_effect.user_mode) {
        color_led_write_cache(RGB_LED_DEVICE, color);
    } else {
        color[RGB_LED_RED_OFFSET] = this_effect.user_color[ARGB_LED_RED_OFFSET];
        color[RGB_LED_GREEN_OFFSET] = this_effect.user_color[ARGB_LED_GREEN_OFFSET];
        color[RGB_LED_BLUE_OFFSET] = this_effect.user_color[ARGB_LED_BLUE_OFFSET];
        color_led_write_cache(RGB_LED_DEVICE, color);
    }
#endif
}



// 记录碰撞位置用于局部爆炸效果
static int game_explosion_pos = -1;
static unsigned char game_explosion_cnt = 0;

// 辅助函数：生成新灯珠（从最左边位置0开始）
static void spawn_new_pulse(void)
{
    for (int i = 0; i < GAME_PULSE_MAX; i++) {
        if (!game_pulses[i].active) {
            game_pulses[i].pos = 0;  // 固定从最左边开始
            game_pulses[i].color_idx = rand32() % GAME_COLOR_MAX;
            game_pulses[i].active = 1;
            printf_lite("Spawned new pulse[%d] at Pos=0 Color=%d\n",
                       i, game_pulses[i].color_idx);
            break;
        }
    }
}

static void game_restart(void)
{
    memset(game_pulses, 0, sizeof(game_pulses));
    memset(bullet_pulses, 0, sizeof(bullet_pulses));
    game_move_counter = 0;
    game_eliminate_idx = -1;
    game_explosion_pos = -1;
    game_explosion_cnt = 0;
    spawn_new_pulse();  // 立即生成第一个灯珠
    printf_lite("Game Restart!\n");
}

static void color_led_game_logic_step(void)
{
    if (this_effect.effect != COLOR_LED_EFFECT_RUNNING_LIGHT) return;

    // 1. 局部爆炸效果（优先处理）
    if (game_explosion_cnt > 0) {
        game_explosion_cnt--;
        memset(this_effect.display_color, 0, COLOR_LED_ARGB_NUMBER * 3);

        if (game_explosion_cnt % 2) {
            // 闪烁碰撞点附近5个灯珠（位置±2范围内）
            for (int offset = -2; offset <= 2; offset++) {
                int p = game_explosion_pos + offset;
                if (p >= 0 && p < COLOR_LED_ARGB_NUMBER) {
                    this_effect.display_color[p + ARGB_LED_GREEN_OFFSET] = 0xFF;
                    this_effect.display_color[p + ARGB_LED_RED_OFFSET]   = 0xFF;
                    this_effect.display_color[p + ARGB_LED_BLUE_OFFSET]  = 0xFF;
                }
            }
        }

#if COLOR_LED_ARGB_ENABLE
        color_led_write_cache(ARGB_LED_DEVICE, this_effect.display_color);
#endif
        return;
    }

    // 2. 处理按键消除结果（hit最前面灯珠）
    if (game_eliminate_idx >= 0 && game_eliminate_idx < GAME_PULSE_MAX) {
        if (game_pulses[game_eliminate_idx].active) {
            printf_lite("Eliminated! pulse[%d] Pos=%d Color=%d\n",
                       game_eliminate_idx, game_pulses[game_eliminate_idx].pos,
                       game_pulses[game_eliminate_idx].color_idx);
            // 触发局部爆炸
            game_explosion_pos = game_pulses[game_eliminate_idx].pos;
            game_explosion_cnt = 6;
            game_pulses[game_eliminate_idx].active = 0;
            spawn_new_pulse();
        }
        game_eliminate_idx = -1;
    }

    // 3. 步进控制：500ms移动一次
    int should_move = 0;
    if (++game_move_counter >= 5) {
        game_move_counter = 0;
        should_move = 1;
    }

    if (should_move) {
        // 移动灯珠 (从左到右)
        for (int i = 0; i < GAME_PULSE_MAX; i++) {
            if (game_pulses[i].active) {
                game_pulses[i].pos++;
            }
        }

        // 移动子弹 (从右到左)
        for (int i = 0; i < GAME_BULLET_MAX; i++) {
            if (!bullet_pulses[i].active) continue;
            if (bullet_pulses[i].pos == 0) {
                bullet_pulses[i].active = 0;
                continue;
            }
            bullet_pulses[i].pos--;
        }

        // 失败判定：灯珠到达终点
        for (int i = 0; i < GAME_PULSE_MAX; i++) {
            if (game_pulses[i].active && game_pulses[i].pos >= COLOR_LED_ARGB_NUMBER) {
                printf_lite("Game Over: Mission Failed\n");
                game_restart();
                return;
            }
        }
    }

    // 4. 碰撞检测：子弹只与最前面的灯珠（位置最靠右）反应
    for (int i = 0; i < GAME_BULLET_MAX; i++) {
        if (!bullet_pulses[i].active) continue;

        // 找到最前面的灯珠（位置最靠右）
        int target = -1, furthest_pos = -1;
        for (int j = 0; j < GAME_PULSE_MAX; j++) {
            if (game_pulses[j].active && game_pulses[j].pos > furthest_pos) {
                furthest_pos = game_pulses[j].pos;
                target = j;
            }
        }

        if (target == -1) continue;  // 没有灯珠

        // 检查子弹是否碰到最前面的灯珠
        int diff = abs(bullet_pulses[i].pos - game_pulses[target].pos);
        if (diff <= 1) {
            if (bullet_pulses[i].color_idx == game_pulses[target].color_idx) {
                // 颜色一致：两者消失，触发局部爆炸
                game_explosion_pos = game_pulses[target].pos;
                game_explosion_cnt = 6;
                game_pulses[target].active = 0;
                bullet_pulses[i].active = 0;
                printf_lite("Collision! Bullet[%d] hit Pulse[%d] at Pos=%d\n",
                           i, target, game_pulses[target].pos);
                spawn_new_pulse();
            } else {
                // 颜色不一致：只消除子弹
                bullet_pulses[i].active = 0;
                printf_lite("Bullet[%d] color mismatch, removed\n", i);
            }
            break;  // 子弹只与第一个碰到的灯珠反应
        }
    }

    // 5. 生成新灯珠（每移动一次尝试生成）
    if (should_move && (rand32() % 8 == 0)) {
        spawn_new_pulse();
    }

    // 6. 渲染：每帧都渲染
    memset(this_effect.display_color, 0, COLOR_LED_ARGB_NUMBER * 3);

    // 绘制灯珠
    for (int i = 0; i < GAME_PULSE_MAX; i++) {
        if (game_pulses[i].active) {
            int p = game_pulses[i].pos;
            int c = game_pulses[i].color_idx;
            this_effect.display_color[p + ARGB_LED_GREEN_OFFSET] = game_color_table[c][1];
            this_effect.display_color[p + ARGB_LED_RED_OFFSET]   = game_color_table[c][0];
            this_effect.display_color[p + ARGB_LED_BLUE_OFFSET]  = game_color_table[c][2];
        }
    }

    // 绘制子弹（亮度减半）
    for (int i = 0; i < GAME_BULLET_MAX; i++) {
        if (bullet_pulses[i].active) {
            int p = bullet_pulses[i].pos;
            int c = bullet_pulses[i].color_idx;
            this_effect.display_color[p + ARGB_LED_GREEN_OFFSET] += game_color_table[c][1] / 2;
            this_effect.display_color[p + ARGB_LED_RED_OFFSET]   += game_color_table[c][0] / 2;
            this_effect.display_color[p + ARGB_LED_BLUE_OFFSET]  += game_color_table[c][2] / 2;
        }
    }

#if COLOR_LED_ARGB_ENABLE
    color_led_write_cache(ARGB_LED_DEVICE, this_effect.display_color);
#endif
}

static void color_led_running_light_function(unsigned int flag)
{
    if (flag) {
        game_restart();
    }

    color_led_game_logic_step();

#if COLOR_LED_ARGB_ENABLE
    color_led_write_cache(ARGB_LED_DEVICE, this_effect.display_color);
#endif
}

void color_led_game_key_pressed(int key_id)
{
    if (this_effect.effect != COLOR_LED_EFFECT_RUNNING_LIGHT) return;
    if (key_id < 1 || key_id > GAME_COLOR_MAX) return;

    int color_idx = key_id - 1;

    // 找到最前面的灯珠（位置最靠右的活跃灯珠）
    int target = -1, furthest_pos = -1;
    for (int i = 0; i < GAME_PULSE_MAX; i++) {
        if (game_pulses[i].active && game_pulses[i].pos > furthest_pos) {
            furthest_pos = game_pulses[i].pos;
            target = i;
        }
    }

    // 检查是否在可击中位置（最后 5 颗灯珠）
    if (target != -1 && furthest_pos >= (COLOR_LED_ARGB_NUMBER - 5)) {
        if (game_pulses[target].color_idx == color_idx) {
            // 颜色一致：记录要消除的灯珠索引
            game_eliminate_idx = target;
            printf_lite("Key Hit! Eliminate pulse[%d] Color=%d\n", target, color_idx);
            return;
        }
    }

    // 没击中：发射子弹（从右向左飞行）
    for (int i = 0; i < GAME_BULLET_MAX; i++) {
        if (!bullet_pulses[i].active) {
            bullet_pulses[i].pos = COLOR_LED_ARGB_NUMBER - 1;
            bullet_pulses[i].color_idx = color_idx;
            bullet_pulses[i].active = 1;
            printf_lite("Key Miss! Fire bullet Color=%d Pos=%d\n", color_idx, bullet_pulses[i].pos);
            break;
        }
    }
}

void color_led_set_effect(unsigned int effect)
{
    if(this_public.enable) {
        this_public.display_flag = 1;
        this_effect.user_mode = 0;
        this_effect.effect = effect;
        switch (this_effect.effect) {
        case COLOR_LED_EFFECT_NULL:
            this_effect.value = 0;
            this_public.display_handler = color_led_clear;
            break;

        case COLOR_LED_EFFECT_ON:
            this_effect.value = 0;
            this_public.display_handler = color_led_on_function;
            break;

        case COLOR_LED_EFFECT_BREATHE:
            this_effect.value = 5;
            this_public.display_handler = color_led_breathe_function;
            break;

        case COLOR_LED_EFFECT_RUNNING_LIGHT:
            this_effect.value = 0x00020103;
            this_public.display_handler = color_led_running_light_function;
            break;

        default:
            this_public.display_handler = 0;
            break;
        }
    }
}

void color_led_user_effect(unsigned int effect, unsigned char user_color[COLOR_LED_ARGB_NUMBER * 3], unsigned int value)
{
    if(this_public.enable && user_color) {
        // 刷新标记
        this_public.display_flag = 1;
        // 设置用户自定义模式
        this_effect.user_mode = 1;
        this_effect.effect = effect;
        this_effect.value = value;
        if(user_color) {
            memcpy(this_effect.user_color, user_color, COLOR_LED_ARGB_NUMBER * 3);
        }

        switch (this_effect.effect) {
        case COLOR_LED_EFFECT_NULL:
            this_effect.value = 0;
            this_public.display_handler = color_led_clear;
            break;

        case COLOR_LED_EFFECT_ON:
            this_effect.value = 0;
            this_public.display_handler = color_led_on_function;
            break;

        case COLOR_LED_EFFECT_BREATHE:
            this_effect.value = 5;
            this_public.display_handler = color_led_breathe_function;
            break;

        case COLOR_LED_EFFECT_RUNNING_LIGHT:
            this_public.display_handler = color_led_running_light_function;
            break;

        default:
            this_public.display_handler = 0;
            break;
        }
    }
}

unsigned char color_led_effect_get()
{
    return this_effect.effect;
}

void color_led_running_light_config(unsigned int value)
{
    this_effect.value = value;
}


static u8 color_led_idle_query(void)
{
    return !this_effect.effect;
}

REGISTER_LP_TARGET(color_led_target) = {
    .name = "color_led",
    .is_idle = color_led_idle_query,
};
#else
__attribute__((weak)) void color_led_disable()
{

}

__attribute__((weak)) void color_led_enable()
{

}

__attribute__((weak)) void color_led_set_effect(unsigned int effect)
{

}
__attribute__((weak)) void color_led_user_effect(unsigned int effect, unsigned char user_color[COLOR_LED_ARGB_NUMBER * 3], unsigned int value)
{

}
__attribute__((weak)) unsigned char color_led_effect_get()
{
    return 0;
}

__attribute__((weak)) void color_led_running_light_config(unsigned int value)
{

}

__attribute__((weak)) unsigned char color_led_state_get()
{
    return 0;
}

#endif

