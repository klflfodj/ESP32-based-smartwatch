# ESP32-based Smartwatch

基于 ESP32 的智能手表原型：240×280 SPI 彩屏 + 电容触摸 + LVGL 界面 + NimBLE BLE。

> 当前固件跑在 ESP32 上，目标主控为 ESP32-H2；原理图与 PCB 不在本仓库。

## 功能

- 三个页面（主页 / 设置 / 信息），LVGL 8.3 渲染，上滑 / 下滑切页
- 主页显示时、分、星期、天气、温度、电量弧
- NimBLE GATT server，手机可连接；断线回调里自动重新广播
- TX 用 notify、RX 用 write，通道已打通
- 预留 MAX30102 心率血氧、六轴 IMU 接口

## 硬件

| 模块 | 型号 / 连接 |
|---|---|
| 显示屏 | ST7789 240×280，SPI：SCK 18 / MOSI 23 / CS 5 / DC 15 / RST 21，80 MHz |
| 触摸 | CST816S，I2C：SDA 32 / SCL 33 / RST 25，地址 0x15 |
| 主控 | 当前 ESP32，目标 ESP32-H2 |
| PCB | 四层板，已打样；预留 IMU 与 MAX30102 |

## 运行流程

```
上电
 └─ setup()
     ├─ Serial 115200
     ├─ ble_init()        开 BLE，广播 "MyWatch"
     ├─ ST7789_Init()     SPI 80 MHz 初始化
     ├─ Touch_Init()      CST816S 初始化
     ├─ lvgl_init()       分配 1/3 屏高绘制缓冲（内部 RAM + DMA）
     ├─ lv_touch_init()   触摸接入 LVGL
     ├─ UI_init()         建 3 个页面，起 1 s 刷新定时器
     └─ rtos_init()       建 Clock / UI 两个任务
```

| 任务 | 栈 / 优先级 | 职责 |
|---|---|---|
| `TaskClock` | 1024 / 4 | 每秒读系统时间，加锁写入 `timeinfo` |
| `TaskUI` | 4096 / 1 | 用真实流逝时间喂 `lv_tick_inc`，再跑 `lv_timer_handler()` |

`clock_update` 是 LVGL 的 1 秒定时器：只把变化的时分、星期写进标签，避免每秒重绘。

## 软件结构

```
src/
  main.cpp            初始化流程
  rtos_task.cpp       FreeRTOS 任务：时钟、UI
  UI.cpp / UI.h       LVGL 页面
  ST7789.cpp / .h     显示屏驱动
  draw/               LVGL 显示端口
  drivers/SPI/        SPI 封装
  drivers/IIC/        CST816S 触摸
  comms/ble/          NimBLE GATT
```

## BLE 协议

| 项 | UUID |
|---|---|
| Service | `6e400001-b5a3-f393-e0a9-e50e24dcca9e` |
| TX（notify） | `6e400002-b5a3-f393-e0a9-e50e24dcca9e` |
| RX（write） | `6e400003-b5a3-f393-e0a9-e50e24dcca9e` |

- 手机写入的数据走 RX，当前固件只打印到串口，**尚未定义命令协议**；
- 设备状态通过 TX 以 notify 上报；
- 断线后在 `onDisconnect` 里重新 `startAdvertising`，实现自动重连。

## 编译

PlatformIO：

```bash
pio run
pio run -t upload
```

依赖：

- `lvgl/lvgl@^8.3.11`
- `h2zero/NimBLE-Arduino@^2.0.0`

## 当前进度

已完成：

- ST7789 驱动、CST816S 触摸、LVGL 移植
- 三页框架与滑动手势切换
- BLE GATT 服务、连接 / 断开回调与自动重连

进行中：

- 页面内容填充
- BLE 命令协议
- 时间来源

计划：

- 迁移到 ESP32-H2
- MAX30102 心率血氧、六轴 IMU
- 低功耗

## 当前限制

| 项 | 现状 |
|---|---|
| 时间 | **不是真实时间**。没有 WiFi / NTP，也没有 RTC，`time(NULL)` 从 0 开始，屏上显示的是 1970-01-01 起算的开机时长，星期固定“星期四” |
| 天气 / 温度 | 固定显示 `晴天` / `26°C`，是占位文本；原 WiFi 天气任务已移除 |
| BLE 命令 | RX 只打印，不解析；手机写什么都不会改变设备状态 |
| 传感器 | MAX30102、六轴 IMU 只有硬件，驱动未接 |
| 低功耗 | 未做 |

## 说明

- 早期版本包含 WiFi 配网与天气查询，现已从固件中移除，项目只保留 BLE。
- 本项目为个人硬件原型，四层 PCB 已打样，原理图和 PCB 文件不在此仓库。
