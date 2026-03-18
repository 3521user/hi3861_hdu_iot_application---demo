#include <stdio.h>
#include <unistd.h>  //作用是声明
#include "ohos_init.h"  //鸿蒙Os初始化
#include "cmsis_os2.h"  //鸿蒙Os相关的函数接口头文件

//任务函数
void mythread(void *argument)
{
    while(1)
    {
        printf("welcome to 山东科技大学\n");
        sleep(1);
    }
}

void mythread2(void *argument)
{
    while(1)
    {
        printf("welcome to 华清远见\n");
        sleep(1);
    }
}

static void main(void)
{
    osThreadAttr_t attr;
   // 初始化attr
   attr.name="thread1";
   attr.attr_bits=0;
   attr.cb_mem=NULL;//NULL。系统默认分配，为什么-基于操作系统MMC自动管理
   attr.cb_size=0;
   attr.stack_mem=NULL;
   attr.stack_size=1024;//1024byte
   attr.priority=32;//优先级
   osThreadId_t tid;

   osThreadAttr_t attr2;
   // 初始化attr
   attr2.name="thread2";
   attr2.attr_bits=0;
   attr2.cb_mem=NULL;//NULL。系统默认分配，为什么-基于操作系统MMC自动管理
   attr2.cb_size=0;
   attr2.stack_mem=NULL;
   attr2.stack_size=1024;//1024byte
   attr2.priority=33;//优先级
   osThreadId_t tid2;

    // 创建一个任务
    //第一个参数：任务回调函数地址-定义的是创建这个任务完成的功能
    //typedef void (*osThreadFunc_t) (void *argument);
    //第二个：个任务传递参数
    //第三个：设置任务属性，优先级，开辟内存空间等
    tid=osThreadNew(mythread,NULL,&attr);
    tid2=osThreadNew(mythread2,NULL,&attr2);
}

//基于鸿蒙内核框架开发
//声明入口函数
SYS_RUN(main);//提供有接口框架
