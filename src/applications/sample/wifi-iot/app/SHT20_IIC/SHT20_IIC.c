#include "cmsis_os2.h"
#include <stdio.h>
#include "ohos_init.h"  //鸿蒙os初始化
#include "hal_bsp_sht20.h"
#include "hal_bsp_pcf8574.h"
#include "hal_bsp_aw2013.h"
#include "hal_bsp_ssd1306.h"

char temp_humi[32];

static void main()
{
    SHT20_Init();
    PCF8574_Init();
    AW2013_Init();
    SSD1306_Init();
     SSD1306_CLS();
    float temp;
    float humi;
    int i=0;
    while (1)
    {
        SHT20_ReadData(&temp, &humi);
        printf("temp = %f, humi = %f\n", temp, humi);

      sprintf(temp_humi,"temp = %f, humi = %f\n", temp, humi);


        SSD1306_ShowStr(0,1,temp_humi,8);    

        if(temp > 27)
        {
            //0000 0111 风扇开，其余全关
            PCF8574_Write(7);
            AW2013_Control_Red(255);
            AW2013_Control_Green(0);
            AW2013_Control_Blue(0);
        }
        if(temp < 27)
        {
            //0000 0110  全关 
            PCF8574_Write(6);
            AW2013_Control_Red(0);
            AW2013_Control_Green(0);
            AW2013_Control_Blue(255);
        }
        sleep(1);
        i++;
        if (i == 3)
        {
          SSD1306_OFF();
        }
        if (i == 6)
        {
          SSD1306_ON();
        }
    }
}

SYS_RUN(main);
