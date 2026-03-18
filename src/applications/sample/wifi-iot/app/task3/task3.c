#include "cmsis_os2.h"
#include <stdio.h>
#include "ohos_init.h"  //鸿蒙os初始化
#include "hal_bsp_sht20.h"
#include "hal_bsp_pcf8574.h"
#include "hal_bsp_aw2013.h"
#include "hal_bsp_ssd1306.h"
#include "hal_bsp_ap3216c.h"

static int main()
{
    AW2013_Init();
    SSD1306_Init();
    SSD1306_CLS();
    AP3216C_Init();
    uint16_t irData;
    uint16_t light;
    uint16_t pos;
    int i = 0;
    while (1)
    {
        
        AP3216C_ReadData(&irData,&light,&pos);
        printf("irData:%d,light:%d,pos:%d \n",irData,light,pos);
        
        if(pos < 1)
        {
            i++;
            PCF8574_Init();
            SSD1306_Init();
            SSD1306_CLS();
            char buf[32]={};
            PCF8574_Write(1);
            sprintf(buf,"HelloWorld",i);
            SSD1306_ShowStr(0,1,buf,8);
        }
        
    }
}
SYS_RUN(main);