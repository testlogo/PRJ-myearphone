#ifndef TEMPERATURE_HEADER
#define TEMPERATURE_HEADER 

#include "sdk_config.h"
#include "app_config.h"

typedef enum {
#if THERMISTOR_DEVICE_ENABLE
    THERMISTOR_DEVICE,
#endif
    TEMPERATURE_DEVICE_END,
} device_list;

typedef struct struct_temperature_device {
    void (*device_switch)(unsigned char enable);
    int (*device_temperature_get)(void);
    unsigned char (*device_exist)(void);
} temperature_device_struct;

void temperature_device_switch(unsigned char enable);

#endif
