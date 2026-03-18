#include "cmsis_os2.h"
#include <stdio.h>
#include "ohos_init.h"  //鸿蒙os初始化
#include "hal_bsp_ssd1306.h"
void static main(int argc, char const *argv[])
{
    int i=0;
    SSD1306_Init();
    SSD1306_CLS();
    while (1)
    {   
        char buf[32]={};
        i++;
        sleep(1);
        sprintf(buf,"num:%d",i);
        SSD1306_ShowStr(0,1,buf,8);
    }
}
// 模块初始化入口
SYS_RUN(main);