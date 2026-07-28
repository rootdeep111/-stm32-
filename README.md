# 植物守护机器人 (Plant Guardian Robot)

> 基于 STM32F103C8T6 的智能植物养护系统 —— 天津大学电子工艺实习项目

[![MCU](https://img.shields.io/badge/MCU-STM32F103C8T6-blue)](https://www.st.com)
[![IDE](https://img.shields.io/badge/IDE-Keil%20MDK--ARM-green)](https://www.keil.com)
[![Library](https://img.shields.io/badge/StdPeriph-3.5.0-orange)](https://www.st.com)
[![License](https://img.shields.io/badge/License-MIT-lightgrey)](LICENSE)

---

## 项目简介

植物守护机器人是一个基于 STM32F103C8T6 微控制器的嵌入式智能植物养护系统。系统集成了多种传感器（空气温湿度、土壤湿度、光照强度）和执行器（LED补光灯、水泵），通过蓝牙模块实现手机远程遥控，配合语音模块实现语音指令交互，支持自动养护与手动控制两种工作模式。

### 核心功能

| 功能 | 描述 |
|------|------|
| 环境感知 | 实时采集空气温湿度、土壤湿度、光照强度 |
| 自动养护 | 根据传感器数据自动控制补光灯和水泵 |
| 蓝牙遥控 | 通过手机 APP 发送指令，远程控制设备 |
| 语音交互 | 语音命令控制，支持语音播报环境数据 |
| OLED 显示 | 0.96寸 OLED 实时显示传感器数据 |
| 超时恢复 | 手动操作 60 分钟后自动切回自动模式 |

---

## 系统架构

```
┌─────────────────────────────────────────────────────────┐
│                      应用层 (User)                        │
│                      main.c                              │
│           自动控制逻辑 / 蓝牙指令解析 / 语音指令解析        │
├─────────────────────────────────────────────────────────┤
│                    硬件驱动层 (Hardware)                   │
│  LED  │ Bump │ DHT11 │ GY30 │ Soil │ OLED │ Serial*2    │
│  补光灯 │ 水泵  │ 温湿度 │ 光照  │ 土壤  │ 显示屏 │ 蓝牙+语音 │
├─────────────────────────────────────────────────────────┤
│                    系统服务层 (System)                     │
│              Delay (延时)  │  MyRTC (实时时钟)             │
├─────────────────────────────────────────────────────────┤
│              标准外设库 (Library - STM32F10x StdPeriph)    │
│  GPIO │ USART │ I2C │ ADC │ TIM │ RCC │ NVIC │ RTC │ ... │
├─────────────────────────────────────────────────────────┤
│              启动层 (Start - CMSIS + Startup)             │
│       startup_stm32f10x_md.s │ core_cm3 │ system_stm32f10x│
└─────────────────────────────────────────────────────────┘
```

---

## 硬件方案

### 主控芯片

- **型号**: STM32F103C8T6
- **内核**: ARM Cortex-M3
- **主频**: 72MHz
- **存储**: 64KB Flash / 20KB SRAM

### 外设模块

| 模块 | 型号/类型 | 接口 | 功能 |
|------|-----------|------|------|
| 空气温湿度传感器 | DHT11 | 单总线 (PA11) | 采集环境温湿度 |
| 光照传感器 | BH1750 (GY-30) | I2C 软件模拟 (PC14/PC15) | 采集光照强度 |
| 土壤湿度传感器 | 电阻式 | ADC1_CH0 (PA0) | 采集土壤湿度 |
| OLED 显示屏 | 0.96寸 OLED (128x64) | I2C 软件模拟 (PA8/PA12) | 实时数据显示 |
| 补光灯 ×2 | LED 灯珠 | GPIO (PA5/PA6) | 光照补充 |
| 水泵 | 微型水泵 | GPIO (PB5) | 自动浇水 |
| 蓝牙模块 | HC-05/HC-06 | USART1 (PA9/PA10, 9600bps) | 手机遥控 |
| 语音模块 | SU-03T 等 | USART2 (PA2/PA3, 9600bps) | 语音交互 |

### 引脚分配总表

| 外设 | 引脚 | 功能 |
|------|------|------|
| LED1 | PA5 | 补光灯1控制 |
| LED2 | PA6 | 补光灯2控制 |
| Bump | PB5 | 水泵控制 |
| DHT11 | PA11 | 温湿度传感器数据 |
| BH1750 SCL | PC14 | 光照传感器时钟 |
| BH1750 SDA | PC15 | 光照传感器数据 |
| OLED SCL | PA8 | 显示屏时钟 |
| OLED SDA | PA12 | 显示屏数据 |
| Soil | PA0 | 土壤湿度 ADC 输入 |
| USART1 TX | PA9 | 蓝牙发送 |
| USART1 RX | PA10 | 蓝牙接收 |
| USART2 TX | PA2 | 语音模块发送 |
| USART2 RX | PA3 | 语音模块接收 |

---

## 自动控制策略

### 补光灯控制
| 条件 | 动作 |
|------|------|
| 光照强度 ≤ 1000 lux | 开启补光灯 |
| 光照强度 > 1000 lux | 关闭补光灯 |

### 浇水控制
| 条件 | 动作 |
|------|------|
| 土壤湿度 ≤ 20% | 开启水泵 |
| 土壤湿度 ≥ 60% | 关闭水泵 |

### 模式切换
- **自动模式** (`Auto_flag=1`): 系统根据传感器数据自动控制
- **手动模式** (`Auto_flag=0`): 通过蓝牙或语音指令远程控制
- **超时恢复**: 手动操作后无新指令，60 分钟后自动切回自动模式

---

## 通信协议

### 蓝牙指令 (USART1)

数据包格式: `[key,{Name},{Action}]` (以 `[` 开头 `]` 结尾)

| 指令 | 功能 |
|------|------|
| `[key,OLED,up]` | 开启补光灯 |
| `[key,OLED,down]` | 关闭补光灯 |
| `[key,BUMP,up]` | 开启水泵 |
| `[key,BUMP,down]` | 关闭水泵 |
| `[key,TEMP,up]` | 显示温度 |
| `[key,TEMP,down]` | 隐藏温度 |
| `[key,HUMI,up]` | 显示土壤湿度 |
| `[key,HUMI,down]` | 隐藏土壤湿度 |
| `[key,LIGHT,up]` | 显示光照强度 |
| `[key,LIGHT,down]` | 隐藏光照强度 |
| `[key,AUTO,up]` | 强制切换自动模式 |
| `[key,AUTO,down]` | 强制切换手动模式 |

### 语音指令 (USART2)

数据包格式: `@CMD\r\n` (以 `@` 开头，`\r\n` 结尾)

| 指令 | 功能 |
|------|------|
| `@led_on\r\n` | 开启补光灯 |
| `@led_off\r\n` | 关闭补光灯 |
| `@bump_on\r\n` | 开启水泵 |
| `@bump_off\r\n` | 关闭水泵 |
| `@temperature\r\n` | 语音播报当前温度 |
| `@humidity\r\n` | 语音播报当前土壤湿度 |
| `@light\r\n` | 语音播报当前光照强度 |

---

## 开发环境

### 软件工具

| 工具 | 版本/说明 |
|------|-----------|
| IDE | Keil MDK-ARM V5 |
| 固件库 | STM32F10x Standard Peripheral Library V3.5.0 |
| 编译器 | ARMCC V5.06 |
| 下载器 | ST-Link / J-Link / CH340 串口下载 |

### 工程结构

```
Plant_Guardian/
├── Project.uvprojx              # Keil 工程文件
├── keilkill.bat                 # 清理编译产物脚本
├── Start/                       # 启动文件 + CMSIS
│   ├── startup_stm32f10x_md.s   # 启动文件 (中容量)
│   ├── core_cm3.c/h             # Cortex-M3 内核
│   ├── system_stm32f10x.c/h     # 系统时钟配置
│   └── stm32f10x.h              # 寄存器定义
├── Library/                     # STM32 标准外设库
│   └── stm32f10x_*.c/h          # 外设驱动 (GPIO/USART/I2C/ADC/TIM/...)
├── User/                        # 用户应用层
│   ├── main.c                   # 主程序
│   ├── stm32f10x_conf.h         # 外设库配置
│   └── stm32f10x_it.c/h         # 中断服务函数
├── Hardware/                    # 硬件驱动层
│   ├── LED.c/h                  # LED 补光灯驱动
│   ├── bump.c/h                 # 水泵驱动
│   ├── DHT11.c/h                # DHT11 温湿度传感器驱动
│   ├── GY30.c/h                 # BH1750 光照传感器驱动 (含软件 I2C)
│   ├── soil.c/h                 # 土壤湿度传感器驱动
│   ├── AD.c/h                   # ADC 驱动
│   ├── OLED.c/h                 # OLED 显示屏驱动
│   ├── OLED_Font.h              # OLED 字库
│   ├── Serial.c/h               # USART1 蓝牙通信驱动
│   └── Serial2.c/h              # USART2 语音模块驱动
├── System/                      # 系统服务层
│   ├── Delay.c/h                # 延时函数
│   └── MyRTC.c/h                # RTC 实时时钟
├── Objects/                     # 编译中间文件
└── Listings/                    # 链接输出文件
```

---

## 快速开始

### 1. 克隆仓库

```bash
git clone https://github.com/rootdeep111/-stm32-.git
```

### 2. 打开工程

使用 Keil MDK-ARM V5 打开 `Plant_Guardian/Project.uvprojx`

### 3. 编译下载

1. 确认目标芯片为 `STM32F103C8T6`
2. 点击 `Build (F7)` 编译工程
3. 通过 ST-Link 或串口下载到目标板

### 4. 硬件接线

按照 [引脚分配总表](#引脚分配总表) 连接各外设模块。

### 5. 运行

- 上电后系统默认进入自动模式
- OLED 屏幕实时显示传感器数据
- 通过蓝牙助手 APP 发送指令进行遥控
- 通过语音模块发送语音指令进行交互

---

## 项目成员

- 曾敬（天津大学 通信工程）

指导教师：天津大学电气自动化与信息工程学院

---

## 许可证

本项目采用 MIT License 开源，详见 [LICENSE](LICENSE) 文件。

---

## 相关文档

- 项目演示 PPT: `10-植物守护机器人.pptx`
- 项目论文: `植物守护机器人论文.pdf`
- 实习总结报告: `电子工艺实习总结报告-曾敬.docx`