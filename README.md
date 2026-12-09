# Track —— STM32F103 循迹小车

基于 STM32F103C8T6 + STM32 HAL 库的小车工程，包含电机驱动、编码器测速、
超声波测距、串口通信和 OLED 显示五个模块，可以直接编译下载，也可以在此基础上继续开发。

详细的引脚表也可参见 [`PIN_CONFIG_CN.md`](PIN_CONFIG_CN.md)。

---

## 1. 硬件

| 项目 | 型号 / 参数 |
|---|---|
| 主控 | STM32F103C8T6（LQFP48，72 MHz，8 MHz 外部晶振） |
| 电机驱动 | TB6612 / AT8236 一类（1 路 PWM + 2 路方向） |
| 编码器 | 增量式 AB 相，13 线，减速比 1:20（按实物改） |
| 超声波 | HC-SR04 ×2 |
| 显示 | SSD1306 OLED 128×64（软件 I2C） |
| 调试 | ST-Link，SWD（PA13/PA14） |

## 2. 引脚分配

| 功能 | 引脚 | 外设/配置 |
|---|---|---|
| 电机 PWM | PA15 | TIM2_CH1，1 kHz，占空比 0~1000 |
| 电机 IN1 | PB0 | GPIO 推挽输出 |
| 电机 IN2 | PB1 | GPIO 推挽输出 |
| 驱动板 STBY | PB12 | GPIO 输出，初始高 |
| 编码器 A 相 | PA6 | TIM3_CH1，四倍频 |
| 编码器 B 相 | PA7 | TIM3_CH2 |
| 超声波 1 | Trig PB3 / Echo PB6 | TIM4_CH1 输入捕获 |
| 超声波 2 | Trig PB4 / Echo PB7 | TIM4_CH2 输入捕获 |
| 串口 | PA9 TX / PA10 RX | USART1，115200 8N1 |
| OLED | PB10 SCL / PB11 SDA | 软件 I2C，开漏 |
| 按键 | PB5 | 上拉输入，按下为低 |

> ⚠️ HC-SR04 的 Echo 是 5 V 输出，接到 PB6/PB7 前**必须分压到 3.3 V**。

TIM4 的 `PSC = 711`，即 100 kHz、每个计数 10 µs，所以距离换算为：

```
距离(cm) = 捕获计数 × 10 / 58
```

## 3. 目录结构

```
Track/
├── Core/                  CubeMX 生成的启动、时钟、中断和外设初始化
├── HARDWARE/
│   ├── OLED/              SSD1306 软件 I2C 驱动
│   ├── Motor/             电机：PWM 调速 + 方向控制
│   ├── Encoder/           TIM3 编码器测速、累计计数、距离换算
│   ├── Ultrasonic/        TIM4 双路输入捕获测距 + 10cm 标志
│   └── UART/              串口帧解析（状态机）
├── Drivers/               HAL 库与 CMSIS
├── MDK-ARM/Track.uvprojx  Keil 工程文件
├── Track.ioc              CubeMX 工程文件（可重新生成代码）
└── PIN_CONFIG_CN.md       引脚配置说明
```

## 4. 编译与下载

**环境要求**

- Keil MDK 5.32 及以上（工程由 ARMCC AC5 编译）
- Pack：`Keil.STM32F1xx_DFP 2.4.1`、`ARM::CMSIS`
  （打开工程时 Keil 会提示安装，或用 Pack Installer 手动装）

**步骤**

1. 用 Keil 打开 `MDK-ARM/Track.uvprojx`；
2. `Project → Rebuild all target files`，应为 0 Error 0 Warning；
3. ST-Link 接 SWD，`Flash → Download`；
4. 按复位键运行。

> `.ioc` 是 CubeMX 6.18.1 生成的，用 CubeMX 重新生成代码时请保留
> `USER CODE` 区域内的内容（本工程的自定义代码都写在这些区域里）。

## 5. 串口协议

帧格式（5 字节）：

```
0xAA 0xAA | 数据位 | 校验位 | 0xFF
```

- 校验位 = `0xAA ^ 0xAA ^ 数据位`，由于两个帧头异或为 0，实际等于数据位；
- 例：`AA AA 01 01 FF` → 数据位 `0x01`；
- 波特率 115200，8 数据位，无校验，1 停止位。

接收由 USART1 中断逐字节完成，校验或帧尾错误只累加错误计数，不影响下一次接收。

## 6. 可修改的参数

| 参数 | 位置 | 说明 |
|---|---|---|
| 编码器线数 / 减速比 / 轮径 | [`HARDWARE/Encoder/encoder.h`](HARDWARE/Encoder/encoder.h) | 决定计数与距离换算 |
| 电机最高速度 / 最小起振占空比 | [`HARDWARE/Motor/Motor.h`](HARDWARE/Motor/Motor.h) | `MOTOR_PWM_MAX`、`MOTOR_MIN_START` |
| 超声波 10 cm 阈值 | [`HARDWARE/Ultrasonic/ultrasonic.h`](HARDWARE/Ultrasonic/ultrasonic.h) | `ULTRA_NEAR_CM` |
| 串口帧头/帧尾 | [`HARDWARE/UART/receive.h`](HARDWARE/UART/receive.h) | `UART_HEAD1`、`UART_HEAD2`、`UART_TAIL` |
| OLED 引脚 | [`HARDWARE/OLED/oled.h`](HARDWARE/OLED/oled.h) | 改宏即可换脚 |
| 显示内容与刷新周期 | [`Core/Src/main.c`](Core/Src/main.c) | 主循环 |

## 7. 当前功能

主循环依次做三件事，一轮约 60~100 ms：

1. 轮询串口，收到合法帧就记下数据位；
2. 顺序测量两路超声波距离；
3. 刷新 OLED，显示：

```
D1: 25 cm
D2: 31 cm
NEAR:no
RX:--
```

- `NEAR`：任一路距离 ≤ 10 cm 显示 `YES`；
- `RX`：最近一次收到的串口数据位。

## 8. 已知限制

- 只有 **1 路电机 PWM**，所以只能前进/后退/停止，**不能差速转向**。
  要做循迹需要再增加一路 PWM（可去掉 TIM2 重映射改用 PA0/PA1，或用 PA8 的 TIM1_CH1）。
- 超声波两路是**顺序测量**，一轮最长约 60 ms，响应不快。
- 电机 PWM 为 1 kHz，低速时可能有轻微啸叫，可改成 20 kHz（需改 CubeMX 并同步 `MOTOR_PWM_MAX`）。
- OLED 是软件 I2C，整屏刷新约 40 ms，刷新频率不宜过高。
- 编码器线数、减速比、轮径都是宏定义，换硬件必须修改。

## 9. 许可

MIT License，详见 [`LICENSE`](LICENSE)。欢迎自由修改和使用。
