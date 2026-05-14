#ifndef APP_DEFAULT_MSG_HANDLER_H
#define APP_DEFAULT_MSG_HANDLER_H


#include "system/includes.h"
#include "system/event.h"

int app_default_msg_handler(int *msg);
void app_common_key_msg_handler(int *msg);
int app_common_device_event_handler(int *msg);

const char *msg_from_str(int from);
const char *app_msg_str(int msg);
const char *app_mode_str(int mode);
const char *battery_msg_str(int msg);
void print_msg_info(int msg0, int msg1, int msg2, int mode_name);

#endif

