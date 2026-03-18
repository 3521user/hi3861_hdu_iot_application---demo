#include "sound.h"

int json_data_init(char *uart_buff)
{
    hi_u8 recvBuff[200] = {0};
    int last_len = 0;
    hi_u8 *pbuff = recvBuff;
    int len = strlen(uart_buff);
    int distance = 0;
     //将接收到的数据, 拷贝给pbuff指针, 因为pbuf = recvBuff, 所以recvBuff == uart_buff;
   //     memcpy(recvBuff, uart_buff, len); 
        //pbuff指针移动到 读取到数据的末尾
      //  pbuff += len;

        // last_len 初始为 0     hahahahahaha   123
       // if(len < last_len){
            //如果此次读取的串口数据,小于了上次读取的串口数据, 则把pbuff指针重新回到起点
            //pbuff = recvBuff;   // 回到recvBuff的头位置
            printf("buff: %s\n", uart_buff);
            //解析json包
            distance = parse_json_data(uart_buff);
            printf("障碍物距离为%fcm\n",(float)distance/10);
            //memset((char *)recvBuff, 0, sizeof(recvBuff));
       // }
    //   last_len = len;
    //   memset((char *)uart_buff, 0, sizeof(uart_buff));

      return distance/10;
}