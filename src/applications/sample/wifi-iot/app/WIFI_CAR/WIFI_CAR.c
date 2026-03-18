#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include "ohos_init.h"
#include "hi_io.h"
#include "hi_uart.h"
#include "hal_bsp_wifi.h"
#include "wifi_device.h"
#include "lwip/netifapi.h"
#include "lwip/sockets.h"
#include "lwip/api_shell.h"
#include "cmsis_os2.h"

#define WIFI_NAME "婉婉伊人"
#define WIFI_PASS "15106505610"
#define SERVER_IP "192.168.124.62"
#define SERVER_PORT 8888
static int main(){
    //1.让小车连接WIFI
    WiFi_connectHotspots(WIFI_NAME,WIFI_PASS);
    printf("连接网络成功");
    

    // 创建客户端socket
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd == -1) {
        printf("socket创建失败\n");
        return -1;
    }
    printf("socket创建成功\n");

    // 设置服务端地址信息
    struct sockaddr_in saddr;
    saddr.sin_family = AF_INET;
    saddr.sin_port = htons(8888); // 服务端端口
    saddr.sin_addr.s_addr = inet_addr("127.0.0.1"); // 服务端IP

    // 连接服务端
    if (connect(sockfd, (struct sockaddr *)&saddr, sizeof(saddr)) == -1) {
        printf("连接服务端失败\n");
        return -1;
    }
    printf("连接服务端成功\n");

    // 接收服务端消息
    char buffer[1024];
    while (1) {
        memset(buffer, 0, sizeof(buffer));
        int len = recv(sockfd, buffer, sizeof(buffer) - 1, 0);
        if (len <= 0) {
            printf("服务端断开连接\n");
            break;
        }
        printf("收到服务端消息: %s", buffer);
    }

    // 关闭socket
    close(sockfd);
    return 0;
}






SYS_RUN(main);