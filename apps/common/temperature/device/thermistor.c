#include "thermistor.h"
#include "timer.h"
#include "sdk_config.h"
#include "app_config.h"


//unit : K Ohm
static const float thermistor_resistance_list[] = {
    //  -20°c ~ +79°c
#if 0
    971.07, 916.30, 865.01, 816.97, 771.93, 729.68, 689.83, 652.42, 617.32, 584.34,
    553.36, 524.07, 496.54, 470.64, 446.28, 423.34, 401.62, 381.17, 361.89, 343.73,
    326.60, 310.35, 295.02, 280.56, 266.89, 253.99, 241.74, 230.15, 219.20, 208.85,
    199.04, 189.73, 180.91, 172.56, 164.65, 157.14, 150.00, 143.23, 136.81, 130.71,
    124.93, 119.42, 114.18, 109.21, 104.49, 100.00, 95.710, 91.641, 87.761, 84.072,
    80.562, 77.202, 74.013, 70.963, 68.063, 65.303, 62.664, 60.144, 57.744, 55.464,
    53.274, 51.175, 49.185, 47.275, 45.445, 43.705, 42.035, 40.425, 38.895, 37.435,
    36.036, 34.696, 33.406, 32.176, 30.996, 29.866, 28.786, 27.746, 26.756, 25.796,
    24.886, 24.006, 23.156, 22.356, 21.576, 20.836, 20.116, 19.436, 18.766, 18.136,
    17.526, 16.936, 16.376, 15.826, 15.306, 14.806, 14.315, 13.855, 13.405, 12.765,
#else
    97.603, 92.094, 86.930, 82.087, 77.544, 73.279, 69.275, 65.514, 61.980, 58.658,
    55.534, 52.595, 49.829, 47.225, 44.772, 42.462, 40.284, 38.230, 36.294, 34.466,
    32.742, 31.113, 29.575, 28.122, 26.749, 25.451, 24.223, 23.061, 21.962, 20.921,
    19.936, 19.002, 18.118, 17.280, 16.485, 15.731, 15.016, 14.337, 13.693, 13.081,
    12.500, 11.948, 10.925, 10.451, 11.423, 10.000, 9.570,  9.162,  8.773,  8.403,
    8.051,  7.715,  7.395,  7.090,  6.799,  6.522,  6.257,  6.005,  5.764,  5.534,
    5.315,  5.105,  4.905,  4.713,  4.530,  4.355,  4.188,  4.028,  3.875,  3.729,
    3.589,  3.455,  3.326,  3.203,  3.086,  2.973,  2.865,  2.761,  2.662,  2.566,
    2.475,  2.387,  2.303,  2.223,  2.145,  2.071,  1.999,  1.931,  1.865,  1.801,
    1.741,  1.682,  1.626,  1.572,  1.520,  1.470,  1.422,  1.375,  1.331,  1.288,
#endif
};

static thermistor_device_struct thermistor_device = {
    .thermistor_resistance_number = sizeof(thermistor_resistance_list)/sizeof(thermistor_resistance_list[0]),
    .pull_up_resistance = 0,
    .check_device_timer = 0,
    .device_response_number = 0,
    .check_device_number = 0,
};

static float get_current_resistance()
{
#if THERMISTOR_DEVICE_ENABLE
    unsigned int adc_value = adc_get_value(THERMISTOR_DETECTION_CHANNEL);
    if(ADC_MAXIMUM_VALUE - adc_value) {
        return (float)(thermistor_device.pull_up_resistance * adc_value) / (float)(ADC_MAXIMUM_VALUE - adc_value);
    }
#endif
    return 0xffff;
}

int thermistor_temperature_get(void)
{
#if THERMISTOR_DEVICE_ENABLE
    if(thermistor_device.thermistor_resistance_number) {
        float resistance = get_current_resistance();
        if(resistance > thermistor_resistance_list[0]) {
            return -0xff;
        }
        if(resistance < thermistor_resistance_list[thermistor_device.thermistor_resistance_number - 1]) {
            return 0xff;
        }
#if 0
        for(unsigned short i = 0; i < thermistor_device.thermistor_resistance_number; i++) {
            if (resistance >= thermistor_resistance_list[i]) {
                return i - 20;
            }
        }
#else
        int lookup_value = 0, maximum_value  = thermistor_device.thermistor_resistance_number - 1, minimum_value = 0;
        while (minimum_value <= maximum_value) {
            lookup_value = minimum_value + (maximum_value - minimum_value) / 2;
            // if(resistance == thermistor_resistance_list[lookup_value]) {
            //     break;
            // }
            if(thermistor_resistance_list[lookup_value] < resistance) {
                // @顺序表
                // minimum_value = lookup_value + 1;
                // @倒序表
                maximum_value = lookup_value - 1;
            } else {
                // @顺序表
                // maximum_value = lookup_value - 1;
                // @倒序表
                minimum_value = lookup_value + 1;
            }
        }
        return lookup_value - 20;
#endif
    }
#endif
    return -0xffff;
}

static void thermistor_check_device(void* private)
{
#if THERMISTOR_DEVICE_ENABLE
    unsigned int adc_value = adc_get_value(THERMISTOR_DETECTION_CHANNEL);

    if(thermistor_device.device_response_number >= THERMISTOR_DEVICE_CHECK_NUMBER / 4) {
#if THERMISTOR_DETECTION_UP
        gpio_set_mode(IO_PORT_SPILT(THERMISTOR_DETECTION_PIN), PORT_INPUT_PULLUP_10K);
#else
        gpio_set_mode(IO_PORT_SPILT(THERMISTOR_DETECTION_PIN), PORT_INPUT_FLOATING);
#endif
        printf("[thermistor.c] device_response_number %d\n", thermistor_device.device_response_number);
        if(thermistor_device.check_device_timer) {
            usr_timer_del(thermistor_device.check_device_timer);
            thermistor_device.check_device_timer = 0;
        }
        thermistor_device.check_device_number = 0;
        return ;
    }

    if(thermistor_device.check_device_number) {
        //r_printf("[thermistor.c] thermistor_device.check_device_number %d\n", thermistor_device.check_device_number);
        if(thermistor_device.check_device_number > THERMISTOR_DEVICE_CHECK_NUMBER / 2) {
            gpio_set_mode(IO_PORT_SPILT(THERMISTOR_DETECTION_PIN), PORT_INPUT_PULLUP_10K);
            if(thermistor_device.check_device_number <= THERMISTOR_DEVICE_CHECK_NUMBER - 1) {
                r_printf("[thermistor.c] thermistor_check_adc_value %d\n", adc_value);
                if(adc_value > ADC_MAXIMUM_VALUE - 50) {
                } else {
                    thermistor_device.device_response_number++;
                }
            }
        } else {
            gpio_set_mode(IO_PORT_SPILT(THERMISTOR_DETECTION_PIN), PORT_INPUT_PULLDOWN_10K);
            if(thermistor_device.check_device_number <= THERMISTOR_DEVICE_CHECK_NUMBER / 2 - 1) {
                y_printf("[thermistor.c] thermistor_check_adc_value %d\n", adc_value);
                if(adc_value < 50) {
                } else {
                    thermistor_device.device_response_number++;
                }
            }
        }
        thermistor_device.check_device_number--;

        if(!thermistor_device.check_device_number) {
#if THERMISTOR_DETECTION_UP
            gpio_set_mode(IO_PORT_SPILT(THERMISTOR_DETECTION_PIN), PORT_INPUT_PULLUP_10K);
#else
            gpio_set_mode(IO_PORT_SPILT(THERMISTOR_DETECTION_PIN), PORT_INPUT_FLOATING);
#endif
            printf("[thermistor.c] device_response_number %d\n", thermistor_device.device_response_number);
            if(thermistor_device.check_device_timer) {
                usr_timer_del(thermistor_device.check_device_timer);
                thermistor_device.check_device_timer = 0;
            }
        }
    }
#endif
}

void thermistor_device_switch(unsigned char enable)
{
#if THERMISTOR_DEVICE_ENABLE
    if(!thermistor_device.thermistor_resistance_number) {
        return ;
    }
    if(!thermistor_device.pull_up_resistance) {
#if THERMISTOR_DETECTION_UP
        if(THERMISTOR_DETECTION_PIN == IO_PORT_DP) {
            thermistor_device.pull_up_resistance = 1.5;
        } else if(THERMISTOR_DETECTION_PIN == IO_PORT_DM) {    
            thermistor_device.pull_up_resistance = 180;
        } else {
            thermistor_device.pull_up_resistance = 10;
        }
#else
        thermistor_device.pull_up_resistance = THERMISTOR_EXTERNAL_RESISTORS;
#endif
    }
    thermistor_device.check_device_number = THERMISTOR_DEVICE_CHECK_NUMBER;
    thermistor_device.device_response_number = 0;
    r_printf("[thermistor.c] thermistor switch %d", enable);
    if(enable) {
        adc_add_sample_ch(THERMISTOR_DETECTION_CHANNEL);
#if THERMISTOR_DETECTION_UP
        gpio_set_mode(IO_PORT_SPILT(THERMISTOR_DETECTION_PIN), PORT_INPUT_PULLUP_10K);
#else
        gpio_set_mode(IO_PORT_SPILT(THERMISTOR_DETECTION_PIN), PORT_INPUT_FLOATING);
#endif
        gpio_set_function(IO_PORT_SPILT(THERMISTOR_DETECTION_PIN), PORT_FUNC_GPADC);

        if(!thermistor_device.check_device_timer) {
            thermistor_device.check_device_timer = (void*)usr_timer_add((void*)300, thermistor_check_device, 300, 1);
        }
    } else {
        if(thermistor_device.check_device_timer) {
            usr_timer_del(thermistor_device.check_device_timer);
            thermistor_device.check_device_timer = 0;
        }
        adc_delete_ch(THERMISTOR_DETECTION_CHANNEL);
        gpio_set_mode(IO_PORT_SPILT(THERMISTOR_DETECTION_PIN), PORT_HIGHZ);
        gpio_disable_function(IO_PORT_SPILT(THERMISTOR_DETECTION_PIN), PORT_FUNC_GPADC);
    }
#endif
}

unsigned char thermistor_device_exist()
{
#if THERMISTOR_DEVICE_ENABLE
    if(thermistor_device.device_response_number >= THERMISTOR_DEVICE_CHECK_NUMBER / 4) {
        return 1;
    }
#endif
    return 0;
}

