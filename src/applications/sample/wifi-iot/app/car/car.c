#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "hi_io.h"
#include "hi_uart.h"
#include "hal_bsp_wifi.h"
#include "wifi_device.h"
#include "lwip/netifapi.h"
#include "lwip/sockets.h"
#include "hal_bsp_aw2013.h"
#include "hal_bsp_ssd1306.h"
#include "hal_bsp_pcf8574.h"
#include "hal_bsp_sht20.h"
#include "cJSON.h"

// 网络配置
#define WIFI_SSID "yyy123456"
#define WIFI_PWD "15106505610"
#define SERVER_IP "192.168.39.128"
#define SERVER_PORT 8888

// 电机控制指令
#define POWER_ON "{\"control\":{\"power\":\"on\"}}" 
#define TURN_FORWARD "{\"control\":{\"turn\":\"run\",\"pwm\":{\"L_Motor\":290,\"R_Motor\":310}}}"
#define TURN_BACK "{\"control\":{\"turn\":\"back\",\"pwm\":{\"L_Motor\":290,\"R_Motor\":310}}}"
#define TURN_LEFT "{\"control\":{\"turn\":\"run\",\"pwm\":{\"L_Motor\":300,\"R_Motor\":350}}}"
#define TURN_RIGHT "{\"control\":{\"turn\":\"run\",\"pwm\":{\"L_Motor\":350,\"R_Motor\":300}}}"
#define POWER_STOP "{\"control\":{\"turn\":\"run\",\"pwm\":{\"L_Motor\":0,\"R_Motor\":0}}}"

// 设备状态掩码（文档中PCF8574引脚定义）
#define BUZZER_MASK 0x02  // 蜂鸣器
#define LIGHT_MASK  0x04  // 灯
#define FAN_MASK    0x01  // 风扇


// 全局变量
static int rgb_initialized = 0;       // RGB初始化标志
static int rgb_enabled = 0;           // RGB灯状态
static uint8_t device_status = 0x06;  // 默认：灯关、蜂鸣器关、风扇关
static int screen_enabled = 0;        // 屏幕状态标志
static osThreadId_t screen_task_id = NULL;

// 初始化PCF8574
static void pcf8574_init(void) {
    if (PCF8574_Init() != 0) {
        printf("PCF8574初始化失败!\n");
    } else {
        printf("PCF8574初始化成功\n");
        PCF8574_Write(device_status);
    }
}

// 初始化OLED和温湿度传感器
static void oled_sht_init(void) {
    if (SSD1306_Init() != 0) {
        printf("OLED初始化失败!\n");
    } else {
        printf("OLED初始化成功\n");
        SSD1306_CLS();
        SSD1306_OFF();
    }

    if (SHT20_Init() != 0) {
        printf("SHT20初始化失败!\n");
    } else {
        printf("SHT20初始化成功\n");
    }
}

// 更新设备状态
static void update_device_status(void) {
    PCF8574_Write(device_status);
    printf("设备状态更新: 灯=%s, 蜂鸣器=%s, 风扇=%s\n",
           (device_status & LIGHT_MASK) ? "关" : "开",
           (device_status & BUZZER_MASK) ? "关" : "开",
           (device_status & FAN_MASK) ? "开" : "关");
}

// 设备控制函数
static void control_light(int on) {
    on ? (device_status &= ~LIGHT_MASK) : (device_status |= LIGHT_MASK);
    printf("灯已%s\n", on ? "打开" : "关闭");
    update_device_status();
}

static void control_buzzer(int on) {
    on ? (device_status &= ~BUZZER_MASK) : (device_status |= BUZZER_MASK);
    printf("蜂鸣器已%s\n", on ? "打开" : "关闭");
    update_device_status();
}

static void control_fan(int on) {
    on ? (device_status |= FAN_MASK) : (device_status &= ~FAN_MASK);
    printf("风扇已%s\n", on ? "打开" : "关闭");
    update_device_status();
}

// 串口初始化
static void uart_init(void) {
    hi_io_set_func(HI_IO_NAME_GPIO_11, HI_IO_FUNC_GPIO_11_UART2_TXD);
    hi_io_set_func(HI_IO_NAME_GPIO_12, HI_IO_FUNC_GPIO_12_UART2_RXD);
    
    hi_uart_attribute uart_attr = {
        .baud_rate = 115200,
        .data_bits = 8,
        .stop_bits = 1,
        .parity = 0
    };
    hi_uart_init(HI_UART_IDX_2, &uart_attr, NULL);
}

// 发送电机指令
static void send_motor_cmd(const char *cmd) {
    if (cmd == NULL) return;
    hi_uart_write(HI_UART_IDX_2, (const hi_u8 *)cmd, strlen(cmd));
    usleep(10000);
}

// RGB灯控制
static void set_rgb_light(int on) {
    if (!rgb_initialized) {
        if (AW2013_Init() != 0) {  
            printf("AW2013初始化失败!\n");
            return;
        }
        rgb_initialized = 1;
        printf("AW2013初始化成功\n");
    }
    
    if (on) {
        // 开启RGB灯（文档中亮度控制范围0-255）
        AW2013_Control_Red(200);
        AW2013_Control_Green(150);
        AW2013_Control_Blue(100);
        rgb_enabled = 1;
        printf("RGB灯已开启\n");
    } else {
        // 关闭RGB灯（文档中关闭逻辑：亮度设为0）
        AW2013_Control_Red(0);
        AW2013_Control_Green(0);
        AW2013_Control_Blue(0);
        rgb_enabled = 0;
        printf("RGB灯已关闭\n");
    }
}

// OLED显示任务
static void OledDisplayTask(void *arg) {
    char disp_buf[32];
    float temp, humi;
    while (1) {
        if (screen_enabled) {
            if (SHT20_ReadData(&temp, &humi) == 0) {
                sprintf(disp_buf, "Temp: %.1fC", temp);
                SSD1306_ShowStr(0, 0, disp_buf, 16);
                sprintf(disp_buf, "Humi: %.1f%%", humi);
                SSD1306_ShowStr(0, 2, disp_buf, 16);
            } else {
                SSD1306_ShowStr(0, 0, "SHT20 Err", 16);
            }
        }
        osDelay(1000);
    }
}

// 处理服务器指令
static void handle_server_cmd(const char *cmd) {
    if (cmd == NULL) return;
    printf("收到指令: %s\n", cmd);

    // 电机控制（文档中按键与运动对应关系）
    if (strlen(cmd) == 1) {
        switch (cmd[0]) {
            case 'on':
                send_motor_cmd(POWER_ON);
                break;
            case 'off':
                send_motor_cmd(POWER_STOP);
                break;
            case 'w':
                send_motor_cmd(POWER_ON);
                usleep(1000000);
                send_motor_cmd(TURN_FORWARD);
                break;
            case 's':
                send_motor_cmd(POWER_ON);
                usleep(1000000);
                send_motor_cmd(TURN_BACK);
                break;
            case 'a':
                send_motor_cmd(POWER_ON);
                usleep(1000000);
                send_motor_cmd(TURN_LEFT);
                break;
            case 'd':
                send_motor_cmd(POWER_ON);
                usleep(1000000);
                send_motor_cmd(TURN_RIGHT);
                break;
        }
    }
    // 电机停止（文档中stop指令处理）
    else if (strcmp(cmd, "stop") == 0) {
        send_motor_cmd(POWER_STOP);
    }
    // RGB灯控制（新增：根据指令开关）
    else if (strcmp(cmd, "rgb_on") == 0) {
        set_rgb_light(1);  // 开启RGB灯
    } else if (strcmp(cmd, "rgb_off") == 0) {
        set_rgb_light(0);  // 关闭RGB灯
    }
    // 风扇控制（文档中风扇开关逻辑）
    else if (strcmp(cmd, "fan_on") == 0) control_fan(1);
    else if (strcmp(cmd, "fan_off") == 0) control_fan(0);
    // 蜂鸣器控制（文档中蜂鸣器开关逻辑）
    else if (strcmp(cmd, "buzzer_on") == 0) control_buzzer(1);
    else if (strcmp(cmd, "buzzer_off") == 0) control_buzzer(0);
    // 灯控制（文档中LED开关逻辑）
    else if (strcmp(cmd, "light_on") == 0) control_light(1);
    else if (strcmp(cmd, "light_off") == 0) control_light(0);
    // 屏幕控制（文档中OLED开关逻辑）
    else if (strcmp(cmd, "screen_on") == 0) {
        screen_enabled = 1;
        SSD1306_ON();
        SSD1306_CLS();
        printf("OLED屏幕已打开\n");
    } else if (strcmp(cmd, "screen_off") == 0) {
        screen_enabled = 0;
        SSD1306_OFF();
        printf("OLED屏幕已关闭\n");
    }
}

// 网络连接任务
static void network_task(void *arg) {
    printf("连接WiFi: %s\n", WIFI_SSID);
    if (WiFi_connectHotspots(WIFI_SSID, WIFI_PWD) != 0) {
        printf("WiFi连接失败!\n");
        return;
    }
    printf("WiFi连接成功!\n");

    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        printf("创建套接字失败!\n");
        return;
    }

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);
    server_addr.sin_addr.s_addr = inet_addr(SERVER_IP);

    if (connect(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        printf("连接服务器失败!\n");
        close(sockfd);
        return;
    }
    printf("已连接到服务器: %s:%d\n", SERVER_IP, SERVER_PORT);

    // 循环接收指令
    char buf[128];
    while (1) {
        memset(buf, 0, sizeof(buf));
        int len = recv(sockfd, buf, sizeof(buf)-1, 0);
        if (len <= 0) {
            printf("与服务器断开连接\n");
            break;
        }
        handle_server_cmd(buf);
    }
    close(sockfd);
}

// 入口函数
static void car_main(void) {
    uart_init();        // 初始化电机串口
    pcf8574_init();     // 初始化PCF8574
    oled_sht_init();    // 初始化OLED和SHT20

    // 创建屏幕显示任务
    osThreadAttr_t screen_attr = {0};
    screen_attr.name = "OledDisplayTask";
    screen_attr.stack_size = 1024 * 4;
    screen_attr.priority = osPriorityNormal;
    screen_task_id = osThreadNew(OledDisplayTask, NULL, &screen_attr);
    if (screen_task_id == NULL) {
        printf("创建屏幕任务失败!\n");
    }

    // 创建网络任务
    osThreadAttr_t net_attr = {0};
    net_attr.name = "networkTask";
    net_attr.stack_size = 4096;
    net_attr.priority = osPriorityNormal;
    if (osThreadNew(network_task, NULL, &net_attr) == NULL) {
        printf("创建网络任务失败!\n");
    }
}

SYS_RUN(car_main);