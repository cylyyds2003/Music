/**
  ****************************(C) COPYRIGHT 2025 C10****************************
  * @file       music.c/h
  * @brief      music
  *             音乐盒核心代码
  * @note       使用定时器中断和 PWM 播放音乐
  * @history
  *  Version    Date            Author          Modification
  *  V1.0.0     2025-11-5       C10             1. done
  *
  @verbatim
  ==============================================================================
  *              ##### How to use this driver #####
 ==============================================================================
  *      1. 初始化音乐模块 MusicInit()，加载歌曲并启动 UART 接收
  *      2. 通过 Music_PlayById(id) 或 Music_PlayByName(name) 播放歌曲
  *      3. 通过定时器设置1ms溢出中断，每次中断更新判断播放什么频率的音符
  *      4. 使用 PWM 输出到蜂鸣器
  *      5. 蜂鸣器一端接地一端接PA0（TIM2_CH1）电脑RX接PA9 TX接PA10
  ==============================================================================
  @endverbatim 
  * 为了方便，所以我直接把串口中断回调等都写在了这里
  * while(1)我图省事直接用只读指针把所有音乐的信息都打印出来了
  * 开源链接：https://github.com/cylyyds2003/Music
  * 邮箱: chenyilin.yyds@qq.com
  * 欢迎交流~
  ****************************(C) COPYRIGHT 2025 C10****************************
  */


#ifndef __MUSIC_H
#define __MUSIC_H

#define MUSIC_NOTE_COUNT 128
#define MUSIC_NUM 5 // 支持的歌曲数量,最大为10

#include <stdint.h>
typedef struct MusicNote_t 
{
    uint32_t frequency;
    uint32_t duration;  // in milliseconds
} MusicNote_t;

typedef struct Music_t 
{
    MusicNote_t MusicNotes[MUSIC_NOTE_COUNT];  // 歌曲频谱
    uint32_t RemainTime;          // 当前音符剩余时间
    uint8_t NoteId;                 // 当前播放音符ID
    uint16_t Length;                // 歌曲实际音符数量
    char Name[16];                  // 歌曲名字（用来通过串口选择）
} Music_t;

typedef struct Music_Handler_t
{
    Music_t Music[6];         // 最多支持6首歌曲
    uint8_t isPlay;                // 播放状态标志
} MusicHandler_t;

// 初始化歌曲库与 handler
void MusicInit(void);

// 播放单音符（设置 PWM）
void Music_PlayNote(MusicNote_t note);

// 控制接口
void Music_Start(void);
void Music_Stop(void);
// 通过歌曲 ID 播放
void Music_PlayById(uint8_t id);
// 通过歌曲名选择并播放（若存在返回 1，否则返回 0）
uint8_t Music_PlayByName(const char *name);
const MusicHandler_t* GetMusicHandler(void);

#endif /* __MUSIC_H */
