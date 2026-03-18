#include "cmsis_os2.h"
#include <stdio.h>
#include "ohos_init.h"  //鸿蒙os初始化
#include "hal_bsp_ap3216c.h"
#include "hal_bsp_ssd1306.h"
#include "hal_bsp_pcf8574.h"
static int main()
{
    PCF8574_Init();
    AP3216C_Init();
    SSD1306_Init();
    SSD1306_CLS();
    SSD1306_ShowStr(0,0,"Hello World",16);
    uint16_t irData;
    uint16_t light;
     uint16_t pos;
     uint8_t control=6;
     PCF8574_Write(control);//全关
    while (1)
    {
        AP3216C_ReadData(&irData,&light,&pos);
        printf("irData:%d,light:%d,pos:%d \n",irData,light,pos);
        if (light < 50)
        {
            //补光，开灯
            control &= ~(1<<2);//只把p2位变成0，其他位不变
            PCF8574_Write(control);
        }
        else if (light > 80)
        {
            //补暗，关灯
            control |= 1<<2;//只把p2位变成1，其他位不变
            PCF8574_Write(control);
        }
        if (pos > 60)
        {
            //开蜂鸣器，开屏幕
            control &= ~(1<<1);//只把p1位变成0，其他位不变
            PCF8574_Write(control);
            SSD1306_ON();
        }
        else
        {
            //关蜂鸣器，关屏幕
            control |= 1<<1;//只把p1位变成1，其他位不变
            PCF8574_Write(control);          
            SSD1306_OFF();
        }
        sleep(1);
    }
    
}




SYS_RUN(main);
