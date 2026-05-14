#ifndef THERMISTOR_HEADER
#define THERMISTOR_HEADER

#include "includes.h"
#include "gpadc.h"
#include "gpio.h"
#include "asm/gpadc_hw.h"

typedef struct struct_thermistor_device {
    const unsigned short thermistor_resistance_number;
    float pull_up_resistance;
    void* check_device_timer;
    unsigned char device_response_number;
    unsigned char check_device_number;
} thermistor_device_struct;

void thermistor_device_switch(unsigned char enable);
unsigned char thermistor_device_exist();
int thermistor_temperature_get(void);
#endif


