#include "app_config.h"
#include "system/includes.h"

void my_task()
{
    int tmp = 1;
    while (1)
    {
        charlieplex_led_set_level(tmp);
        tmp = tmp%4+1;
        os_time_dly(1000);
        r_printf("my_task runing set led level: %d\n", tmp);
    }
}

void test_demo()
{
    int err = task_create(my_task, NULL, "my_task");
    if (err != OS_NO_ERR)
    {
        r_printf("creat fail %x\n", err);
    }
    
}