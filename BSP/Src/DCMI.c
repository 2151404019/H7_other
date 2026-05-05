#include "stm32h7xx_hal.h"
#include "I2C.h"

#include "I2C.h"

DCMI_HandleTypeDef hdcmi;
DMA_HandleTypeDef dma_dcmi;

void SCCB_Init()
{
	MX_I2C1_Init();
}

void DCMI_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
	
	__HAL_RCC_DCMI_CLK_ENABLE();

	__HAL_RCC_GPIOE_CLK_ENABLE();
	__HAL_RCC_GPIOA_CLK_ENABLE();
	__HAL_RCC_GPIOC_CLK_ENABLE();
	__HAL_RCC_GPIOD_CLK_ENABLE();
	__HAL_RCC_GPIOG_CLK_ENABLE();
	__HAL_RCC_GPIOB_CLK_ENABLE();
	/**DCMI GPIO Configuration
	PE6     ------> DCMI_D7
	PA4     ------> DCMI_HSYNC
	PA6     ------> DCMI_PIXCLK
	PC6     ------> DCMI_D0
	PC7     ------> DCMI_D1
	PC8     ------> DCMI_D2
	PC11     ------> DCMI_D4
	PD3     ------> DCMI_D5
	PG9     ------> DCMI_VSYNC
	PB8     ------> DCMI_D6
	PE1     ------> DCMI_D3
	*/
	GPIO_InitStruct.Pin = GPIO_PIN_6|GPIO_PIN_1;
	GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = GPIO_AF13_DCMI;
	HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);
	
	GPIO_InitStruct.Pin = GPIO_PIN_4|GPIO_PIN_6;
	GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = GPIO_AF13_DCMI;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
	
	GPIO_InitStruct.Pin = GPIO_PIN_6|GPIO_PIN_7|GPIO_PIN_8|GPIO_PIN_11;
	GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = GPIO_AF13_DCMI;
	HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);
	
	GPIO_InitStruct.Pin = GPIO_PIN_3;
	GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = GPIO_AF13_DCMI;
	HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
	
	GPIO_InitStruct.Pin = GPIO_PIN_9;
	GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = GPIO_AF13_DCMI;
	HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);
	
	GPIO_InitStruct.Pin = GPIO_PIN_8;
	GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = GPIO_AF13_DCMI;
	HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
	
	GPIO_InitStruct.Pin = GPIO_PIN_7;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);
	
	HAL_NVIC_SetPriority(DCMI_IRQn, 5, 0);
	HAL_NVIC_EnableIRQ(DCMI_IRQn);

  hdcmi.Instance = DCMI;
	hdcmi.Init.SynchroMode = DCMI_MODE_CONTINUOUS;
  hdcmi.Init.SynchroMode = DCMI_SYNCHRO_HARDWARE;
  hdcmi.Init.PCKPolarity = DCMI_PCKPOLARITY_RISING;
  hdcmi.Init.VSPolarity = DCMI_VSPOLARITY_LOW;
  hdcmi.Init.HSPolarity = DCMI_HSPOLARITY_LOW;
  hdcmi.Init.CaptureRate = DCMI_CR_ALL_FRAME;
  hdcmi.Init.ExtendedDataMode = DCMI_EXTEND_DATA_8B;
  if (HAL_DCMI_Init(&hdcmi) != HAL_OK)
  {
  }
	
	__HAL_DCMI_DISABLE_IT(&hdcmi, DCMI_IT_LINE|DCMI_IT_VSYNC|DCMI_IT_ERR|DCMI_IT_OVR);
	__HAL_DCMI_ENABLE_IT(&hdcmi, DCMI_IT_FRAME);
	__HAL_DCMI_ENABLE(&hdcmi);
}

void DCMI_DMA_Config(uint32_t DMA_Memory0BaseAddr, uint32_t DMA_BufferSize)
{
	__HAL_RCC_DMA2_CLK_ENABLE();
	
	dma_dcmi.Instance = DMA2_Stream1;
	dma_dcmi.Init.Request = DMA_REQUEST_DCMI;
	dma_dcmi.Init.Direction = DMA_PERIPH_TO_MEMORY;
	dma_dcmi.Init.PeriphInc = DMA_PINC_DISABLE;
	dma_dcmi.Init.MemInc = DMA_MINC_ENABLE;
	dma_dcmi.Init.PeriphDataAlignment = DMA_PDATAALIGN_WORD;
	dma_dcmi.Init.MemDataAlignment = DMA_PDATAALIGN_HALFWORD;
	dma_dcmi.Init.Mode = DMA_CIRCULAR;
	dma_dcmi.Init.Priority = DMA_PRIORITY_HIGH;
	dma_dcmi.Init.FIFOMode = DMA_FIFOMODE_DISABLE;
	dma_dcmi.Init.FIFOThreshold = DMA_FIFO_THRESHOLD_FULL;
	dma_dcmi.Init.MemBurst = DMA_MBURST_SINGLE;
	dma_dcmi.Init.PeriphBurst = DMA_PBURST_SINGLE;
	
	__HAL_LINKDMA(&hdcmi, DMA_Handle, dma_dcmi);
	
	HAL_NVIC_SetPriority(DMA2_Stream1_IRQn, 5, 0);
	HAL_NVIC_EnableIRQ(DMA2_Stream1_IRQn);
	
	HAL_DMA_Init(&dma_dcmi);
	
	HAL_DCMI_Start_DMA(&hdcmi, DCMI_MODE_CONTINUOUS, (uint32_t)DMA_Memory0BaseAddr, DMA_BufferSize);
}

void CAM_PWDN(uint8_t state)
{
	HAL_GPIO_WritePin(GPIOG, GPIO_PIN_7, state);
}

/*
void DMA2_Stream1_IRQHandler(void)
{
	HAL_DMA_IRQHandler(&dma_dcmi);
}

void DCMI_IRQHandler(void)
{
	HAL_DCMI_IRQHandler(&hdcmi);
}
*/
