# STM32F407 联网气象时钟（裸机 + FreeRTOS 双版本）

基于 **STM32F407VET6** 与 **ESP32-C3** 的联网气象时钟：2.8 寸 SPI 彩屏显示时间日期、室外天气与室内温湿度，
四页面状态机完成开机到出图的流程切换。

项目保留两个阶段的源码，可直接对比同一功能在两种软件架构下的实现差异：

| 目录 | 阶段 | 说明 |
|---|---|---|
| `baremetal/` | 裸机主循环 | 单层轮询，周期任务靠 SysTick 回调注册 |
| `rtos/` | FreeRTOS 重构 | 三层架构：初始化任务 → 软件定时器/工作队列 → UI 队列 → UI 任务 |

---

## 硬件平台

| 器件 | 型号 | 接口 / 用途 |
|---|---|---|
| 主控 | STM32F407VET6 | 标准外设库，裸机运行 |
| WiFi 协处理器 | ESP32-C3 | USART2 串口 AT 指令，厂商 AT 固件 |
| 显示屏 | ST7789 2.8" TFT | SPI2，21 MHz |
| 温湿度传感器 | AHT20 | I2C1，7 位地址 0x38（总线写 0x70 / 读 0x71） |
| RTC 晶振 | 32.768 kHz LSE | 掉电走时 |
| 调试器 | J-Link | SWD |

数据来源：心知天气 API（HTTP/1.1 GET）、SNTP 网络对时。

---

## 功能

- 时间与日期显示，SNTP 每日同步一次，失败 5 秒重试
- 室外天气（天气现象 + 温度），1 秒刷新
- 室内温湿度（AHT20），3 秒刷新
- WiFi 连接状态，5 秒刷新
- 四页面状态机：欢迎页 → 连接中 → 数据页 / 失败页
- 开机到出图约 5 秒

---

## 两版架构对比

### 裸机版

```c
int main(void) {
    board_Lowlevel_Init();
    board_Init();
    main_Loop_Init();       // 把周期回调注册进 SysTick
    main_Page();
    while (1) { main_Loop(); }
}
```

### RTOS 版

```c
int main(void) {
    board_Lowlevel_Init();
    workqueue_Init();                                        // 先建队列与工作队列任务
    xTaskCreate(main_Init, "main_Init", 1024, NULL, 9, NULL);
    vTaskStartScheduler();
    while (1) { ; }
}
```

数据流：

```text
main_Init（初始化 + 欢迎页 + WiFi + 主页面 + 注册定时器，完成后退出）
        ↓
5 个软件定时器（Tmr Svc）
        ├─ time_Update ─────────────→ 直接在 Tmr Svc 内执行（开销小）
        └─ 其余 4 个 ──→ workqueue_Run() ──→ Workqueue 任务执行采集
                                                ↓
                                          ui_Queue（16 槽 × 20 字节）
                                                ↓
                                          UI 任务（独占操作屏幕）
```

---

## RTOS 版设计要点

内核为 **FreeRTOS V10.4.3 未修改原版**，配置见 `rtos/third-lib/rots/portable/FreeRTOSConfig.h`。

### 任务（5 个，含内核自建 2 个）

| 任务 | 代码位置 | 写入优先级 | 实际生效 | 栈 |
|---|---|---|---|---|
| `main_Init` | `app/main.c` | 9 | 4（被截断） | 1024 字 / 4096 B |
| `UI` | `app/ui.c` | 8 | 4（被截断） | 1024 字 / 4096 B |
| `Workqueue func` | `app/workqueue.c` | 5 | 4（被截断） | 1024 字 / 4096 B |
| `Tmr Svc` | 内核 `timers.c` | — | 3 | 128 字 / 512 B |
| `IDLE` | 内核 `tasks.c` | — | 0 | 128 字 / 512 B |

> 前三个任务的优先级都超过 `configMAX_PRIORITIES = 5`，被内核静默截断为 4 —— 见「已知问题」第 4 条。

### 消息队列（2 条）

| 队列 | 位置 | 长度 × 元素 | 数据区 |
|---|---|---|---|
| `ui_Queue` | `app/ui.c` | 16 × `sizeof(ui_Message_t)` = 16 × 20 | 320 B |
| `work_queue` | `app/workqueue.c` | 16 × `sizeof(work_Message_t)` = 16 × 8 | 128 B |

### 二值信号量（3 个，均用于「硬件事件 → 任务」）

| 信号量 | 位置 | Give 方 | Take 方 |
|---|---|---|---|
| `console_W_Semapho` | `driver/console.c` | USART1 DMA 传输完成中断 | `console_W()` |
| `st7789_W_Semapho` | `driver/st7789.c` | SPI2 DMA 传输完成中断 | `st7789_DMA_Gram()` |
| `esp32_Ack_Semapho` | `driver/esp32_at.c` | USART2 RXNE 中断（收到整行应答） | `esp32_WaitReceive()` |

### 软件定时器（5 个）

| 句柄 | 定时器名 | 周期 | 回调 | 是否投递工作队列 |
|---|---|---|---|---|
| `TIMER_Time_Update` | "time Sync" | 1 s | `app_Timer_cb` | 否（直接执行） |
| `TIMER_Time_Sync` | "time Update" | 首次 200 ms，之后成功 1 h / 失败 5 s | `work_Timer_cb` | 是 |
| `TIMER_Wifi_Update` | "wifi Update" | 5 s | `work_Timer_cb` | 是 |
| `TIMER_Inner_Update` | "inner Update" | 3 s | `work_Timer_cb` | 是 |
| `TIMER_Outdoor_Update` | "outdoor Update" | 1 s | `work_Timer_cb` | 是 |

**只有 `time_Update` 在定时器服务任务内直接执行**，其余 4 个投给工作队列。理由是前者只读 RTC 并发两条字符串，
开销小；后 4 个要走 AT 串口、HTTP、I2C，全是阻塞型操作。「便宜的直接做，贵的投出去」是刻意分的。

### 为什么屏幕绘制用队列，而不是加锁

`driver/st7789.c` 的 `st7789_Draw_Font()` 内部有一个 `static uint8_t buff[72*72*2]`（10368 字节）绘图缓冲。
`static` 只有一份，裸机下 `mloop_Task_Func` 与 SysTick 回调都可能直接调用绘制函数，**并发访问会互相覆盖**。

RTOS 版新增 `app/ui.c`：所有绘制请求打包成 `ui_Message_t` 投进 `ui_Queue`，**`ui_Func` 是唯一消费者**，
`st7789_*` 只被这一个任务调用。**用结构消除竞争，而不是给共享资源加锁。**

字符串成员 `str` 是指针，队列 `memcpy` 只拷指针值，因此按三条路径管理内存归属：

1. `ui_Write_String()` 先 `pvPortMalloc(strlen + 1)` + `strcpy`
2. `xQueueSend` 失败 → 自己 `vPortFree`
3. 发送成功 → 责任转移给接收方 `ui_Func`，用完 `vPortFree`

### DMA 等待：轮询 → 信号量

裸机版 `st7789.c` 完全没有 DMA，靠 `SPI_I2S_SendData` + `while (TXE == RESET)` 逐字节死等。
整屏 153600 字节在 SPI 10.5 MHz 下约需 117 ms，这段时间 CPU 完全被占用。

RTOS 版改为 DMA 传输 + 传输完成中断 + 二值信号量等待，这 117 ms 可让给其他任务。

---

## 代码体积变化

| 项 | 裸机版 | RTOS 版 | 变化 |
|---|---|---|---|
| Code | 20,376 B | 31,200 B | +10,824 B（+53%） |
| RO-data | 269,220 B | 269,220 B | 0（字体/图片在 Flash） |
| RW-data | 100 B | 244 B | +144 B |
| **ZI-data** | **5,316 B** | **110,212 B** | **+104,896 B（约 20 倍）** |

ZI-data 暴涨主要来自 `configTOTAL_HEAP_SIZE = 92 KB`（FreeRTOS 堆是静态数组）＋ 3 个任务栈 4 KB × 3
＋ st7789 的 10 KB 静态缓冲。**RTOS 的代价是内存，换来的是响应性。**

---

## 编译与烧录

**环境**：Keil MDK 5.x + ARM Compiler 5，J-Link 调试器

1. 用 Keil 打开 `baremetal/mdk/stm32f407.uvprojx` 或 `rtos/mdk/stm32f407.uvprojx`
2. 确认芯片型号 STM32F407VE、晶振 8 MHz、调试器选 J-Link
3. `Rebuild` 后下载到目标板
4. 串口 USART1 @ 115200 可看运行日志，带模块前缀：`[SYS]` `[AT]` `[WIFI]` `[SNTP]` `[AHT20]` `[WEATHER]` `[UI]`

> `third-lib/` 已包含 FreeRTOS V10.4.3 与所用驱动库，`firmware/` 为 ST 标准外设库与 CMSIS，无需额外安装。

---

## 已知问题（作者自评，尚未修复）

以下 8 条是逐行核对 RTOS 版代码后自己找出来的，**均在 `rtos/` 目录中尚未修复**：

| # | 位置 | 问题 | 后果 |
|---|---|---|---|
| 1 | `FreeRTOSConfig.h` | `configCPU_CLOCK_HZ` 填 60 MHz（实际 168 MHz），且定义了 `configSYSTICK_CLOCK_HZ = 1000000` | 内核走 `CLK_BIT = 0` 分支，SysTick 用 HCLK/8，按 1 MHz 算 LOAD 值，**tick 实际快约 21 倍** |
| 2 | `app/board.c` | 缺少 `NVIC_PriorityGroupConfig()` | `NVIC_Init` 读 AIRCR 分组位时算出移位量 253，`5 << 253 = 0`，中断优先级被写成 0（最高） |
| 3 | `console.c` / `st7789.c` / `esp32_at.c` | 中断优先级统一写 5 | 4 位优先级合法范围 0~15；调用 `FromISR` API 要求数值 **≥ `configMAX_SYSCALL_INTERRUPT_PRIORITY`**（此处为 15）。交集只有 15，分组配好后会触发内核断言 |
| 4 | `main.c` / `ui.c` / `workqueue.c` | 任务优先级 9 / 8 / 5 均超过 `configMAX_PRIORITIES = 5` | 内核**静默截断**为 4，无断言无警告；三级优先级设计失效，且 `configUSE_TIME_SLICING = 0` 使同级任务不轮转 |
| 5 | `driver/esp32_at.c` | `DMA_PeripheralBaseAddr` 指向 `USART1->DR`，但实际收发走 **USART2** | DMA 从错的外设寄存器搬数据 |
| 6 | `driver/esp32_at.c` | `M0AR` / `NDTR` 写的是 `DMA2_Stream6`，而 `DMA_Cmd` / `DMA_ClearFlag` 操作的是 `DMA1_Stream6` | 地址写进 DMA2，启动的是 DMA1，DMA1 的 M0AR/NDTR 从未赋值 |
| 7 | `driver/esp32_at.c` | 中断函数名写成 `Usart2_IRQHandler` | 启动文件里注册的是 `USART2_IRQHandler`，**该函数永不被调用，AT 接收链路断开** |
| 8 | `app/wifi.c` | `err:` 分支与 `wifi_WaitConnect()` 末尾用 `while(1);` 空转，不调用 yield | 在优先级 4 上死循环且不主动让出，`configUSE_TIME_SLICING = 0` 时 **UI 与 Workqueue 任务永久饿死**。正确做法是 `vTaskSuspend(NULL)` 或 `vTaskDelete(NULL)` |

**另有 2 处非缺陷但值得记录：**

- `ui.c` 中 `ui_Fill_Color()` 与 `ui_Draw_Image()` **未检查 `xQueueSend` 返回值**（`ui_Write_String()` 检查了），队列满时这两类请求被静默丢弃
- `main_Page()` 展开后发出的 `ui_*` 请求约 18 条，而 `ui_Queue` 只有 16 槽，且 `main_Init` 与 `ui_Func` 同优先级、无时间片轮转 —— **推测末尾约 2 条请求可能被丢弃**（静态分析推断，未实测计数）

---

## 来源声明与致谢

- **基础外设驱动与页面框架**参考 B 站 **梅花七月香** 老师的教程实现
- **FreeRTOS 多任务改造部分**（任务划分、消息队列隔离、二值信号量接入、工作队列模式、软件定时器调度）为本人独立设计并落地
- FreeRTOS 内核为官方 V10.4.3 原版，未作修改；ST 标准外设库与 CMSIS 遵循各自原始许可
- 本项目仅用于学习与技术交流
