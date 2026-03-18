#include "cmsis_os.h"
#include "stdio.h"
#include "unistd.h"
#include "ohos_init.h" 
//任务函数
//每隔1s打印"task1"
osThreadFunc_t task1(void)
{
   while (1)
   {
      printf("task1");
      sleep(1);
   }
}



//定时器回调函数
 //打印"timer"
osTimerFunc_t timer_cb(void)    
{
    printf("timer");
}
void static main(void)
{
    osThreadAttr_t attr;//变量类型 变量名字 变量--容器  
    attr.name="task1";
    attr.attr_bits=0;
    attr.cb_mem=NULL;
    attr.cb_size=0;
    attr.stack_mem=NULL;
    attr.stack_size=1024;
    attr.priority=osPriorityNormal;

    //创建1个任务
    osThreadNew(task1, NULL, &attr);
    //创建定时器
    osTimerId_t timer_id = osTimerNew(timer_cb,osTimerPeriodic,NULL,NULL); 
    //打开定时器
        //设置定时器为循环触发，每隔2s触发一次
        //1U=10ms
    osTimerStart(timer_id,200U);
}



SYS_RUN(main);