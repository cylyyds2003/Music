#include "music.h"
#include "tim.h"
#include "usart.h"
#include <string.h>
#include "gpio.h"
extern UART_HandleTypeDef huart1;

// UART 单字节接收缓冲（供中断使用）
uint8_t music_uart_rx_byte = 0;
char uart_ring[20];
uint8_t uart_idx = 0;

#define BUZZER_CHANNEL TIM_CHANNEL_1
#define MUSIC_NUM 5 // 支持的歌曲数量,最大为10

MusicHandler_t MusicHandler = {0};
uint8_t MusicId = 0; // 当前播放歌曲ID

// 内部：载入几首示例歌曲（简单旋律，频率Hz，时长ms）
static void LoadDefaultSongs(void)
{
    // 清空
    memset(&MusicHandler, 0, sizeof(MusicHandler));

    // 示例 1: 简单音阶（song: scale）
    strcpy(MusicHandler.Music[0].Name, "scale");
    MusicHandler.Music[0].Length = 8;
    MusicHandler.Music[0].MusicNotes[0] = (MusicNote_t){440, 200}; // A4
    MusicHandler.Music[0].MusicNotes[1] = (MusicNote_t){494, 200}; // B4
    MusicHandler.Music[0].MusicNotes[2] = (MusicNote_t){523, 200}; // C5
    MusicHandler.Music[0].MusicNotes[3] = (MusicNote_t){587, 200}; // D5
    MusicHandler.Music[0].MusicNotes[4] = (MusicNote_t){659, 200}; // E5
    MusicHandler.Music[0].MusicNotes[5] = (MusicNote_t){698, 200}; // F5
    MusicHandler.Music[0].MusicNotes[6] = (MusicNote_t){784, 200}; // G5
    MusicHandler.Music[0].MusicNotes[7] = (MusicNote_t){880, 400}; // A5

    // 示例 2: 简化 "Happy Birthday"
    strcpy(MusicHandler.Music[1].Name, "happy");
    MusicHandler.Music[1].Length = 8;
    MusicHandler.Music[1].MusicNotes[0] = (MusicNote_t){264, 300};
    MusicHandler.Music[1].MusicNotes[1] = (MusicNote_t){264, 200};
    MusicHandler.Music[1].MusicNotes[2] = (MusicNote_t){297, 500};
    MusicHandler.Music[1].MusicNotes[3] = (MusicNote_t){264, 500};
    MusicHandler.Music[1].MusicNotes[4] = (MusicNote_t){352, 500};
    MusicHandler.Music[1].MusicNotes[5] = (MusicNote_t){330, 1000};
    MusicHandler.Music[1].MusicNotes[6] = (MusicNote_t){0, 200};
    MusicHandler.Music[1].MusicNotes[7] = (MusicNote_t){0, 200};

    // 示例 3: 简化 "Twinkle" (部分)
    strcpy(MusicHandler.Music[2].Name, "twinkle");
    MusicHandler.Music[2].Length = 8;
    MusicHandler.Music[2].MusicNotes[0] = (MusicNote_t){392, 400};
    MusicHandler.Music[2].MusicNotes[1] = (MusicNote_t){392, 400};
    MusicHandler.Music[2].MusicNotes[2] = (MusicNote_t){587, 400};
    MusicHandler.Music[2].MusicNotes[3] = (MusicNote_t){587, 400};
    MusicHandler.Music[2].MusicNotes[4] = (MusicNote_t){659, 400};
    MusicHandler.Music[2].MusicNotes[5] = (MusicNote_t){659, 400};
    MusicHandler.Music[2].MusicNotes[6] = (MusicNote_t){587, 800};
    MusicHandler.Music[2].MusicNotes[7] = (MusicNote_t){0, 200};

    // 示例 4: 简单节拍（beep）
    strcpy(MusicHandler.Music[3].Name, "beep");
    MusicHandler.Music[3].Length = 4;
    MusicHandler.Music[3].MusicNotes[0] = (MusicNote_t){1000, 100};
    MusicHandler.Music[3].MusicNotes[1] = (MusicNote_t){0, 50};
    MusicHandler.Music[3].MusicNotes[2] = (MusicNote_t){1000, 100};
    MusicHandler.Music[3].MusicNotes[3] = (MusicNote_t){0, 500};

    // 示例 5: 静音（占位）
    strcpy(MusicHandler.Music[4].Name, "silent");
    MusicHandler.Music[4].Length = 1;
    MusicHandler.Music[4].MusicNotes[0] = (MusicNote_t){0, 1000};
}

void MusicInit(void)
{
    LoadDefaultSongs();
    MusicHandler.isPlay = 1; // 默认播放，等待串口命令
    MusicId = 0;
    MusicHandler.Music[MusicId].NoteId = 0;
    MusicHandler.Music[MusicId].RemainTime = MusicHandler.Music[MusicId].MusicNotes[0].duration;

    __HAL_UART_ENABLE_IT(&huart1,UART_IT_IDLE);
    HAL_UART_Receive_IT(&huart1, &music_uart_rx_byte, 1);
}

void Music_PlayNote(MusicNote_t note)
{
    if (note.frequency == 0)
    {
        __HAL_TIM_SET_COMPARE(&htim2, BUZZER_CHANNEL, 0); // 0% duty cycle
    }
    else
    {
        uint32_t arrVal = (uint32_t)(1000000U / note.frequency) - 1U; // 1MHz timer base
        // 限制 ARR（防止超出 32/16 位限制），TIM2 在 F1 通常为 32 位，但仍加保护
        if (arrVal > 0xFFFFU) arrVal = 0xFFFFU;
        __HAL_TIM_SET_AUTORELOAD(&htim2, arrVal);                   // 修改 PWM 周期
        uint32_t ccrVal = arrVal / 2U;                              // 50% duty cycle
        __HAL_TIM_SET_COMPARE(&htim2, BUZZER_CHANNEL, ccrVal);      // 改占空比
    }
}

// 1ms 调用一次，负责推进音乐计时
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) // 1ms调用一次
{
    static uint16_t led_toggle_counter = 0;
    led_toggle_counter++;

    if (htim->Instance != TIM1) return; // 只在 TIM1 的 1ms 中断中处理

    if (led_toggle_counter >= 500) // 每秒切换一次
    {
        HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
        led_toggle_counter = 0;
    }
    if (MusicHandler.isPlay)
    {
        Music_t *cur = &MusicHandler.Music[MusicId];
        // 边界保护
        if (cur->Length == 0) return;

        // 如果当前 NoteId 超过长度，重置并切换下一首
        if (cur->NoteId >= cur->Length)
        {
            cur->NoteId = 0;
            cur->RemainTime = cur->MusicNotes[0].duration;
            // 播放下一首
            MusicId++;
            if (MusicId >= MUSIC_NUM) MusicId = 0;
            cur = &MusicHandler.Music[MusicId];
        }

        // 如果需要加载新的音符（RemainTime == 0），则播放当前音符并设定剩余时间
        if (cur->RemainTime == 0)
        {
            cur->NoteId++;
            cur->RemainTime = cur->MusicNotes[cur->NoteId].duration;
        }
        Music_PlayNote(cur->MusicNotes[cur->NoteId]);

        // 每 1ms 递减
        if (cur->RemainTime > 0)
        {
            cur->RemainTime--;
            // 当递减到 0 时，下次中断会递增 NoteId 并加载下一个音符
            if (cur->RemainTime == 0)
            {
                cur->NoteId++;
                cur->RemainTime = cur->MusicNotes[cur->NoteId].duration;
            }
        }
    }
    else
    {
        // 暂停时保持计数器位置，但关闭输出
        __HAL_TIM_SET_COMPARE(&htim2, BUZZER_CHANNEL, 0);
    }
}

// UART 接收回调（接收单字节，调用后需要再次开启接收）
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1)
    {
        // 简单环形缓冲：追加并保持以 null 结尾
        uart_idx++;
        uart_ring[uart_idx] = (char)music_uart_rx_byte;
        if (uart_idx >= sizeof(uart_ring)) uart_idx = 0;
        // 保证字符串可用（把末位设为0，若环绕需谨慎）
        uint8_t tail = (uart_idx == 0) ? (sizeof(uart_ring) - 1) : (uart_idx - 1);
        uart_ring[tail] = '\0';

        // 检查命令 —— 不依赖回车，只要接收缓冲中出现关键字即触发
        if (strstr(uart_ring, "start") != NULL)
        {
            Music_Start();
            // 清除 ring 防止重复匹配
            // memset(uart_ring, 0, sizeof(uart_ring));
            uart_idx = 0;
        }
        else if (strstr(uart_ring, "stop") != NULL)
        {
            Music_Stop();
            // memset(uart_ring, 0, sizeof(uart_ring));
            uart_idx = 0;
        }
        else
        {
            // 检查是否包含歌曲名（支持部分匹配）
            for (uint8_t i = 0; i < MUSIC_NUM; i++)
            {
                if (MusicHandler.Music[i].Length == 0) continue;
                if (strstr(uart_ring, MusicHandler.Music[i].Name) != NULL)
                {
                    Music_PlayById(i);
                    // memset(uart_ring, 0, sizeof(uart_ring));
                    uart_idx = 0;
                    break;
                }
            }
        }
        // 重新启动下一字节接收
        HAL_UART_Receive_IT(&huart1, &music_uart_rx_byte, 1);
    }
}

// 控制接口实现
void Music_Start(void)
{
    MusicHandler.isPlay = 1;
    // 当从暂停恢复时，不重置 NoteId/RemainTime，直接继续
}

void Music_Stop(void)
{
    MusicHandler.isPlay = 0;
    // 停止输出由中断处理函数关闭输出
}

void Music_PlayById(uint8_t id)
{
    if (id >= MUSIC_NUM) return;
    MusicId = id;
    MusicHandler.Music[MusicId].NoteId = 0;
    MusicHandler.Music[MusicId].RemainTime = MusicHandler.Music[MusicId].MusicNotes[0].duration;
    // 立即开始播放
    Music_Start();
}

uint8_t Music_PlayByName(const char *name)
{
    for (uint8_t i = 0; i < MUSIC_NUM; i++)
    {
        if (strcmp(name, MusicHandler.Music[i].Name) == 0)
        {
            Music_PlayById(i);
            return 1;
        }
    }
    return 0;
}
