#include <stdio.h>
#include <unistd.h>
#include "ohos_init.h"
#include "cmsis_os2.h"

osMutexId_t mutex1, mutex2;

// 任务函数 - 高优先级
void mythread(void *argument)
{
    while(1)
    {
        osMutexAcquire(mutex1, osWaitForever);
        printf("welcome to 山东科技大学\n");
        osMutexRelease(mutex2);
        
        // 增加延时以延长交替时间
        osDelay(500); // 延时500毫秒
    }
}

// 任务函数 - 低优先级
void mythread1(void *argument)
{
    while(1)
    {
        osMutexAcquire(mutex2, osWaitForever);
        printf("welcome to 华清远见\n");
        osMutexRelease(mutex1);
        
        // 增加延时以延长交替时间
        osDelay(500); // 延时500毫秒
    }
}

static void main(void)
{
    // 创建并初始化两个互斥锁
    mutex1 = osMutexNew(NULL);
    if(mutex1 != NULL) {
        printf("create mutex1 ok id is %p\n", mutex1);
    }
    
    mutex2 = osMutexNew(NULL);
    if(mutex2 != NULL) {
        printf("create mutex2 ok id is %p\n", mutex2);
    }
    
    osThreadAttr_t attr;
    // 初始化线程属性
    attr.name = "thread1";
    attr.attr_bits = 0;
    attr.cb_mem = NULL;
    attr.cb_size = 0;
    attr.stack_mem = NULL;
    attr.stack_size = 1024;
    attr.priority = 32; // 高优先级
    
    osThreadId_t tid, tid1;

    // 创建高优先级任务
    tid = osThreadNew(mythread, NULL, &attr);
    
    // 修改属性创建低优先级任务
    attr.name = "thread2";
    attr.priority = 10; // 设置明显较低的优先级
    
    // 创建低优先级任务
    tid1 = osThreadNew(mythread1, NULL, &attr);
    
    printf("Threads created: high priority=%d, low priority=%d\n", 
           osThreadGetPriority(tid), osThreadGetPriority(tid1));
}

// 声明入口函数
SYS_RUN(main);