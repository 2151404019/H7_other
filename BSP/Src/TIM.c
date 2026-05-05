#include "stm32h7xx_hal.h"

#include "lvgl.h"

#include "lpuart.h"

uint32_t volatile run_time_cnt;

TIM_HandleTypeDef htim1;

void TIM1_Init()			//1ms IT
{
	__HAL_RCC_TIM1_CLK_ENABLE();
	
	TIM_ClockConfigTypeDef sClockSourceConfig = {0};
	TIM_MasterConfigTypeDef sMasterConfig = {0};
	
	htim1.Instance = TIM1;
	htim1.Init.Prescaler = 240 - 1;
	htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
	htim1.Init.Period = 1000 - 1;
	htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
	htim1.Init.RepetitionCounter = 0;
	htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
	HAL_TIM_Base_Init(&htim1);
	
	sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
	HAL_TIM_ConfigClockSource(&htim1, &sClockSourceConfig);
	
	sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
	sMasterConfig.MasterOutputTrigger2 = TIM_TRGO2_RESET;
	sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
	HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig);
	
	HAL_NVIC_SetPriority(TIM1_UP_IRQn, 0x06, 0);
	HAL_NVIC_EnableIRQ(TIM1_UP_IRQn);
	
	HAL_TIM_Base_Start_IT(&htim1);
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	if(htim == (&htim1))
	{
		run_time_cnt++;
		lv_tick_inc(1);
	}
}

