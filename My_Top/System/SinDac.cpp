#include "SinDac.hpp"
#include "MC_Serial.hpp"
#define WAVE_POINTS    128         // 正弦波一个周期的采样点数

static const uint16_t sineData[WAVE_POINTS] =     
{
    /* 0°~90° 上升段 (n=0~31) */
    2048, 2148, 2248, 2348, 2447, 2545, 2642, 2737,
    2831, 2923, 3013, 3100, 3185, 3267, 3346, 3423,
    3495, 3565, 3630, 3692, 3750, 3804, 3853, 3898,
    3939, 3975, 4007, 4034, 4056, 4073, 4085, 4093,
 
    /* 90°~180° 下降段 (n=32~63) */
    4095, 4093, 4085, 4073, 4056, 4034, 4007, 3975,
    3939, 3898, 3853, 3804, 3750, 3692, 3630, 3565,
    3495, 3423, 3346, 3267, 3185, 3100, 3013, 2923,
    2831, 2737, 2642, 2545, 2447, 2348, 2248, 2148,
 
    /* 180°~270° 下降段 (n=64~95) */
    2048, 1947, 1847, 1747, 1648, 1550, 1453, 1358,
    1264, 1172, 1082,  995,  910,  828,  749,  672,
     600,  530,  465,  403,  345,  291,  242,  197,
     156,  120,   88,   61,   39,   22,   10,    2,
 
    /* 270°~360° 上升段 (n=96~127) */
       0,    2,   10,   22,   39,   61,   88,  120,
     156,  197,  242,  291,  345,  403,  465,  530,
     600,  672,  749,  828,  910,  995, 1082, 1172,
    1264, 1358, 1453, 1550, 1648, 1747, 1847, 1947
};


static const uint16_t triData[WAVE_POINTS] =
{
/* 上升段 (n=0~63) */
    0,   65,  130,  195,  260,  325,  390,  455,
  520,  585,  650,  715,  780,  845,  910,  975,
 1040, 1105, 1170, 1235, 1300, 1365, 1430, 1495,
 1560, 1625, 1690, 1755, 1820, 1885, 1950, 2015,
 2080, 2145, 2210, 2275, 2340, 2405, 2470, 2535,
 2600, 2665, 2730, 2795, 2860, 2925, 2990, 3055,
 3120, 3185, 3250, 3315, 3380, 3445, 3510, 3575,
 3640, 3705, 3770, 3835, 3900, 3965, 4030, 4095,
/* 下降段 (n=64~127) */
 4095, 4030, 3965, 3900, 3835, 3770, 3705, 3640,
 3575, 3510, 3445, 3380, 3315, 3250, 3185, 3120,
 3055, 2990, 2925, 2860, 2795, 2730, 2665, 2600,
 2535, 2470, 2405, 2340, 2275, 2210, 2145, 2080,
 2015, 1950, 1885, 1820, 1755, 1690, 1625, 1560,
 1495, 1430, 1365, 1300, 1235, 1170, 1105, 1040,
  975,  910,  845,  780,  715,  650,  585,  520,
  455,  390,  325,  260,  195,  130,   65,    0
};




void SinDac_Init(uint32_t freq1, uint32_t freq2)
{   
    uint32_t sysclk = HAL_RCC_GetSysClockFreq(); // 获取系统时钟频率
    uint32_t arr_value1 = (uint32_t)((uint64_t)sysclk / ((uint64_t)freq1 * WAVE_POINTS)); //计算ARR1的值
    uint32_t arr_value2 = (uint32_t)((uint64_t)sysclk / ((uint64_t)freq2 * WAVE_POINTS)); //计算ARR2的值
    if(arr_value1 >= 65535) arr_value1 = 65535;//最低168,000,000/65535/128 = 20Hz
    else if(arr_value1 <= 1) arr_value1 = 1;//最高168,000,000/1/128 = 1,312,500Hz
    if(arr_value2 >= 65535) arr_value2 = 65535;//最低168,000,000/65535/128 = 20Hz
    else if(arr_value2 <= 1) arr_value2 = 1;//最高168,000,000/1/128 = 1,312,500Hz



    HAL_TIM_Base_Stop(DAC_OUT1_htim);
    HAL_TIM_Base_Stop(DAC_OUT2_htim);
    HAL_DAC_Stop_DMA(DAC1_hdac, DAC_CHANNEL_1);
    HAL_DAC_Stop_DMA(DAC1_hdac, DAC_CHANNEL_2);
    __HAL_TIM_SET_COUNTER(DAC_OUT1_htim, 0);// 清零计数器
    __HAL_TIM_SET_COUNTER(DAC_OUT2_htim, 0);// 清零计数器
    __HAL_TIM_SET_AUTORELOAD(DAC_OUT1_htim, arr_value1 - 1); 
    __HAL_TIM_SET_AUTORELOAD(DAC_OUT2_htim, arr_value2 - 1); 
    HAL_TIM_GenerateEvent(DAC_OUT1_htim, TIM_EVENTSOURCE_UPDATE); //立即更新ARR寄存器的值
    HAL_TIM_GenerateEvent(DAC_OUT2_htim, TIM_EVENTSOURCE_UPDATE); //立即更新ARR寄存器的值

    HAL_DAC_Start_DMA(DAC1_hdac, DAC_CHANNEL_1, (uint32_t *)sineData, WAVE_POINTS, DAC_ALIGN_12B_R);
    HAL_DAC_Start_DMA(DAC1_hdac, DAC_CHANNEL_2, (uint32_t *)triData, WAVE_POINTS, DAC_ALIGN_12B_R);
    HAL_TIM_Base_Start(DAC_OUT1_htim); // 启动定时器
    HAL_TIM_Base_Start(DAC_OUT2_htim); // 启动定时器

}





