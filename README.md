# ESP32-based Smartwatch

基于 ESP32 的智能手表原型：240×280 SPI 彩屏 + 电容触摸 + LVGL 界面 + NimBLE BLE。

> 当前固件跑在 ESP32 上，目标主控为 ESP32-H2；原理图与 PCB 不在本仓库。

## 功能

- 时间页 + 2 个待填充页面，LVGL 8.3 渲染，触摸滑动切页
- NimBLE GATT server，手机可连接；断线回调里自动重新广播
- TX 用 notify、RX 用 write，双向收发
- 预留 MAX30102 心率血氧、六轴 IMU 接口

## 硬件

| 模块 | 型号 / 连接 |
|---|---|
| 显示屏 | ST7789 240×280，SPI：SCK 18 / MOSI 23 / CS 5 / DC 15 / RST 21 |
| 触摸 | CST816S，I2C：SDA 32 / SCL 33 / RST 25，地址 0x15 |
| 主控 | 当前 ESP32，目标 ESP32-H2 |
| PCB | 四层板，已打样；预留 IMU 与 MAX30102 |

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

手机写入指令走 RX，设备状态通过 TX 以 notify 上报。断线后在 `onDisconnect` 里重新 `startAdvertising`，实现自动重连。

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
- 多页面框架（时间页 + 2 个空页）
- BLE GATT 服务、连接 / 断开回调与自动重连

进行中：

- 页面内容填充
- 传感器接入

计划：

- 迁移到 ESP32-H2
- MAX30102 心率血氧、六轴 IMU
- 低功耗

## 说明

- 早期版本包含 WiFi 配网与天气查询，现已从固件中移除，项目只保留 BLE；界面中的天气 / 温度字段为占位文本。
- 本项目为个人硬件原型，四层 PCB 已打样，原理图和 PCB 文件不在此仓库。