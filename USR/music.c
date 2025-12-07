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

#include "music.h"
#include "tim.h"
#include "usart.h"
#include <string.h>
#include "gpio.h"
extern UART_HandleTypeDef huart1;

/* 使用 DMA + 空闲中断接收不定长数据 */
#define BUZZER_CHANNEL TIM_CHANNEL_1
#define UART_DMA_BUF_LEN 64
uint8_t uart_dma_buf[UART_DMA_BUF_LEN];
char uart_tmp[UART_DMA_BUF_LEN + 1]; // 临时 null 结尾缓冲用于 strstr

MusicHandler_t MusicHandler = {0};
uint8_t MusicId = 0; // 当前播放歌曲ID

const MusicHandler_t *GetMusicHandler(void)
{
  return &MusicHandler;
}
// 内部：载入几首示例歌曲（简单旋律，频率Hz，时长ms）
static void LoadDefaultSongs(void)
{
  // 清空
  memset(&MusicHandler, 0, sizeof(MusicHandler));

  // 简单音阶（song: scale）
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

  // 简化 "Happy Birthday"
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

  // 青花瓷
  strcpy(MusicHandler.Music[2].Name, "china");
  MusicHandler.Music[2].Length = 87;
  // 天青色等烟雨 而我在等你 (0553236 23532)
  MusicHandler.Music[2].MusicNotes[0] = (MusicNote_t){0, 400};    // 0,4拍
  MusicHandler.Music[2].MusicNotes[1] = (MusicNote_t){587, 400};  // 24=低音5,4拍
  MusicHandler.Music[2].MusicNotes[2] = (MusicNote_t){587, 400};  // 24,4拍
  MusicHandler.Music[2].MusicNotes[3] = (MusicNote_t){494, 400};  // 21=低音3,4拍
  MusicHandler.Music[2].MusicNotes[4] = (MusicNote_t){440, 400};  // 19=低音2,4拍
  MusicHandler.Music[2].MusicNotes[5] = (MusicNote_t){494, 400};  // 21,4拍
  MusicHandler.Music[2].MusicNotes[6] = (MusicNote_t){262, 800};  // 14=超低音6,8拍
  MusicHandler.Music[2].MusicNotes[7] = (MusicNote_t){440, 400};  // 19,4拍
  MusicHandler.Music[2].MusicNotes[8] = (MusicNote_t){494, 400};  // 21,4拍
  MusicHandler.Music[2].MusicNotes[9] = (MusicNote_t){587, 400};  // 24,4拍
  MusicHandler.Music[2].MusicNotes[10] = (MusicNote_t){494, 400}; // 21,4拍
  MusicHandler.Music[2].MusicNotes[11] = (MusicNote_t){440, 600}; // 19,16拍
  // 炊烟袅袅升起 隔江千万里 (0553235 23521)
  MusicHandler.Music[2].MusicNotes[12] = (MusicNote_t){0, 400};
  MusicHandler.Music[2].MusicNotes[13] = (MusicNote_t){587, 400}; // 24,4
  MusicHandler.Music[2].MusicNotes[14] = (MusicNote_t){587, 400}; // 24,4
  MusicHandler.Music[2].MusicNotes[15] = (MusicNote_t){494, 400}; // 21,4
  MusicHandler.Music[2].MusicNotes[16] = (MusicNote_t){440, 400}; // 19,4
  MusicHandler.Music[2].MusicNotes[17] = (MusicNote_t){494, 400}; // 21,4
  MusicHandler.Music[2].MusicNotes[18] = (MusicNote_t){247, 800}; // 12=超低音5,8拍
  MusicHandler.Music[2].MusicNotes[19] = (MusicNote_t){440, 400}; // 19,4
  MusicHandler.Music[2].MusicNotes[20] = (MusicNote_t){494, 400}; // 21,4
  MusicHandler.Music[2].MusicNotes[21] = (MusicNote_t){587, 400}; // 24,4
  MusicHandler.Music[2].MusicNotes[22] = (MusicNote_t){440, 400}; // 19,4
  MusicHandler.Music[2].MusicNotes[23] = (MusicNote_t){392, 600}; // 17=低音1,16拍
  // 在瓶底书刻你名字如飘影 (01235654 53322)
  MusicHandler.Music[2].MusicNotes[24] = (MusicNote_t){0, 400};
  MusicHandler.Music[2].MusicNotes[25] = (MusicNote_t){392, 400}; // 17,4
  MusicHandler.Music[2].MusicNotes[26] = (MusicNote_t){440, 400}; // 19,4
  MusicHandler.Music[2].MusicNotes[27] = (MusicNote_t){494, 400}; // 21,4
  MusicHandler.Music[2].MusicNotes[28] = (MusicNote_t){587, 400}; // 24,4
  MusicHandler.Music[2].MusicNotes[29] = (MusicNote_t){659, 400}; // 26=中音6,4拍
  MusicHandler.Music[2].MusicNotes[30] = (MusicNote_t){587, 400}; // 24,4
  MusicHandler.Music[2].MusicNotes[31] = (MusicNote_t){523, 400}; // 22=低音4,4拍
  MusicHandler.Music[2].MusicNotes[32] = (MusicNote_t){587, 400}; // 24,4
  MusicHandler.Music[2].MusicNotes[33] = (MusicNote_t){494, 400}; // 21,4
  MusicHandler.Music[2].MusicNotes[34] = (MusicNote_t){494, 400}; // 21,4
  MusicHandler.Music[2].MusicNotes[35] = (MusicNote_t){440, 400}; // 19,4
  MusicHandler.Music[2].MusicNotes[36] = (MusicNote_t){440, 800}; // 19,16拍
  // 就当我为遇见你伏笔
  MusicHandler.Music[2].MusicNotes[37] = (MusicNote_t){0, 400};
  MusicHandler.Music[2].MusicNotes[38] = (MusicNote_t){392, 400};  // 17,4
  MusicHandler.Music[2].MusicNotes[39] = (MusicNote_t){440, 400};  // 19,4
  MusicHandler.Music[2].MusicNotes[40] = (MusicNote_t){392, 400};  // 17,4
  MusicHandler.Music[2].MusicNotes[41] = (MusicNote_t){392, 400};  // 17,4
  MusicHandler.Music[2].MusicNotes[42] = (MusicNote_t){440, 400};  // 19,4
  MusicHandler.Music[2].MusicNotes[43] = (MusicNote_t){392, 400};  // 17,4
  MusicHandler.Music[2].MusicNotes[44] = (MusicNote_t){440, 400};  // 19,4
  MusicHandler.Music[2].MusicNotes[45] = (MusicNote_t){440, 400};  // 19,4
  MusicHandler.Music[2].MusicNotes[46] = (MusicNote_t){494, 800};  // 21,8拍
  MusicHandler.Music[2].MusicNotes[47] = (MusicNote_t){587, 400};  // 24,4
  MusicHandler.Music[2].MusicNotes[48] = (MusicNote_t){494, 400};  // 21,4
  MusicHandler.Music[2].MusicNotes[49] = (MusicNote_t){494, 1200}; // 21,12拍
  // 天青色等烟雨 而我在等你 (第二遍)
  MusicHandler.Music[2].MusicNotes[50] = (MusicNote_t){0, 400};
  MusicHandler.Music[2].MusicNotes[51] = (MusicNote_t){587, 400}; // 24,4
  MusicHandler.Music[2].MusicNotes[52] = (MusicNote_t){587, 400}; // 24,4
  MusicHandler.Music[2].MusicNotes[53] = (MusicNote_t){494, 400}; // 21,4
  MusicHandler.Music[2].MusicNotes[54] = (MusicNote_t){440, 400}; // 19,4
  MusicHandler.Music[2].MusicNotes[55] = (MusicNote_t){494, 400}; // 21,4
  MusicHandler.Music[2].MusicNotes[56] = (MusicNote_t){262, 800}; // 14,8
  MusicHandler.Music[2].MusicNotes[57] = (MusicNote_t){440, 400}; // 19,4
  MusicHandler.Music[2].MusicNotes[58] = (MusicNote_t){494, 400}; // 21,4
  MusicHandler.Music[2].MusicNotes[59] = (MusicNote_t){587, 400}; // 24,4
  MusicHandler.Music[2].MusicNotes[60] = (MusicNote_t){494, 400}; // 21,4
  MusicHandler.Music[2].MusicNotes[61] = (MusicNote_t){440, 600}; // 19,16
  // 月色被打捞起 掩盖了结局
  MusicHandler.Music[2].MusicNotes[62] = (MusicNote_t){0, 400};
  MusicHandler.Music[2].MusicNotes[63] = (MusicNote_t){587, 400}; // 24,4
  MusicHandler.Music[2].MusicNotes[64] = (MusicNote_t){587, 400}; // 24,4
  MusicHandler.Music[2].MusicNotes[65] = (MusicNote_t){494, 400}; // 21,4
  MusicHandler.Music[2].MusicNotes[66] = (MusicNote_t){440, 400}; // 19,4
  MusicHandler.Music[2].MusicNotes[67] = (MusicNote_t){494, 400}; // 21,4
  MusicHandler.Music[2].MusicNotes[68] = (MusicNote_t){247, 800}; // 12,8
  MusicHandler.Music[2].MusicNotes[69] = (MusicNote_t){440, 400}; // 19,4
  MusicHandler.Music[2].MusicNotes[70] = (MusicNote_t){494, 400}; // 21,4
  MusicHandler.Music[2].MusicNotes[71] = (MusicNote_t){587, 400}; // 24,4
  MusicHandler.Music[2].MusicNotes[72] = (MusicNote_t){440, 400}; // 19,4
  MusicHandler.Music[2].MusicNotes[73] = (MusicNote_t){392, 600}; // 17,16
  // 如传世的青花瓷在独自美丽
  MusicHandler.Music[2].MusicNotes[74] = (MusicNote_t){0, 400};
  MusicHandler.Music[2].MusicNotes[75] = (MusicNote_t){392, 400};  // 17,4
  MusicHandler.Music[2].MusicNotes[76] = (MusicNote_t){440, 400};  // 19,4
  MusicHandler.Music[2].MusicNotes[77] = (MusicNote_t){494, 400};  // 21,4
  MusicHandler.Music[2].MusicNotes[78] = (MusicNote_t){587, 400};  // 24,4
  MusicHandler.Music[2].MusicNotes[79] = (MusicNote_t){659, 400};  // 26,4
  MusicHandler.Music[2].MusicNotes[80] = (MusicNote_t){587, 400};  // 24,4
  MusicHandler.Music[2].MusicNotes[81] = (MusicNote_t){523, 400};  // 22,4
  MusicHandler.Music[2].MusicNotes[82] = (MusicNote_t){587, 400};  // 24,4
  MusicHandler.Music[2].MusicNotes[83] = (MusicNote_t){494, 400};  // 21,4
  MusicHandler.Music[2].MusicNotes[84] = (MusicNote_t){494, 400};  // 21,4
  MusicHandler.Music[2].MusicNotes[85] = (MusicNote_t){440, 400};  // 19,4
  MusicHandler.Music[2].MusicNotes[86] = (MusicNote_t){440, 1200}; // 19,12拍

  // 简单节拍（beep）
  strcpy(MusicHandler.Music[3].Name, "beep");
  MusicHandler.Music[3].Length = 4;
  MusicHandler.Music[3].MusicNotes[0] = (MusicNote_t){1000, 100};
  MusicHandler.Music[3].MusicNotes[1] = (MusicNote_t){0, 50};
  MusicHandler.Music[3].MusicNotes[2] = (MusicNote_t){1000, 100};
  MusicHandler.Music[3].MusicNotes[3] = (MusicNote_t){0, 500};

  // 小星星（star）- 按参考频谱（32 音符）
  strcpy(MusicHandler.Music[4].Name, "star");
  MusicHandler.Music[4].Length = 32;
  MusicHandler.Music[4].MusicNotes[0] = (MusicNote_t){523, 400};
  MusicHandler.Music[4].MusicNotes[1] = (MusicNote_t){523, 400};
  MusicHandler.Music[4].MusicNotes[2] = (MusicNote_t){784, 400};
  MusicHandler.Music[4].MusicNotes[3] = (MusicNote_t){784, 400};
  MusicHandler.Music[4].MusicNotes[4] = (MusicNote_t){880, 400};
  MusicHandler.Music[4].MusicNotes[5] = (MusicNote_t){880, 400};
  MusicHandler.Music[4].MusicNotes[6] = (MusicNote_t){784, 400};
  MusicHandler.Music[4].MusicNotes[7] = (MusicNote_t){784, 400};
  MusicHandler.Music[4].MusicNotes[8] = (MusicNote_t){698, 400};
  MusicHandler.Music[4].MusicNotes[9] = (MusicNote_t){698, 400};
  MusicHandler.Music[4].MusicNotes[10] = (MusicNote_t){659, 400};
  MusicHandler.Music[4].MusicNotes[11] = (MusicNote_t){659, 400};
  MusicHandler.Music[4].MusicNotes[12] = (MusicNote_t){587, 400};
  MusicHandler.Music[4].MusicNotes[13] = (MusicNote_t){587, 400};
  MusicHandler.Music[4].MusicNotes[14] = (MusicNote_t){523, 400};
  MusicHandler.Music[4].MusicNotes[15] = (MusicNote_t){523, 400};
  MusicHandler.Music[4].MusicNotes[16] = (MusicNote_t){784, 400};
  MusicHandler.Music[4].MusicNotes[17] = (MusicNote_t){784, 400};
  MusicHandler.Music[4].MusicNotes[18] = (MusicNote_t){698, 400};
  MusicHandler.Music[4].MusicNotes[19] = (MusicNote_t){698, 400};
  MusicHandler.Music[4].MusicNotes[20] = (MusicNote_t){659, 400};
  MusicHandler.Music[4].MusicNotes[21] = (MusicNote_t){659, 400};
  MusicHandler.Music[4].MusicNotes[22] = (MusicNote_t){587, 400};
  MusicHandler.Music[4].MusicNotes[23] = (MusicNote_t){587, 400};
  MusicHandler.Music[4].MusicNotes[24] = (MusicNote_t){784, 400};
  MusicHandler.Music[4].MusicNotes[25] = (MusicNote_t){784, 400};
  MusicHandler.Music[4].MusicNotes[26] = (MusicNote_t){698, 400};
  MusicHandler.Music[4].MusicNotes[27] = (MusicNote_t){698, 400};
  MusicHandler.Music[4].MusicNotes[28] = (MusicNote_t){659, 400};
  MusicHandler.Music[4].MusicNotes[29] = (MusicNote_t){659, 400};
  MusicHandler.Music[4].MusicNotes[30] = (MusicNote_t){587, 400};
  MusicHandler.Music[4].MusicNotes[31] = (MusicNote_t){0, 1200};
}

void MusicInit(void)
{
  LoadDefaultSongs();
  MusicHandler.isPlay = 1; // 默认不播放，等待串口命令
  MusicId = 2;
  MusicHandler.Music[MusicId].NoteId = 0;
  MusicHandler.Music[MusicId].RemainTime = 0; // 0 表示需加载第一个音符

  // 启用空闲中断并启动 DMA 接收
  __HAL_UART_ENABLE_IT(&huart1, UART_IT_IDLE);
  HAL_UART_Receive_DMA(&huart1, uart_dma_buf, UART_DMA_BUF_LEN);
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
    if (arrVal > 0xFFFFU)
      arrVal = 0xFFFFU;
    __HAL_TIM_SET_AUTORELOAD(&htim2, arrVal);              // 修改 PWM 周期
    uint32_t ccrVal = arrVal / 2U;                         // 50% 占空比
    __HAL_TIM_SET_COMPARE(&htim2, BUZZER_CHANNEL, ccrVal); // 改占空比
  }
}

// 1ms 调用一次，负责推进音乐计时
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) // 1ms调用一次
{
  if (htim->Instance != TIM1)
    return; // 只在 TIM1 的 1ms 中断中处理

  static uint16_t led_toggle_counter = 0;
  led_toggle_counter++;

  if (led_toggle_counter >= 500) // 每0.5秒切换一次
  {
    HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
    led_toggle_counter = 0;
  }
  if (MusicHandler.isPlay)
  {
    Music_t *cur = &MusicHandler.Music[MusicId];
    // 边界保护
    if (cur->Length == 0)
      return;

    // 如果当前 NoteId 超过长度，重置并切换下一首
    if (cur->NoteId >= cur->Length)
    {
      cur->NoteId = 0;
      cur->RemainTime = cur->MusicNotes[0].duration;
      // 播放下一首
      // MusicId++;
      // if (MusicId >= MUSIC_NUM) MusicId = 0;
      // cur = &MusicHandler.Music[MusicId];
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

// 内部：处理收到的数据（len 字节）
static void Uart_ProcessBuffer(uint8_t *buf, uint16_t len)
{
  if (len == 0)
    return;
  if (len > UART_DMA_BUF_LEN)
    len = UART_DMA_BUF_LEN;
  memcpy(uart_tmp, buf, len);
  uart_tmp[len] = '\0';

  // 检查命令 —— 不依赖回车，只要接收缓冲中出现关键字即触发
  if (strstr(uart_tmp, "start") != NULL)
  {
    Music_Start();
    return;
  }
  if (strstr(uart_tmp, "stop") != NULL)
  {
    Music_Stop();
    return;
  }
  // 检查是否包含歌曲名（支持部分匹配）
  for (uint8_t i = 0; i < MUSIC_NUM; i++)
  {
    if (MusicHandler.Music[i].Length == 0)
      continue;
    if (strstr(uart_tmp, MusicHandler.Music[i].Name) != NULL)
    {
      Music_PlayById(i);
      return;
    }
  }
}

// 供 IRQ 调用：处理 UART 空闲事件（停止 DMA、处理接收长度、重新启动 DMA）
void Music_UART_IdleHandler(void)
{
  // 停止 DMA 接收以读取已接收的数据长度
  if (huart1.hdmarx == NULL)
    return; // 未配置 DMA

  // 停止 DMA通道
  HAL_DMA_Abort(huart1.hdmarx);
  uint16_t remain = (uint16_t)__HAL_DMA_GET_COUNTER(huart1.hdmarx);
  uint16_t recv_len = UART_DMA_BUF_LEN - remain;
  if (recv_len > 0)
  {
    Uart_ProcessBuffer(uart_dma_buf, recv_len);
  }
  // 重新启动 DMA 接收
  HAL_UART_Receive_DMA(&huart1, uart_dma_buf, UART_DMA_BUF_LEN);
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
  if (id >= MUSIC_NUM)
    return;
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
