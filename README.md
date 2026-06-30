# SmartClock

基于 STM32F103C8 + FreeRTOS 的智能桌面时钟，支持 OLED 显示、温湿度监测、闹钟、时间编辑及低功耗待机唤醒。

## 硬件平台

| 组件 | 型号 / 参数 |
|------|-------------|
| MCU | STM32F103C8 (Cortex-M3, 72MHz, 64KB Flash, 20KB RAM) |
| 显示 | 0.96" OLED 128×64 (SSD1306, I2C 地址 0x78) |
| 温湿度 | DHT11 |
| 时钟源 | LSE 32.768kHz（优先）/ LSI ~40kHz（回退） |
| 按键 | 4 个轻触按键 |
| 蜂鸣器 | 有源蜂鸣器 |
| RTOS | FreeRTOS v11.3.0 |

## 引脚连接

| 外设 | 引脚 | 说明 |
|------|------|------|
| OLED SCL | PB8 | I2C 时钟（开漏） |
| OLED SDA | PB9 | I2C 数据（开漏） |
| DHT11 DAT | PB13 | 单总线数据 |
| KEY1 | PB11 | 模式切换 / 保存 |
| KEY2 | PB1 | 进入编辑 / 切换字段 |
| KEY3 | PA6 | 数值 + |
| KEY4 | PA4 | 数值 - |
| Buzzer | PA1 | 蜂鸣器 |

## 功能

### 主页模式（默认）

```
+-- OLED 128×64 --+
| 2025-03-15      |  ← 第 1 行：日期
| 14:30:45        |  ← 第 2 行：时间
|                 |  ← 第 3 行：保留
| T:25C H:60%     |  ← 第 4 行：温湿度
+-----------------+
```

- 实时显示当前日期时间（RTC）
- 每 2 秒更新一次温湿度
- **KEY1**：切换到闹钟设置模式
- **KEY2**：进入时间编辑模式

### 时间编辑模式

- **KEY2**：循环切换编辑字段（年 → 月 → 日 → 时 → 分 → 秒）
- **KEY3**：当前字段 +1
- **KEY4**：当前字段 -1
- **KEY1**：保存到 RTC 并退出编辑
- 编辑中的字段以 500ms 周期闪烁指示

### 闹钟模式

```
+-- OLED 128×64 --+
|   SET ALARM     |
|                 |
|  [07]:30  ON    |  ← 编辑 HH:MM 及开关
| K2:Sel K3:+ K4:-|
+-----------------+
```

- 到达闹钟时间自动触发蜂鸣器
- 按任意键关闭蜂鸣器
- **KEY1**：保存闹钟设置并返回主页

## FreeRTOS 任务架构

```
优先级 3: KeyTask     1ms   按键消抖扫描 + 事件分发
优先级 2: DisplayTask 50ms  RTC 读取 + OLED 刷新 + 闹钟检测 + DHT11 读取
优先级 1: PowerTask   1s    空闲超时检测 + 待机进入
优先级 0: IDLE              自动休眠 (tickless idle)
```

## 低功耗待机

| 参数 | 值 |
|------|-----|
| 待机触发 | 无按键操作 **5 分钟** |
| 待机模式 | STM32 Standby（仅备份域供电） |
| 唤醒方式 | 按 **KEY1** |
| 状态保存 | BKP 备份寄存器（BKP_DR1~DR4） |

工作流程：

```
正常运行 → 5 分钟无按键 → 清屏 → 保存时间戳到 BKP
→ 设置 RTC 闹钟 1 秒后 → 进入 Standby

待机唤醒（系统复位）→ 检测 BKP 待机标记
→ Key1 未按下 → 立即重新进入待机
→ Key1 按下   → 正常启动
```

## 编译与烧录

### 环境要求

- **IDE**：Keil MDK-ARM (µVision) v5
- **编译器**：ARM Compiler 5 (ARMCC)
- **库**：STM32 Standard Peripheral Library v3.5.0

### 工程配置

1. 打开 `Project.uvprojx`
2. 确认 Include Paths 包含以下目录：
   - `.\Start`
   - `.\Library`
   - `.\User`
   - `.\System`
   - `.\Hardware`
   - `.\FreeRTOS\Inc`
3. 确认 Define 中包含 `USE_STDPERIPH_DRIVER`
4. F7 编译 → F8 下载

### 需添加到工程的文件组

| Group | 文件 |
|-------|------|
| FreeRTOS | `FreeRTOS/Src/*.c` (9 个文件) |
| User | `User/main.c`, `User/stm32f10x_it.c`, `User/stm32f10x_conf.h`, `User/power_manager.c` |
| Hardware | `Hardware/*.c` (含 DHT11.c, OLED.c, Key.c 等) |
| System | `System/Delay.c`, `System/Timer.c` |
| Start | `Start/*.c`, `Start/*.s` |
| Library | `Library/*.c` |

## 项目结构

```
SmartClock/
├── User/                   # 应用层
│   ├── main.c              # 入口 + FreeRTOS 任务
│   ├── power_manager.c/h   # 低功耗待机管理
│   ├── stm32f10x_conf.h    # 外设库配置
│   └── stm32f10x_it.c/h    # 中断服务（FreeRTOS 部分由 port.c 接管）
├── Hardware/               # 硬件驱动
│   ├── OLED.c/h             # SSD1306 I2C OLED
│   ├── OLED_Font.h          # 8×16 ASCII 字库
│   ├── Key.c/h              # 4 键消抖 + 空闲计时
│   ├── DHT11.c/h            # DHT11 温湿度传感器
│   ├── LED.c/h              # LED 驱动
│   ├── Buzzer.c/h           # 蜂鸣器驱动
│   ├── HomePageMode.c/h     # 主页显示 + 时间编辑
│   └── AlarmMode.c/h        # 闹钟设置界面
├── System/                  # 系统层
│   ├── Delay.c/h            # DWT 微秒延时
│   └── Timer.c/h            # RTC + 待机进出管理
├── FreeRTOS/                # FreeRTOS v11.3.0
│   ├── Inc/                 # 头文件（含 FreeRTOSConfig.h）
│   └── Src/                 # 内核源码
├── Start/                   # 启动文件
│   ├── startup_stm32f10x_md.s
│   ├── system_stm32f10x.c
│   └── core_cm3.c
├── Library/                 # STM32 标准外设库 v3.5.0
└── Project.uvprojx          # Keil µVision 工程
```
