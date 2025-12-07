# STM32 Music Player 🎵

基于 STM32F103C8 的蜂鸣器音乐播放器,支持通过 UART 命令控制多首歌曲播放。

## 📋 项目简介

本项目是一个使用 STM32 HAL 库实现的简易音乐播放系统,通过 PWM 控制无源蜂鸣器播放预设的乐曲。项目采用定时器中断进行音符调度,支持 UART DMA + 空闲中断方式接收串口命令,实现播放控制和曲目切换。

### ✨ 主要特性

- 🎼 **多曲目支持**: 预置 5 首歌曲(音阶、生日快乐、青花瓷、蜂鸣、小星星)
- 🎹 **PWM 音频输出**: 使用 TIM2 PWM 动态调节频率和占空比
- ⏱️ **精确定时**: TIM1 1ms 中断实现音符节拍控制
- 📡 **UART 控制**: DMA + 空闲中断接收串口命令,支持 start/stop/歌曲名切换
- 🔄 **无阻塞播放**: 完全基于中断驱动,主循环无阻塞
- 💡 **状态指示**: LED 闪烁指示系统运行状态

## 🛠️ 硬件需求

- **MCU**: STM32F103C8T6 (BluePill 或同型号开发板)
- **蜂鸣器**: 无源蜂鸣器 (连接到 TIM2_CH1, 默认 PA0)
- **串口**: USART1 (PA9/PA10) 用于命令输入
- **LED**: 可选状态指示灯 (根据实际引脚配置)

### 引脚配置

| 功能 | 引脚 | 说明 |
|------|------|------|
| 蜂鸣器 PWM | PA0 (TIM2_CH1) | PWM 输出控制蜂鸣器 |
| UART TX | PA9 (USART1_TX) | 串口发送 |
| UART RX | PA10 (USART1_RX) | 串口接收 (DMA) |
| LED | PC13 | 状态指示灯 (0.5s 闪烁) |

## 📦 软件架构

### 文件结构

```
4 Music/
├── Core/
│   ├── Inc/         # HAL 头文件
│   └── Src/         # HAL 源文件 (main.c, 外设初始化)
├── Drivers/         # STM32 HAL 驱动库
├── USR/
│   ├── music.h      # 音乐播放器头文件
│   └── music.c      # 音乐播放器实现
├── MDK-ARM/         # Keil 工程文件
├── spi_test.ioc     # STM32CubeMX 配置文件
└── README.md        # 本文件
```

### 核心模块

#### 1. 定时器配置
- **TIM1**: 1ms 基准定时器,用于音符计时和 LED 闪烁
- **TIM2**: PWM 输出,基频 1MHz,通过动态修改 ARR 实现不同音高

#### 2. UART 接收
- **DMA 模式**: 后台接收数据到 64 字节缓冲区
- **空闲中断**: 检测串口数据帧结束,触发命令解析

#### 3. 音乐数据结构
```c
typedef struct {
    uint32_t frequency;  // 音符频率 (Hz)
    uint32_t duration;   // 持续时间 (ms)
} MusicNote_t;

typedef struct {
    MusicNote_t MusicNotes[128];  // 音符数组
    uint16_t Length;              // 音符数量
    char Name[16];                // 歌曲名称
    // ... 状态字段
} Music_t;
```

## 🚀 快速开始

### 1. 环境准备
- **IDE**: Keil MDK-ARM V5 或 STM32CubeIDE
- **烧录器**: ST-Link V2
- **串口工具**: 串口调试助手 (波特率 115200, 8N1)

### 2. 编译与烧录
```bash
# 使用 Keil
打开 MDK-ARM/spi_test.uvprojx
编译项目 (F7)
下载到开发板 (F8)

# 或使用 STM32CubeIDE
导入项目
Build All
Run/Debug
```

### 3. 串口控制命令

通过串口发送以下命令控制播放:

| 命令 | 功能 | 说明 |
|------|------|------|
| `start` | 继续播放 | 从暂停位置恢复播放 |
| `stop` | 暂停播放 | 保持当前位置暂停 |
| `scale` | 播放音阶 | 简单的 CDEFGAB 音阶演示 |
| `happy` | 生日快乐 | Happy Birthday 简化版 |
| `china` | 青花瓷 | 周杰伦《青花瓷》片段 |
| `beep` | 蜂鸣测试 | 1kHz 短促蜂鸣 |
| `star` | 小星星 | Twinkle Twinkle Little Star |

**示例:**
```
发送: china       // 播放青花瓷
发送: stop        // 暂停
发送: start       // 继续播放
发送: star        // 切换到小星星
```

## 🎼 添加自定义歌曲

### 步骤 1: 定义音符数组
在 `USR/music.c` 的 `LoadDefaultSongs()` 函数中添加:

```c
strcpy(MusicHandler.Music[5].Name, "mysong");
MusicHandler.Music[5].Length = 4;
MusicHandler.Music[5].MusicNotes[0] = (MusicNote_t){523, 500};  // C5, 500ms
MusicHandler.Music[5].MusicNotes[1] = (MusicNote_t){587, 500};  // D5
MusicHandler.Music[5].MusicNotes[2] = (MusicNote_t){659, 500};  // E5
MusicHandler.Music[5].MusicNotes[3] = (MusicNote_t){0,   500};  // 休止符
```

### 步骤 2: 更新宏定义
在 `USR/music.c` 修改歌曲数量:
```c
#define MUSIC_NUM 6  // 原来是 5
```

### 常用音符频率参考

| 音名 | 频率 (Hz) | 音名 | 频率 (Hz) |
|------|-----------|------|-----------|
| C4 | 262 | C5 | 523 |
| D4 | 294 | D5 | 587 |
| E4 | 330 | E5 | 659 |
| F4 | 349 | F5 | 698 |
| G4 | 392 | G5 | 784 |
| A4 | 440 | A5 | 880 |
| B4 | 494 | B5 | 988 |

> **提示**: 频率为 0 表示休止符(静音)

## ⚙️ 配置说明

### PWM 频率计算
```c
// TIM2 基频 1MHz, ARR 计算公式:
ARR = 1000000 / frequency - 1

// 例如 440Hz (A4):
ARR = 1000000 / 440 - 1 = 2272

// 占空比 25% (CCR):
CCR = ARR / 4 = 568
```

### 修改播放速度
在 `USR/music.c` 的音符数组中调整 `duration` 字段 (单位: ms):
```c
MusicHandler.Music[x].MusicNotes[n] = (MusicNote_t){440, 250};  // 250ms
```

### UART 缓冲区大小
如需扩展命令长度,修改 `UART_DMA_BUF_LEN`:
```c
#define UART_DMA_BUF_LEN 128  // 默认 64 字节
```

## 🔧 故障排查

### 问题 1: 蜂鸣器无声
- ✅ 检查蜂鸣器是否为**无源蜂鸣器** (有源蜂鸣器不适用)
- ✅ 确认 PWM 引脚连接正确 (TIM2_CH1 默认 PA0)
- ✅ 测量引脚输出波形 (示波器/逻辑分析仪)
- ✅ 检查 `HAL_TIM_PWM_Start()` 是否调用

### 问题 2: 串口命令无响应
- ✅ 波特率设置 115200
- ✅ 确认 RX/TX 引脚未接反
- ✅ 检查 DMA 通道配置 (USART1_RX → DMA1_Channel5)
- ✅ 空闲中断是否使能 (`__HAL_UART_ENABLE_IT`)

### 问题 3: 音高不准确
- ✅ 确认 TIM2 时钟源为 72MHz (通过 CubeMX 检查)
- ✅ PSC 预分频器设置为 71 (实现 1MHz 基频)
- ✅ 检查频率计算公式是否正确

## 📚 技术细节

### 中断优先级
```c
NVIC_SetPriority(TIM1_UP_TIM16_IRQn, 0);   // 最高优先级 (音符调度)
NVIC_SetPriority(USART1_IRQn, 2);          // 中等优先级 (UART 空闲)
NVIC_SetPriority(DMA1_Channel5_IRQn, 3);   // 低优先级 (DMA 传输)
```

### 音符调度逻辑
```
TIM1 中断 (1ms) → RemainTime-- → 0? → 加载下一音符 → Music_PlayNote()
                    ↓
                LED 闪烁计数
```

### 内存占用
- **Flash**: ~25KB (代码 + 常量数据)
- **RAM**: ~3KB (包含音乐缓冲区)
- **每首歌**: ~1KB (128 音符上限)

## 🤝 贡献指南

欢迎提交 Issue 和 Pull Request!

### 代码规范
- 遵循现有代码风格 (K&R 缩进)
- 添加必要的注释
- 更新 README 文档

## 🙏 致谢

- STMicroelectronics - STM32 HAL 库
- 音乐谱面参考自网络公开资源
- 51 单片机音乐移植参考

## 📧 联系方式

- **Issues**: [GitHub Issues](https://github.com/cylyyds2003/Music/issues)
- **QQ邮箱**: chenyilin.yyds@qq.com

---

⭐ 如果这个项目对您有帮助,请给个 Star!
