#include "stm32h7xx_hal.h"

#include "string.h"
#include "stdlib.h"
#include "stdio.h"
#include "stdarg.h"

UART_HandleTypeDef hlpuart1;

void MX_LPUART1_UART_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	
	RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};

	PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_LPUART1;
	PeriphClkInitStruct.Lpuart1ClockSelection = RCC_LPUART1CLKSOURCE_CSI;
	if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
	{
	}	
	
	__HAL_RCC_LPUART1_CLK_ENABLE();
	
	__HAL_RCC_GPIOA_CLK_ENABLE();
	/**LPUART1 GPIO Configuration
	PA9     ------> LPUART1_TX
	PA10     ------> LPUART1_RX
	*/
	GPIO_InitStruct.Pin = GPIO_PIN_9|GPIO_PIN_10;
	GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	GPIO_InitStruct.Alternate = GPIO_AF3_LPUART;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
	
  hlpuart1.Instance = LPUART1;
  hlpuart1.Init.BaudRate = 115200;
  hlpuart1.Init.WordLength = UART_WORDLENGTH_8B;
  hlpuart1.Init.StopBits = UART_STOPBITS_1;
  hlpuart1.Init.Parity = UART_PARITY_NONE;
  hlpuart1.Init.Mode = UART_MODE_TX_RX;
  hlpuart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  hlpuart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  hlpuart1.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  hlpuart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  hlpuart1.FifoMode = UART_FIFOMODE_DISABLE;
  if (HAL_UART_Init(&hlpuart1) != HAL_OK)
  {

  }
  if (HAL_UARTEx_SetTxFifoThreshold(&hlpuart1, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {

  }
  if (HAL_UARTEx_SetRxFifoThreshold(&hlpuart1, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {

  }
  if (HAL_UARTEx_DisableFifoMode(&hlpuart1) != HAL_OK)
  {

  }
  /* USER CODE BEGIN LPUART1_Init 2 */

  /* USER CODE END LPUART1_Init 2 */

}

void lpuart_Send(uint8_t data)
{
	HAL_UART_Transmit(&hlpuart1, &data, 1, 0xff);
}

void lpuart_SendString(char* str)
{
	HAL_UART_Transmit(&hlpuart1, (uint8_t *)str, strlen(str), 0xff);
}

void myprintf(char *str, ...)
{
	va_list pArgs;
	char p[100];
	
	va_start(pArgs, str);
	vsprintf(p, str, pArgs);
	va_end(pArgs);
	
	lpuart_SendString(p);
}