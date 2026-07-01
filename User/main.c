#include "stm32f10x.h"
#include "stm32f10x_tim.h"
#include "stm32f10x_gpio.h"
#include <stdio.h>
#include "Delay.h"
#include "Motor.h"
#include "Usart.h"
#include "LED.h"
#include "String.h"
#include "ESP8266.h"
#include "Key.h"
#include "HC_SR04.h"
#include "ModeManager.h"
#include "TrackSensor.h"

/* ==================== 参数配置 ==================== */
// 跟随模式参数
#define FOLLOW_NEAR_DISTANCE    10   // 近距离阈值(cm)
#define FOLLOW_FAR_DISTANCE     20   // 远距离阈值(cm)
#define FOLLOW_SPEED            400  // 跟随速度

// 避障模式参数
#define AVOID_OBSTACLE_DISTANCE 30   // 障碍物检测距离(cm)
#define AVOID_DANGER_DISTANCE   15   // 危险距离(cm)
#define AVOID_FORWARD_SPEED     400  // 前进速度
#define AVOID_TURN_SPEED        350  // 转向速度
#define AVOID_BACKWARD_SPEED    400  // 后退速度
#define AVOID_TURN_TIME         400  // 转向时间(ms)

// 寻迹模式参数
#define TRACK_BASE_SPEED        320  // 基础速度
#define TRACK_SMALL_DIFF        120  // 微调差速
#define TRACK_LARGE_DIFF        220  // 大幅差速

/* ==================== 全局变量 ==================== */
uint8_t KeyNum, RxData;
static uint8_t avoidTurnDir = 0;      // 避障转向方向: 0=左, 1=右
static uint8_t trackLastDir = 0;      // 寻迹上次方向: 0=未知, 1=左, 2=右

/* ==================== 指令定义 ==================== */
// 模式切换指令
#define CMD_MODE_MANUAL     0x4D    // 'M' - 手动模式
#define CMD_MODE_FOLLOW     0x46    // 'F' - 跟随模式
#define CMD_MODE_AVOID      0x41    // 'A' - 避障模式
#define CMD_MODE_TRACK      0x54    // 'T' - 寻迹模式

// 运动控制指令
#define CMD_STOP            0x30    // '0' - 停止
#define CMD_FORWARD         0x32    // '2' - 前进
#define CMD_BACKWARD        0x38    // '8' - 后退
#define CMD_TRANS_LEFT      0x34    // '4' - 左平移
#define CMD_TRANS_RIGHT     0x36    // '6' - 右平移
#define CMD_TURN_LEFT       0x31    // '1' - 左转
#define CMD_TURN_RIGHT      0x33    // '3' - 右转
#define CMD_DIAG_FL         0x37    // '7' - 左前斜移
#define CMD_DIAG_FR         0x39    // '9' - 右前斜移
#define CMD_DIAG_BL         0x2A    // '*' - 左后斜移
#define CMD_DIAG_BR         0x23    // '#' - 右后斜移
#define CMD_STATUS          0x53    // 'S' - 查询状态

// 当前是否暂停（发送0后暂停所有自动模式）
static uint8_t isPaused = 0;

// 避障状态定义与变量
typedef enum {
    AVOID_STATE_NORMAL = 0,
    AVOID_STATE_DANGER_BACK,
    AVOID_STATE_DANGER_TURN,
    AVOID_STATE_OBSTACLE_STOP,
    AVOID_STATE_OBSTACLE_TURN
} AvoidState_t;

static AvoidState_t avoidState = AVOID_STATE_NORMAL;
static uint32_t avoidStateStartTime = 0;

// 函数声明
void Track_PWM_Init(void);
void Motor_PWM_Restore(void);
void SendStatus(void);
void SendStatusPacket(void);
void ProcessPacket(RxPacket_t pkt);
void AvoidMode_Reset(void);

/**
  * @brief  重置避障状态机
  */
void AvoidMode_Reset(void)
{
    avoidState = AVOID_STATE_NORMAL;
    avoidStateStartTime = 0;
}

/* ==================== 指令解析 ==================== */
/**
 * @brief 解析模式切换指令
 * @param cmd 接收到的指令
 * @return 1=是模式切换指令, 0=不是
 */
uint8_t ParseModeCmd(uint8_t cmd)
{
    switch (cmd)
    {
        case CMD_MODE_MANUAL:
            ModeManager_SetMode(MODE_MANUAL);
            isPaused = 0;
            Usart1_SendString("Mode: Manual\r\n");
            return 1;
        case CMD_MODE_FOLLOW:
            ModeManager_SetMode(MODE_FOLLOW);
            isPaused = 0;
            avoidTurnDir = 0;
            Usart1_SendString("Mode: Follow\r\n");
            return 1;
        case CMD_MODE_AVOID:
            ModeManager_SetMode(MODE_AVOID);
            isPaused = 0;
            avoidTurnDir = 0;
            AvoidMode_Reset();
            Usart1_SendString("Mode: Avoid\r\n");
            return 1;
        case CMD_MODE_TRACK:
            ModeManager_SetMode(MODE_TRACK);
            isPaused = 0;
            trackLastDir = 0;
            Usart1_SendString("Mode: Track\r\n");
            return 1;
        default:
            return 0;
    }
}

/**
 * @brief 解析停止指令
 * @param cmd 接收到的指令
 * @return 1=是停止指令, 0=不是
 */
uint8_t ParseStopCmd(uint8_t cmd)
{
    if (cmd == CMD_STOP)
    {
        Car_Stop();
        isPaused = 1;
        Usart1_SendString("STOP\r\n");
        return 1;
    }
    return 0;
}

/* ==================== 手动遥控模式 ==================== */
/**
 * @brief 处理手动遥控指令
 * @param cmd 运动控制指令
 */
void ManualMode_HandleCmd(uint8_t cmd)
{
    // 仅在手动模式下响应
    if (ModeManager_GetMode() != MODE_MANUAL)
        return;
    
    switch (cmd)
    {
        case CMD_FORWARD:
            Car_Forward(400);
            break;
        case CMD_BACKWARD:
            Car_Backward(400);
            break;
        case CMD_TRANS_LEFT:
            Car_TransLeft(400);
            break;
        case CMD_TRANS_RIGHT:
            Car_TransRight(400);
            break;
        case CMD_TURN_LEFT:
            Car_TurnLeft(350);
            break;
        case CMD_TURN_RIGHT:
            Car_TurnRight(350);
            break;
        case CMD_DIAG_FL:
            Car_DiagFL(450);
            break;
        case CMD_DIAG_FR:
            Car_DiagFR(450);
            break;
        case CMD_DIAG_BL:
            Car_DiagBL(450);
            break;
        case CMD_DIAG_BR:
            Car_DiagBR(450);
            break;
        default:
            Car_Stop();
            break;
    }
}

/* ==================== 跟随模式 ==================== */
/**
 * @brief 执行跟随模式逻辑（非阻塞时间控制）
 */
void FollowMode_Process(void)
{
    static uint32_t last_time = 0;
    uint32_t current_time = GetTick();
    
    // 每 300ms 进行一次跟随距离计算与控制
    if (current_time - last_time < 300)
    {
        return;
    }
    last_time = current_time;
    
    int Distance_mm = Sonar();
    int Distance_cm = Distance_mm / 10;
    
    // 传感器异常检测
    if (Distance_cm == 0)
    {
        Car_Stop();
    }
    else
    {
        if (Distance_cm > FOLLOW_FAR_DISTANCE)
        {
            Car_Forward(FOLLOW_SPEED);
        }
        else if (Distance_cm < FOLLOW_NEAR_DISTANCE)
        {
            Car_Backward(FOLLOW_SPEED);
        }
        else
        {
            Car_Stop();
        }
    }
}

/* ==================== 避障模式 ==================== */
/**
 * @brief 执行避障模式逻辑（非阻塞状态机实现）
 */
void AvoidMode_Process(void)
{
    uint32_t current_time = GetTick();
    
    switch (avoidState)
    {
        case AVOID_STATE_NORMAL:
        {
            // 每 100ms 探测一次前方障碍物
            static uint32_t last_sonar_time = 0;
            if (current_time - last_sonar_time < 100)
            {
                break;
            }
            last_sonar_time = current_time;
            
            int Distance_mm = Sonar();
            int Distance_cm = Distance_mm / 10;
            
            // 传感器异常检测
            if (Distance_cm == 0)
            {
                Car_Stop();
            }
            else if (Distance_cm < AVOID_DANGER_DISTANCE)
            {
                // 触发危险退避
                Car_Backward(AVOID_BACKWARD_SPEED);
                avoidState = AVOID_STATE_DANGER_BACK;
                avoidStateStartTime = current_time;
            }
            else if (Distance_cm < AVOID_OBSTACLE_DISTANCE)
            {
                // 触发避障停顿
                Car_Stop();
                avoidState = AVOID_STATE_OBSTACLE_STOP;
                avoidStateStartTime = current_time;
            }
            else
            {
                // 安全，前进
                Car_Forward(AVOID_FORWARD_SPEED);
            }
            break;
        }
        
        case AVOID_STATE_DANGER_BACK:
        {
            // 后退满 300ms 后，执行转向
            if (current_time - avoidStateStartTime >= 300)
            {
                Car_Stop();
                if (avoidTurnDir == 0)
                    Car_TurnLeft(AVOID_TURN_SPEED);
                else
                    Car_TurnRight(AVOID_TURN_SPEED);
                
                avoidState = AVOID_STATE_DANGER_TURN;
                avoidStateStartTime = current_time;
            }
            break;
        }
        
        case AVOID_STATE_DANGER_TURN:
        {
            // 转向满 AVOID_TURN_TIME 后，停止转向并恢复正常避障监测
            if (current_time - avoidStateStartTime >= AVOID_TURN_TIME)
            {
                Car_Stop();
                avoidTurnDir = !avoidTurnDir;
                avoidState = AVOID_STATE_NORMAL;
            }
            break;
        }
        
        case AVOID_STATE_OBSTACLE_STOP:
        {
            // 停顿 100ms 后开始转向避开障碍
            if (current_time - avoidStateStartTime >= 100)
            {
                if (avoidTurnDir == 0)
                    Car_TurnLeft(AVOID_TURN_SPEED);
                else
                    Car_TurnRight(AVOID_TURN_SPEED);
                
                avoidState = AVOID_STATE_OBSTACLE_TURN;
                avoidStateStartTime = current_time;
            }
            break;
        }
        
        case AVOID_STATE_OBSTACLE_TURN:
        {
            // 转向完毕，停止并恢复正常避障监测
            if (current_time - avoidStateStartTime >= AVOID_TURN_TIME)
            {
                Car_Stop();
                avoidTurnDir = !avoidTurnDir;
                avoidState = AVOID_STATE_NORMAL;
            }
            break;
        }
    }
}

/* ==================== 寻迹模式 ==================== */
/**
 * @brief 初始化寻迹模式的PWM频率为1kHz
 * 能用的寻迹代码用的是1kHz，WiFi项目默认是100Hz
 */
void Track_PWM_Init(void)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
    TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInitStructure.TIM_Period = 1000 - 1;
    TIM_TimeBaseInitStructure.TIM_Prescaler = 72 - 1;  // 1kHz
    TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseInitStructure);
    TIM_TimeBaseInit(TIM4, &TIM_TimeBaseInitStructure);
}

/**
 * @brief 恢复其他模式的PWM频率为100Hz
 */
void Motor_PWM_Restore(void)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
    TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInitStructure.TIM_Period = 1000 - 1;
    TIM_TimeBaseInitStructure.TIM_Prescaler = 720 - 1;  // 100Hz
    TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseInitStructure);
    TIM_TimeBaseInit(TIM4, &TIM_TimeBaseInitStructure);
}

/**
 * @brief 寻迹专用电机控制（与能用的寻迹代码完全一致）
 * Motor1=左后, Motor2=右后, Motor3=右前, Motor4=左前
 */
void Track_Set_Motor(uint8_t id, int speed)
{
    uint16_t pwm = (speed >= 0) ? speed : -speed;
    if (pwm > 1000) pwm = 1000;

    switch(id) {
        case 1: // 左后
            if(speed >= 0) { TIM_SetCompare1(TIM2, pwm); TIM_SetCompare2(TIM2, 0); }
            else           { TIM_SetCompare1(TIM2, 0);   TIM_SetCompare2(TIM2, pwm); }
            break;
        case 2: // 右后
            if(speed >= 0) { TIM_SetCompare4(TIM2, pwm); TIM_SetCompare3(TIM2, 0); }
            else           { TIM_SetCompare4(TIM2, 0);   TIM_SetCompare3(TIM2, pwm); }
            break;
        case 3: // 右前
            if(speed >= 0) { TIM_SetCompare2(TIM4, pwm); TIM_SetCompare1(TIM4, 0); }
            else           { TIM_SetCompare2(TIM4, 0);   TIM_SetCompare1(TIM4, pwm); }
            break;
        case 4: // 左前
            if(speed >= 0) { TIM_SetCompare3(TIM4, pwm); TIM_SetCompare4(TIM4, 0); }
            else           { TIM_SetCompare3(TIM4, 0);   TIM_SetCompare4(TIM4, pwm); }
            break;
    }
}

void Track_Car_Forward(int speed)
{
    Track_Set_Motor(1, speed);
    Track_Set_Motor(2, speed);
    Track_Set_Motor(3, speed);
    Track_Set_Motor(4, speed);
}

void Track_Car_Forward_Diff(int left_speed, int right_speed)
{
    Track_Set_Motor(1, left_speed);   // 左后
    Track_Set_Motor(4, left_speed);   // 左前
    Track_Set_Motor(2, right_speed);  // 右后
    Track_Set_Motor(3, right_speed);  // 右前
}

/**
 * @brief 执行寻迹模式逻辑（优化版：减少直线摆动）
 */
void TrackMode_Process(void)
{
    static int lastDiff = 0;  // 上次差速值，用于低通滤波
    
    uint8_t S1 = GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_1);  // 左外
    uint8_t S2 = GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_0);  // 左内
    uint8_t S3 = GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_4);  // 右内
    uint8_t S4 = GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_5);  // 右外

    int diff = 0;
    int base_speed;

    // ===== 直线 =====
    if (S2 == 0 && S3 == 0) {
        diff = 0;
        base_speed = 450;  // 直道高速
        trackLastDir = 0;
    }
    // ===== 微弯（降低差速，减少摆动） =====
    else if (S2 == 0 && S3 == 1) {
        diff = -80;   // 降低差速
        base_speed = 400;
        trackLastDir = 1;
    }
    else if (S2 == 1 && S3 == 0) {
        diff = 80;
        base_speed = 400;
        trackLastDir = 2;
    }
    // ===== 大弯 =====
    else if (S1 == 0) {
        diff = -180;
        base_speed = 300;
        trackLastDir = 1;
    }
    else if (S4 == 0) {
        diff = 180;
        base_speed = 300;
        trackLastDir = 2;
    }
    // ===== 丢线 =====
    else {
        base_speed = 250;
        if (trackLastDir == 1) diff = -160;
        else if (trackLastDir == 2) diff = 160;
        else diff = 0;
    }
    
    // 加强低通滤波：新值40%，旧值60%，更平滑
    diff = (diff * 4 + lastDiff * 6) / 10;
    lastDiff = diff;
    
    // 输出电机
    if (diff == 0) {
        Track_Car_Forward(base_speed);
    } else {
        Track_Car_Forward_Diff(base_speed + diff, base_speed - diff);
    }
}

/* ==================== 远程监视与遥控 ==================== */
/**
 * @brief 发送小车状态到远程（旧版 ASCII 格式）
 * 格式: M:x,D:xxx,S:xxxx,STATE:xxxx\r\n
 */
void SendStatus(void)
{
    char buf[80];
    CarMode_t mode = ModeManager_GetMode();
    int dist = 0;
    uint8_t S1, S2, S3, S4;
    char *state = "IDLE";
    
    // 获取超声波距离（跟随/避障模式）
    if (mode == MODE_FOLLOW || mode == MODE_AVOID) {
        dist = Sonar() / 10;  // 转换为cm
    }
    
    // 获取寻迹传感器状态
    S1 = GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_1);
    S2 = GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_0);
    S3 = GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_4);
    S4 = GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_5);
    
    // 状态描述
    switch (mode) {
        case MODE_MANUAL: state = "MANUAL"; break;
        case MODE_FOLLOW: state = "FOLLOW"; break;
        case MODE_AVOID:  state = "AVOID"; break;
        case MODE_TRACK:  state = "TRACK"; break;
    }
    
    // 格式化发送
    sprintf(buf, "M:%d,D:%d,S:%d%d%d%d,%s\r\n", 
            mode, dist, S1, S2, S3, S4, state);
    Usart1_SendString(buf);
}

/**
 * @brief 发送二进制状态数据包给控制端
 * 包命令: 0x83
 */
void SendStatusPacket(void)
{
    uint8_t payload[8];
    CarMode_t mode = ModeManager_GetMode();
    uint8_t dist = (mode == MODE_FOLLOW || mode == MODE_AVOID) ? (Sonar() / 10) : 0;
    uint8_t S1 = GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_1);
    uint8_t S2 = GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_0);
    uint8_t S3 = GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_4);
    uint8_t S4 = GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_5);
    
    payload[0] = (uint8_t)mode;
    payload[1] = dist;
    payload[2] = S1;
    payload[3] = S2;
    payload[4] = S3;
    payload[5] = S4;
    payload[6] = isPaused;
    payload[7] = 0; // 预留
    
    Usart1_SendPacket(0x83, payload, 8);
}

/**
 * @brief 处理接收到的结构化二进制数据包
 */
void ProcessPacket(RxPacket_t pkt)
{
    switch (pkt.cmd)
    {
        case 0x01: // 切换工作模式
            if (pkt.len >= 1)
            {
                uint8_t mode = pkt.data[0];
                switch (mode)
                {
                    case 0: ParseModeCmd(CMD_MODE_MANUAL); break;
                    case 1: ParseModeCmd(CMD_MODE_FOLLOW); break;
                    case 2: ParseModeCmd(CMD_MODE_AVOID); break;
                    case 3: ParseModeCmd(CMD_MODE_TRACK); break;
                }
            }
            break;
            
        case 0x02: // 手动控制指令
            if (pkt.len >= 1)
            {
                uint8_t dir = pkt.data[0];
                uint16_t speed = 400; // 默认速度
                if (pkt.len >= 3)
                {
                    speed = (pkt.data[1] << 8) | pkt.data[2];
                }
                
                if (ModeManager_GetMode() == MODE_MANUAL)
                {
                    isPaused = 0;
                    switch (dir)
                    {
                        case 0: Car_Stop(); break;
                        case 1: Car_Forward(speed); break;
                        case 2: Car_Backward(speed); break;
                        case 3: Car_TransLeft(speed); break;
                        case 4: Car_TransRight(speed); break;
                        case 5: Car_TurnLeft(speed); break;
                        case 6: Car_TurnRight(speed); break;
                        case 7: Car_DiagFL(speed); break;
                        case 8: Car_DiagFR(speed); break;
                        case 9: Car_DiagBL(speed); break;
                        case 10: Car_DiagBR(speed); break;
                    }
                }
            }
            break;
            
        case 0x03: // 查询小车状态
            SendStatusPacket();
            break;
    }
}

/* ==================== 主程序 ==================== */
int main(void)
{
    // 系统初始化
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    
    // 硬件模块初始化
    Usart1_Init();
    LED_Init();
    ESP8266_Init();
    Key_Init();
    Motor_Init();
    HC_SR04Init();
    TrackSensor_Init();
    
    // 滴答定时器初始化 (1ms中断，开始多任务计时)
    Tick_Init();
    
    // 模式管理器初始化（默认手动模式）
    ModeManager_Init();
    
    Delay_ms(500);
    
    uint32_t last_periodic_time = 0;
    uint32_t last_run_time = 0;
    
    while(1)
    {
        uint32_t current_time = GetTick();
        
        // 检查按键，建立 TCP 连通性
        KeyNum = Key_GetNum();
        if (KeyNum == 1)
        {
            ConnectTCP_Server();
        }
        
        // 1. 检查 WiFi 二进制数据包
        if (Usart1_GetPacketFlag())
        {
            RxPacket_t pkt = Usart1_GetPacket();
            ProcessPacket(pkt);
        }
        
        // 2. 检查 WiFi 传统单字符指令 (保持向前兼容)
        if (Usart1_GetRxFlag())
        {
            RxData = Usart1_GetRxData();
            
            // 优先检查是否是紧急停止指令
            if (ParseStopCmd(RxData))
            {
                // 停止指令处理完毕
            }
            // 尝试作为模式切换指令解析
            else if (ParseModeCmd(RxData))
            {
                // 切换模式处理完毕
            }
            else
            {
                // 触发手动移动控制
                ManualMode_HandleCmd(RxData);
                
                // 单字符状态查询
                if (RxData == CMD_STATUS)
                {
                    SendStatus();
                }
            }
        }
        
        // 3. 以 10ms 固定非阻塞步长驱动自动控制逻辑
        if (current_time - last_run_time >= 10)
        {
            last_run_time = current_time;
            
            if (!isPaused)
            {
                switch (ModeManager_GetMode())
                {
                    case MODE_MANUAL:
                        // 手动遥控模式：直接响应控制指令，无需周期操作
                        break;
                        
                    case MODE_FOLLOW:
                        FollowMode_Process();
                        break;
                        
                    case MODE_AVOID:
                        AvoidMode_Process();
                        break;
                        
                    case MODE_TRACK:
                        TrackMode_Process();
                        break;
                }
            }
        }
        
        // 4. 每 500ms 定期上报一次小车遥测状态数据包
        if (current_time - last_periodic_time >= 500)
        {
            last_periodic_time = current_time;
            SendStatusPacket();
        }
    }
}
