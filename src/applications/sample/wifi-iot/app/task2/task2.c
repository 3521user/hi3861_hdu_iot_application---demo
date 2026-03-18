#include "cmsis_os2.h"
#include <stdio.h>
#include "ohos_init.h"  //鸿蒙os初始化
#include "hal_bsp_aw2013.h"
#include "hal_bsp_pcf8574.h"
osThreadId_t thread_id1;

osThreadId_t thread_id2;

osThreadFunc_t Task1()
{   
    AW2013_Init();
    while (1)  
    {   
        AW2013_Control_Red(1);
        AW2013_Control_Green(0);
        AW2013_Control_Blue(0);
        sleep(1);
        AW2013_Control_Red(0);
        AW2013_Control_Green(1);
        AW2013_Control_Blue(0);
        sleep(1);
        AW2013_Control_Red(0);
        AW2013_Control_Green(0);
        AW2013_Control_Blue(1);
        sleep(1);
        AW2013_Control_Red(75);
        AW2013_Control_Green(255);
        AW2013_Control_Blue(130);
        sleep(1);
    }
  
}
osThreadFunc_t Task2()
{   
    //1、初始化IO引脚
    PCF8574_Init();
    //2、使用iic选中当前的pcf8574
    //3、发送引脚对应的十进制等
    while (1)
    {
        //蜂鸣器不响，风扇转
      PCF8574_Write(3);//0000 0011
      sleep(2);
      PCF8574_Write(2);//0000 0010
      sleep(3);
    }
  
}
static int main(int argc, char const *argv[])
{


    //创建任务1，任务一的优先级为x，创建任务1的动作为循环的在监视器上打印"BoshanFried Meat
    osThreadAttr_t attr;
    attr.name="task1"; //任务名字
    attr.attr_bits=0; //属性位 0
    attr.cb_mem=NULL; //堆空间不用，写NULL
    attr.cb_size=0;  //大小为0
    attr.stack_mem=NULL;//栈空间 用，写NULL为随机分配
    attr.stack_size=1024;//大小为1024
    attr.priority=24; //优先级 为normal
    //1、任务执行的事，用一个函数来表示  2、给任务函数传递的参数 3、任务的属性
    thread_id1=osThreadNew(Task1,NULL, &attr);
    attr.name="task2"; //任务名字
    thread_id2=osThreadNew(Task2,NULL, &attr);    

    SSD1306_Init();
    SSD1306_CLS();
    

    return 0;
}



SYS_RUN(main);
