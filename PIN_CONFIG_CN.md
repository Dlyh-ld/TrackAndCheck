# Track 引脚配置

## 工程基础参数

| 项目 | 配置 |
|---|---|
| 芯片 | STM32F103C8T6 |
| 封装 | LQFP48 |
| 系统主频 | 72 MHz |
| 外部晶振 | 8 MHz |
| APB1 总线频率 | 36 MHz |
| APB1 定时器时钟 | 72 MHz |
| APB2 总线频率 | 72 MHz |
| 调试接口 | 仅使用 SWD |

配置依据为 `Track.ioc`、`Core/Src/main.c` 和
`Core/Src/stm32f1xx_hal_msp.c`。当前工程不使用旧方案中的 PA0 输出 PWM。

## 引脚分配

| 功能 | 引脚 | CubeMX 模式 | 上下拉 | 速度 | 初始电平 | 说明 |
|---|---|---|---|---|---|---|
| 电机 PWM | PA15 | TIM2_CH1 PWM Generation | 无 | 低速 | PWM 比较值为 0 | 使用 TIM2 部分重映射 1，PA0 未使用 |
| 编码器 A 相 | PA6 | TIM3_CH1 Encoder Interface | 无 | 不适用 | 不适用 | 默认按推挽输出编码器设计；若为开漏输出需外加上拉 |
| 编码器 B 相 | PA7 | TIM3_CH2 Encoder Interface | 无 | 不适用 | 不适用 | 默认按推挽输出编码器设计；若为开漏输出需外加上拉 |
| 超声波 1 Echo | PB6 | TIM4_CH1 Input Capture | 无 | 不适用 | 不适用 | HC-SR04 Echo 必须分压到 3.3 V |
| 超声波 2 Echo | PB7 | TIM4_CH2 Input Capture | 无 | 不适用 | 不适用 | HC-SR04 Echo 必须分压到 3.3 V |
| USART1 TX | PA9 | USART1_TX Asynchronous | 无 | 高速 | 不适用 | 复用推挽输出 |
| USART1 RX | PA10 | USART1_RX Asynchronous | 无 | 不适用 | 不适用 | 普通输入 |
| 电机方向 IN1 | PB0 | GPIO Output | 无 | 低速 | 低电平 | 推挽输出 |
| 电机方向 IN2 | PB1 | GPIO Output | 无 | 低速 | 低电平 | 推挽输出 |
| 超声波 1 Trig | PB3 | GPIO Output | 无 | 低速 | 低电平 | 推挽输出，需要释放 JTAG 引脚 |
| 超声波 2 Trig | PB4 | GPIO Output | 无 | 低速 | 低电平 | 推挽输出，需要释放 JTAG 引脚 |
| 按键 KEY | PB5 | GPIO Input | 上拉 | 不适用 | 松开时为高电平 | 按键另一端接 GND |
| OLED SCL | PB10 | GPIO Output | 上拉 | OLED 初始化后为高速 | OLED 初始化后为高电平 | CubeMX 初始配置为推挽低电平，`OLED_Init()` 会改为开漏上拉。建议外接 4.7 k 上拉到 3.3 V |
| OLED SDA | PB11 | GPIO Output | 上拉 | 高速 | 高电平 | 开漏输出。建议外接 4.7 k 上拉到 3.3 V |
| OLED RES 或预留 | PB12 | GPIO Output | 无 | 低速 | 高电平 | 推挽输出。当前 OLED 驱动没有使用该引脚 |
| 外部晶振输入 | PD0 | RCC_OSC_IN | 不适用 | 不适用 | 不适用 | 接 8 MHz 晶振 |
| 外部晶振输出 | PD1 | RCC_OSC_OUT | 不适用 | 不适用 | 不适用 | 接 8 MHz 晶振 |
| SWDIO | PA13 | SYS_JTMS-SWDIO | 不适用 | 不适用 | 不适用 | 保留给 ST-Link 调试和下载 |
| SWCLK | PA14 | SYS_JTCK-SWCLK | 不适用 | 不适用 | 不适用 | 保留给 ST-Link 调试和下载 |

## 定时器和外设参数

| 外设 | 配置 | 结果 |
|---|---|---|
| TIM2 | PSC = 71，ARR = 999 | 72 MHz / 72 / 1000 = 1 kHz PWM |
| TIM2 通道 | CH1，PWM 模式 1 | 通过 PA15 输出 |
| TIM3 | PSC = 0，ARR = 65535 | TI1 和 TI2 四倍频编码器模式 |
| TIM3 滤波 | CH1、CH2 均为 0 | 未启用硬件输入滤波 |
| TIM3 中断 | 关闭 | 需要在软件中轮询计数器 |
| TIM4 | PSC = 711，ARR = 65535 | 72 MHz / 712 = 100 kHz，每个计数为 10 us |
| TIM4 通道 | CH1、CH2 输入捕获 | PB6、PB7 接收两路 Echo |
| TIM4 中断 | 开启，抢占优先级 1 | 输入捕获中断 |
| USART1 | 115200，8 数据位，1 停止位，无校验 | PA9 发送，PA10 接收 |
| USART1 中断 | 开启，抢占优先级 0 | 串口中断接收 |
| SysTick | 抢占优先级 15 | HAL 系统时基 |

TIM4 每个计数为 10 us，因此距离计算公式为：

```text
距离(cm) = 捕获计数值 * 10 / 58
```

## 外部硬件要求

- STM32、电机驱动、超声波模块、OLED 和外部电源必须共地。
- 建议使用 3.3 V 给 OLED 供电，并在 SCL、SDA 上外接 4.7 k 上拉到 3.3 V。
- HC-SR04 的 Echo 为 5 V 输出，接入 PB6 或 PB7 前必须分压到约 3.3 V。
- 电机驱动需要一路 PWM 输入和两路方向输入。
- 如果使用 TB6612，STBY 需要接高电平，或者额外分配一个 GPIO 控制。
- 当前方案只有一路 PWM，只能控制一个电机通道。
- 当前固件的电机 PWM 应连接 PA15，不要连接 PA0。
- PA15、PB3、PB4 用作普通外设时，必须保持 JTAG 关闭，但 PA13、PA14 的 SWD 仍然可用。
- 如果 OLED 模块带有独立 RES 引脚，需要在使用 PB12 前定义
  `OLED_RES_GPIO_PORT`、`OLED_RES_GPIO_PIN` 和
  `OLED_RES_GPIO_CLK_ENABLE`。

## 当前固件状态

当前代码已经初始化 TIM2、TIM3、TIM4、USART1、GPIO 和 OLED，
但还没有启动 PWM、编码器、输入捕获和串口中断接收，
也还没有实现电机、按键、超声波测距和状态机功能。
