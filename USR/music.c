#include "music.h"
#include "tim.h"


#define BUZZER_CHANNEL TIM_CHANNEL_1
#define MUSIC_NUM 5 // 支持的歌曲数量,最大为10

MusicHandler_t MusicHandler = {0};
uint8_t MusicId; // 当前播放歌曲ID

void MusicInit()
{
    MusicHandler.isPlay = 1; // 默认播放
    MusicId = 0;             // 默认播放第一首歌曲
}

void Music_PlayNote(MusicNote_t note)
{
    if (note.frequency == 0)
    {
        __HAL_TIM_SetCompare(&htim2, BUZZER_CHANNEL, 0); // 0% duty cycle
    }
    else
    {
        uint32_t arrVal = (uint32_t)(1000000 / note.frequency) - 1; // Assuming APB1 timer clock is 72MHz
        __HAL_TIM_SET_AUTORELOAD(&htim2, arrVal);                   // 修改pwm频率
        uint32_t ccrVal = arrVal / 2;                               // 50% duty cycle
        __HAL_TIM_SET_COMPARE(&htim2, BUZZER_CHANNEL, ccrVal);      // 改占空比
    }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) // 1ms调用一次
{
    if (MusicHandler.isPlay && htim->Instance == TIM1)
    {
        if (MusicHandler.Music[MusicId].RemainTime == 0) // 音符时间结束
        {
            MusicHandler.Music[MusicId].NoteId++; // 播放下一个音符
            MusicHandler.Music[MusicId].RemainTime =
                MusicHandler.Music[MusicId].MusicNotes[MusicHandler.Music[MusicId].NoteId].duration;
        }
        else if (MusicHandler.Music[MusicId].NoteId >= MUSIC_NOTE_COUNT) // 歌曲结束
        {
            MusicHandler.Music[MusicId].NoteId = 0;     // 重置音符ID
            MusicHandler.Music[MusicId].RemainTime = 0; // 重置剩余时间
            MusicId++;                                  // 播放下一首歌曲
            if (MusicId >= MUSIC_NUM)                   // 超出歌曲数量，重置为第一首
            {
                MusicId = 0;
            }
        }
        else
        {
            Music_PlayNote(MusicHandler.Music[MusicId].MusicNotes[MusicHandler.Music[MusicId].NoteId]);
            MusicHandler.Music[MusicId].RemainTime--;
        }
    }
    else if (MusicHandler.isPlay == 0)
    {
        __HAL_TIM_SetCompare(&htim2, BUZZER_CHANNEL, 0); // 停止播放
    }
}
