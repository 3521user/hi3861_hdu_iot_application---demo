#include "cmsis_os2.h"
#include <stdio.h>
#include "ohos_init.h"  //鸿蒙os初始化
#include "hi_io.h"
#include "hi_uart.h"

#define POWER_ON  "{\"control\":{\"power\":\"on\"}}" 
#define TURN_RUN "{\"control\":{\"turn\":\"run\",\"pwm\":{\"L_Motor\":390,\"R_Motor\":410}}}"
static int main()
{

    //1、打开IO11 和 IO12号引脚引脚功能为串口通信功能  
     hi_io_set_func(HI_IO_NAME_GPIO_11, HI_IO_FUNC_GPIO_11_UART2_TXD);
    hi_io_set_func(HI_IO_NAME_GPIO_12,HI_IO_FUNC_GPIO_12_UART2_RXD);
    //2、初始化串口 规定参数 起始位、数据位、有无校验位、通信速度、停止位等
    hi_uart_attribute param;
    param.baud_rate=115200;
    param.data_bits=8;
    param.parity=0;
    param.stop_bits=1;

    hi_uart_init(HI_UART_IDX_2, &param,NULL);

    //3、使用串口发送数据给底层驱动板---电机前进指令

    //打开电机
    hi_uart_write(HI_UART_IDX_2,POWER_ON,sizeof(POWER_ON));
    sleep(1);
    //前进
    hi_uart_write(HI_UART_IDX_2,TURN_RUN,sizeof(TURN_RUN));

    while (1)
    {
        
    }
    

}



SYS_RUN(main);

