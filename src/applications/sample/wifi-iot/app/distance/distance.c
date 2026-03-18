#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include "ohos_init.h"
#include "cmsis_os2.h" 
#include "cJSON.h"
#include "hi_uart.h"
#include "hi_io.h"
#include "hal_bsp_pcf8574.h"  // 引入PCF8574驱动（控制蜂鸣器/LED）

// === 硬件控制宏定义 ===
// 电机控制指令（文档3.3节JSON格式规范）
#define POWER_ON        "{\"control\":{\"power\":\"on\"}}" 
#define TURN_RUN        "{\"control\":{\"turn\":\"run\",\"pwm\":{\"L_Motor\":390,\"R_Motor\":410}}}" 
#define TURN_BACK       "{\"control\":{\"turn\":\"back\",\"pwm\":{\"L_Motor\":390,\"R_Motor\":400}}}"
#define TURN_STOP       "{\"control\":{\"turn\":\"run\",\"pwm\":{\"L_Motor\":0,\"R_Motor\":0}}}"
#define TURN_LEFT       "{\"control\":{\"turn\":\"left\",\"pwm\":{\"L_Motor\":350,\"R_Motor\":350}}}"
#define TURN_RIGHT      "{\"control\":{\"turn\":\"right\",\"pwm\":{\"L_Motor\":350,\"R_Motor\":350}}}"

// 传感器与执行器参数
#define SAFE_DISTANCE   25      // 安全距离（厘米）
#define BACK_DURATION   500     // 后退持续时间（毫秒）
#define TURN_DURATION   800     // 转向持续时间（毫秒）

// PCF8574引脚定义（文档2.5.9节硬件映射）
#define BUZZER_PIN      (1 << 1) // 蜂鸣器接P1口（低电平触发）
#define LED_PIN         (1 << 2) // LED接P2口（低电平触发）

// === 全局变量与同步机制 ===
static osMessageQueueId_t g_msgQueue;  // 消息队列（传递距离数据）
static osMutexId_t g_uartMutex;        // 串口操作互斥锁

// 小车状态枚举（文档实验1状态机设计）
typedef enum {
    CAR_FORWARD,    // 前进
    CAR_BACKWARD,   // 后退
    CAR_TURNING,    // 转向
    CAR_STOP        // 停止
} CarState;

// === 功能函数 ===
/**
 * 发送串口指令（封装文档3.2节串口操作函数）
 */
static void SendUartCmd(const char* cmd) {
    if (cmd == NULL) return;
    osMutexAcquire(g_uartMutex, osWaitForever);  // 互斥访问串口
    hi_uart_write(HI_UART_IDX_2, (hi_u8*)cmd, strlen(cmd));
    osMutexRelease(g_uartMutex);
    usleep(20 * 1000);  // 确保指令发送完成
}

/**
 * 蜂鸣器控制（文档2.5.7节PCF8574操作）
 */
static void ControlBuzzer(int enable) {
    static uint8_t pcfData = 0xFF;  // 初始全高电平（关闭所有设备）
    if (enable) {
        pcfData &= ~BUZZER_PIN;  // 蜂鸣器低电平触发
    } else {
        pcfData |= BUZZER_PIN;   // 关闭蜂鸣器
    }
    PCF8574_Write(pcfData);
}

/**
 * LED状态指示（文档2.5.9节LED控制逻辑）
 */
static void ControlLed(int enable) {
    static uint8_t pcfData = 0xFF;
    if (enable) {
        pcfData &= ~LED_PIN;  // LED低电平点亮
    } else {
        pcfData |= LED_PIN;   // 关闭LED
    }
    PCF8574_Write(pcfData);
}

/**
 * 小车状态机处理（结合文档4.3节避障逻辑）
 */
static void CarStateMachine(int distance) {
    static CarState g_state = CAR_FORWARD;
    static uint32_t g_stateStart = 0;

    switch (g_state) {
        case CAR_FORWARD:
            if (distance < SAFE_DISTANCE) {
                // 检测到障碍物：后退并报警
                SendUartCmd(TURN_BACK);
                ControlBuzzer(1);  // 蜂鸣器报警
                ControlLed(1);     // LED点亮
                g_state = CAR_BACKWARD;
                g_stateStart = osKernelGetTickCount();
                printf("障碍物 detected，开始后退\n");
            } else {
                // 正常前进
                SendUartCmd(TURN_RUN);
                ControlBuzzer(0);  // 关闭报警
                ControlLed(0);     // 关闭LED
            }
            break;

        case CAR_BACKWARD:
            if (osKernelGetTickCount() - g_stateStart >= BACK_DURATION) {
                // 后退完成，开始转向
                SendUartCmd(TURN_LEFT);
                g_state = CAR_TURNING;
                g_stateStart = osKernelGetTickCount();
                printf("后退完成，开始左转\n");
            }
            break;

        case CAR_TURNING:
            if (osKernelGetTickCount() - g_stateStart >= TURN_DURATION) {
                // 转向完成，恢复前进
                SendUartCmd(TURN_RUN);
                g_state = CAR_FORWARD;
                ControlBuzzer(0);  // 关闭报警
                ControlLed(0);     // 关闭LED
                printf("转向完成，恢复前进\n");
            }
            break;

        default:
            g_state = CAR_FORWARD;
            break;
    }
}

/**
 * 串口数据接收任务（文档4.2节多任务设计）
 */
static void UartRecvTask(void *arg) {
    char uartBuf[128] = {0};
    char recvBuf[512] = {0};  // 增大缓冲区防止数据截断
    int len;

    while (1) {
        // 读取串口数据（文档3.2节hi_uart_read用法）
        len = hi_uart_read(HI_UART_IDX_2, (hi_u8*)uartBuf, sizeof(uartBuf)-1);
        if (len > 0) {
            uartBuf[len] = '\0';
            strncat(recvBuf, uartBuf, sizeof(recvBuf)-strlen(recvBuf)-1);

            // 检测JSON数据完整性（文档4.3节数据拼接逻辑）
            if (strstr(recvBuf, "}") != NULL) {
                // 解析距离数据
                cJSON *root = cJSON_Parse(recvBuf);
                if (root) {
                    cJSON *status = cJSON_GetObjectItem(root, "status");
                    if (status) {
                        cJSON *dist = cJSON_GetObjectItem(status, "distance");
                        if (dist && cJSON_IsNumber(dist)) {
                            int distance = dist->valueint / 10;  // 转换为厘米
                            osMessageQueuePut(g_msgQueue, &distance, 0, 0);  // 发送到消息队列
                            printf("接收距离：%d cm\n", distance);
                        }
                    }
                    cJSON_Delete(root);
                }
                memset(recvBuf, 0, sizeof(recvBuf));  // 重置缓冲区
            }
        }
        memset(uartBuf, 0, sizeof(uartBuf));
        usleep(10 * 1000);  // 降低CPU占用
    }
}

/**
 * 避障控制任务（文档实验1任务调度）
 */
static void ObstacleAvoidTask(void *arg) {
    int distance;
    while (1) {
        // 等待距离数据
        if (osMessageQueueGet(g_msgQueue, &distance, NULL, osWaitForever) == osOK) {
            CarStateMachine(distance);  // 状态机处理
        }
    }
}

/**
 * 初始化硬件与系统资源
 */
static void HardwareInit() {
    // 1. 串口初始化（文档3.2节UART配置）
    hi_io_set_func(HI_IO_NAME_GPIO_11, HI_IO_FUNC_GPIO_11_UART2_TXD);
    hi_io_set_func(HI_IO_NAME_GPIO_12, HI_IO_FUNC_GPIO_12_UART2_RXD);
    hi_io_set_pull(HI_IO_NAME_GPIO_11, HI_IO_PULL_UP);
    hi_io_set_pull(HI_IO_NAME_GPIO_12, HI_IO_PULL_UP);

    hi_uart_attribute uartAttr = {
        .baud_rate = 115200,
        .data_bits = 8,
        .stop_bits = 1,
        .parity = 0
    };
    hi_uart_init(HI_UART_IDX_2, &uartAttr, NULL);

    // 2. 初始化PCF8574（控制蜂鸣器和LED，文档2.5.7节）
    PCF8574_Init();
    ControlBuzzer(0);  // 初始关闭蜂鸣器
    ControlLed(0);     // 初始关闭LED

    // 3. 初始化同步资源
    g_uartMutex = osMutexNew(NULL);
    g_msgQueue = osMessageQueueNew(10, sizeof(int), NULL);

    // 4. 启动电机
    SendUartCmd(POWER_ON);
    usleep(50 * 1000);  // 等待电机启动
    SendUartCmd(TURN_RUN);
}

/**
 * 主入口函数
 */
static void MainTask(void) {
    HardwareInit();

    // 创建任务（文档实验1任务创建API）
    osThreadAttr_t attr = {
        .stack_size = 1024 * 4,
        .priority = osPriorityNormal
    };
    osThreadNew(UartRecvTask, NULL, &attr);
    osThreadNew(ObstacleAvoidTask, NULL, &attr);
}

SYS_RUN(MainTask);