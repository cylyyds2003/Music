#ifndef __MUSIC_H
#define __MUSIC_H

#define MUSIC_NOTE_COUNT 128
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
} Music_t;

typedef struct Music_Handler_t
{
    Music_t Music[10];         // 最多支持10首歌曲
    uint8_t isPlay;                // 播放状态标志
} MusicHandler_t;


void Music_PlayNote(MusicNote_t note);


#endif /* __MUSIC_H */
