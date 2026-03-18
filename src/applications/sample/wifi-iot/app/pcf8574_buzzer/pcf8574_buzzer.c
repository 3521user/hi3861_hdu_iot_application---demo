#include <stdio.h>
#include <unistd.h>  //作用是声明
#include "ohos_init.h"  //鸿蒙Os初始化
#include "cmsis_os2.h"  //鸿蒙Os相关的函数接口头文件
#include "cmsis_os.h"  //鸿蒙Os相关的函数接口头文件
#include "hal_bsp_pcf8574.h"

void task()
{
        PCF8574_Write(6);
        sleep(1);
     
}
void static main(int argc, char const *argv[])
{
    //1、初始化IO引脚
    PCF8574_Init();
    //2、使用iic选中当前的pcf8574
    //3、发送引脚对应的十进制等

    osThreadAttr_t attr;
   // 初始化attr
   attr.name="thread1";
   attr.attr_bits=0;
   attr.cb_mem=NULL;//NULL。系统默认分配，为什么-基于操作系统MMC自动管理
   attr.cb_size=0;
   attr.stack_mem=NULL;
   attr.stack_size=1024;//1024byte
   attr.priority=32;//优先级
    //创建1个任务
    osThreadNew(task, NULL, &attr);
    
}


SYS_RUN(main);