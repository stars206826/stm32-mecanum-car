# STM32 麦克纳姆轮智能全向避障寻迹小车 / STM32 Mecanum Wheel Omnidirectional Smart Robot Car

[English](#english) | [简体中文](#简体中文)

---

## English

This project is a smart Mecanum wheel robot car control system based on the **STM32F103C8T6** microcontroller. It integrates manual remote control, infrared line tracking, ultrasonic obstacle avoidance & following, and WiFi remote monitoring.

Unlike typical "delay-blocking" hobbyist projects, this project implements industry-grade embedded software engineering practices, such as non-blocking multitasking, custom binary packet state-machine parsing, and DWT cycle-counter delays. It is highly suitable for student graduation projects or portfolio projects on GitHub.

### 🌟 Key Highlights

*   **Non-blocking Cooperative Multitasking Architecture**:
    *   Replaces typical CPU-blocking `Delay_ms()` loops in the main loop.
    *   Uses Cortex-M3 `SysTick` (1ms interrupt) to maintain a system tick. Periodic tasks (avoidance, tracking, telemetry, command processing) are run non-blockingly using elapsed time checks (`current_time - last_run_time >= 10`), guaranteeing real-time responsiveness and smooth WiFi communication.
*   **DWT (Data Watchpoint and Trace) Precision Microsecond Delay**:
    *   Implements microsecond delays (e.g. for HC-SR04 trigger pulses) by reading the core DWT cycle counter (`DWT->CYCCNT`). This prevents compiler optimization from distorting the delay timing and avoids consuming general-purpose timer channels.
*   **Structured Binary Protocol & State-Machine Parser**:
    *   Designed a custom structured binary packet format (`0xAA 0x55` header + command + length + payload + checksum + `0xFF` tail) to ensure robust communication over noisy WiFi links.
    *   Implemented a **Deterministic Finite State Machine (DFSM)** in the UART RX interrupt handler (`USART1_IRQHandler`) to parse incoming bytes. This eliminates packet fragmentation and command misalignment issues.
*   **Mecanum Kinematics & Omnidirectional Control**:
    *   Features independent 4-channel PWM outputs mapped to Mecanum kinematics, supporting forward/backward, lateral translation, and diagonal movements.
*   **Optimized Autonomous Navigation**:
    *   **Obstacle Avoidance**: Utilizes a non-blocking state machine (Normal, Danger-Back, Turn, Recover) to prevent stall conditions.
    *   **Line Tracking**: Employs a software-based **low-pass filter** to smooth the differential motor speed inputs, mitigating rapid oscillations during high-speed straight-line tracking.

---

### 📐 System Architecture & Hardware Pin Map

#### 1. Bill of Materials (BOM)
*   **MCU**: STM32F103C8T6 (ARM Cortex-M3, 72MHz)
*   **Motor Driver**: TB6612FNG or L298N dual H-bridge driver
*   **Chassis**: 4WD Mecanum wheel chassis
*   **Wireless Module**: ESP8266 (ESP-01S)
*   **Sensors**: HC-SR04 Ultrasonic distance sensor, 4-channel IR line-tracking module

#### 2. Pin Map

| Module | Pin Name | STM32 Pin | Description |
| :--- | :--- | :--- | :--- |
| **Motor PWM** | TIM2_CH1/2/3/4 | PA0 / PA1 / PA2 / PA3 | Rear-left & Rear-right motor speed control |
| | TIM4_CH1/2/3/4 | PB6 / PB7 / PB8 / PB9 | Front-right & Front-left motor speed control |
| **WiFi Module** | USART1_TX/RX | PA9 / PA10 | UART connection to ESP8266 (115200 baud) |
| **IR Sensors** | S1 / S2 / S3 / S4 | PB1 / PB0 / PB4 / PB5 | 4-channel line-tracking inputs (SWD remapped to free PB4) |
| **Ultrasonic** | Trig / Echo | (Refer to `HC_SR04.c`) | Trigger pulse and echo input |
| **HMI** | Key1 / LED1 | (Refer to respective drivers) | Setup button and status indicator LED |

---

### 🛠️ Build and Deploy

1.  **Environment Setup**: Open the project using **Keil uVision 5** (MDK-ARM). Ensure you have the STM32F1xx Device Family Pack (DFP) installed.
2.  **Compilation & Flash**: Click `Build` (F7). Connect your debugger (ST-Link/J-Link) and click `Download` (F8).
3.  **WiFi Setup**:
    *   Upon boot, the ESP8266 configures itself in AP mode, broadcasting an SSID `"小车-qmw"` with password `"12345678"`.
    *   Connect your control device (Phone/PC) to this WiFi network.
    *   Start a **TCP Server** on your control device listening on port `8080` (the client IP is usually assigned as `192.168.4.2`).
    *   Press **Key1** on the robot car. The ESP8266 will establish a TCP connection to your server.
    *   Once connected, send binary commands to control the car, and monitor incoming real-time telemetry packets (sent every 500ms).

---

## 简体中文

本项目是一个基于 **STM32F103C8T6** 微控制器的智能麦克纳姆轮小车控制系统。系统集成了手柄遥控、红外寻迹、超声波避障与跟随、WiFi 远程监控等功能。

与市面上常见的简单“延时阻塞型”小车代码不同，本项目在底层软件设计上采用了一系列工业级嵌入式开发方法（如非阻塞任务调度、二进制协议解析状态机、DWT 高精度延时等），非常适合作为电子信息、自动化等专业本科生的**毕业设计**或**简历展示项目**。

### 🌟 项目核心亮点

1.  **非阻塞协同式多任务架构**：
    *   主循环摒弃了传统的 `Delay_ms()` 阻塞设计。
    *   使用 Cortex-M3 的 `SysTick` 产生 1ms 中断维护系统毫秒嘀嗒（Ticks），主循环中基于时间戳差值（非阻塞步长）并发驱动自动避障、寻迹和状态上报任务，保障了系统的高实时性与 WiFi 通信的流畅度。
2.  **DWT（Data Watchpoint and Trace）高精度微秒级延时**：
    *   微秒级延时（如超声波触发脉冲）直接读取内核 DWT 周期计数器（`DWT->CYCCNT`），不占用宝贵的通用定时器资源，且避免了软件空循环受编译器优化影响的问题。
3.  **结构化二进制通信协议与解析状态机**：
    *   设计了自定义帧格式的二进制通信协议（帧头 `0xAA 0x55` + 命令 + 长度 + 负荷 + 校验和 + 帧尾 `0xFF`）。
    *   在串口接收中断（`USART1_IRQHandler`）中实现了一个确定性有限状态机（DFSM）解析字节流，实现高效分帧与校验过滤，杜绝了指令粘包和数据错乱。
4.  **麦克纳姆轮运动学分析与全向移动**：
    *   实现了 4 路独立 PWM 控制，利用麦克纳姆轮物理特性，完成前/后、左/右平移以及 45 度斜向平移的运动学映射。
5.  **优化的寻迹与避障算法**：
    *   **避障模式**：设计了基于软件状态机的“正常-危险退避-转向-避障恢复”控制链，全过程非阻塞，防止小车在盲区死机。
    *   **寻迹模式**：在 4 路红外寻迹控制中引入了**低通滤波算法**平滑电机差速值，有效解决了小车在直道高速行驶时频繁摆动的问题。

---

### 📐 系统架构与硬件方案

#### 1. 硬件清单 (BOM)
*   **主控芯片**：STM32F103C8T6 (ARM Cortex-M3, 72MHz)
*   **电机驱动**：TB6612FNG / L298N 双路直流电机驱动模块
*   **底盘结构**：4 轮麦克纳姆轮小车底盘
*   **通信模块**：ESP8266 Wi-Fi 串口模块 (ESP-01S)
*   **避障传感器**：HC-SR04 超声波测距传感器
*   **寻迹传感器**：4 路红外循迹模块

#### 2. 硬件引脚连接表

| 外设模块 | 引脚名称 | STM32 引脚 | 功能描述 |
| :--- | :--- | :--- | :--- |
| **电机驱动 PWM** | TIM2_CH1/2/3/4 | PA0 / PA1 / PA2 / PA3 | 左后 & 右后电机速度控制 |
| | TIM4_CH1/2/3/4 | PB6 / PB7 / PB8 / PB9 | 右前 & 左前电机速度控制 |
| **WiFi 通信** | USART1_TX/RX | PA9 / PA10 | 串口与 ESP8266 交互（波特率 115200） |
| **红外寻迹** | S1 / S2 / S3 / S4 | PB1 / PB0 / PB4 / PB5 | 4路红外寻迹输入（上拉输入，禁用JTAG释放PB4） |
| **超声波** | Trig / Echo | (详见 `HC_SR04.c`) | 超声波测距触发与回响接收 |
| **人机交互** | Key1 / LED1 | (详见各自驱动) | 模式控制按键及状态指示灯 |

---

### 🛠️ 如何编译与运行

1.  **环境准备**：使用 **Keil uVision 5** (MDK-ARM) 打开工程。确保安装了 STM32F1xx 芯片包。
2.  **编译烧录**：点击 `Build` (F7) 进行编译。使用调试器连接单片机，点击 `Download` (F8) 烧录固件。
3.  **WiFi 调试配对**：
    *   上电后，小车自动广播 SSID 为 `"小车-qmw"`、密码为 `"12345678"` 的 WiFi 热点。
    *   控制端（手机或电脑）连接此热点，并启动一个 **TCP Server**，监听端口为 `8080`（手机的 IP 通常会被自动分配为 `192.168.4.2`）。
    *   按下小车上的 **Key1**，ESP8266 会自动发起连接到控制端。一旦连接成功，即可发送二进制指令并接收每 500ms 上报一次的遥测状态数据包。
