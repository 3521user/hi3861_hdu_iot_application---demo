#include <stdio.h>
#include <unistd.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "hal_bsp_aw2013.h"

// RGB控制任务
static void RGBControlTask(void)
{
    // 初始化AW2013
    if (AW2013_Init() != 0) {
        printf("AW2013初始化失败!\n");
        return;
    }
    
    printf("AW2013初始化成功,开始颜色控制...\n");
    
    AW2013_Control_Red(0);
    AW2013_Control_Green(0);
    AW2013_Control_Blue(255);
}

// 创建RGB控制任务
static void RGBControlExample(void)
{
    osThreadAttr_t attr;
    
    attr.name = "RGBControlTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024 * 4; // 4KB堆栈空间
    attr.priority = 25; // 优先级设置为25
    
    if (osThreadNew((osThreadFunc_t)RGBControlTask, NULL, &attr) == NULL) {
        printf("创建RGB控制任务失败!\n");
    }
}

// 模块初始化入口
SYS_RUN(RGBControlExample);