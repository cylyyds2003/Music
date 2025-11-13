#ifndef __MUSIC_H
#define __MUSIC_H

#define MUSIC_NOTE_COUNT 128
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


#endif /* __MUSIC_H */
