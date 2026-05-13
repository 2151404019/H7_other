#include "stm32h7xx_hal.h"

#include "FreeRTOS.h"
#include "task.h"
#include "event_groups.h"
#include "timers.h"

#include "lpuart.h"
//#include "Recorder.h"
//#include "mp3Player.h"

SAI_HandleTypeDef hsai_BlockA1;
SAI_HandleTypeDef hsai_BlockB1;

DMA_HandleTypeDef h_txdma;
DMA_HandleTypeDef h_rxdma;

extern EventGroupHandle_t Event_Music;

void SAI_Tx_Config(const uint16_t _usStandard, const uint16_t _usWordLen, const uint32_t _usAudioFreq)
{
	GPIO_InitTypeDef GPIO_InitStruct;
	
	__HAL_RCC_SAI1_CLK_ENABLE();
	
	GPIO_InitStruct.Pin = GPIO_PIN_2|GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5;
	GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = GPIO_AF6_SAI1;
	HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);
	
	GPIO_InitStruct.Pin = GPIO_PIN_2;
	GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = GPIO_AF6_SAI1;
	HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  hsai_BlockA1.Instance = SAI1_Block_A;
  hsai_BlockA1.Init.AudioMode = SAI_MODEMASTER_TX;
  hsai_BlockA1.Init.Synchro = SAI_ASYNCHRONOUS;
  hsai_BlockA1.Init.OutputDrive = SAI_OUTPUTDRIVE_ENABLE;
  hsai_BlockA1.Init.NoDivider = SAI_MASTERDIVIDER_ENABLE;
  hsai_BlockA1.Init.FIFOThreshold = SAI_FIFOTHRESHOLD_1QF;
  hsai_BlockA1.Init.MonoStereoMode = SAI_STEREOMODE;
  hsai_BlockA1.Init.AudioFrequency = _usAudioFreq;
//	hsai_BlockA1.Init.Protocol = SAI_FREE_PROTOCOL;
//	hsai_BlockA1.Init.DataSize = SAI_DATASIZE_16;
//	hsai_BlockA1.Init.FirstBit = SAI_FIRSTBIT_MSB;
//	hsai_BlockA1.Init.ClockStrobing = SAI_CLOCKSTROBING_RISINGEDGE;
//  hsai_BlockA1.Init.SynchroExt = SAI_SYNCEXT_DISABLE;
//  hsai_BlockA1.Init.CompandingMode = SAI_NOCOMPANDING;
//  hsai_BlockA1.Init.TriState = SAI_OUTPUT_NOTRELEASED;
  if (HAL_SAI_InitProtocol(&hsai_BlockA1, SAI_I2S_STANDARD, _usWordLen, 2) != HAL_OK)
  {
  }

//	hsai_BlockA1.FrameInit.FrameLength = 32;
//	hsai_BlockA1.FrameInit.ActiveFrameLength = 16;
//	hsai_BlockA1.FrameInit.FSDefinition = SAI_FS_CHANNEL_IDENTIFICATION;
//	hsai_BlockA1.FrameInit.FSPolarity = SAI_FS_ACTIVE_LOW;
//	hsai_BlockA1.FrameInit.FSOffset = SAI_FS_BEFOREFIRSTBIT;

//	hsai_BlockA1.SlotInit.FirstBitOffset = 0;
//	hsai_BlockA1.SlotInit.SlotSize = SAI_SLOTSIZE_16B;
//	hsai_BlockA1.SlotInit.SlotNumber = 2;
//	hsai_BlockA1.SlotInit. SlotActive = SAI_SLOTACTIVE_0 | SAI_SLOTACTIVE_1;
//	
//	HAL_SAI_Init(&hsai_BlockA1);
//	
//	SAI1_Block_A->CR1 = 1<<17;
//	__HAL_SAI_ENABLE(&hsai_BlockA1);
}

void SAI_Rx_Config(const uint16_t _usStandard, const uint16_t _usWordLen, const uint32_t _usAudioFreq)
{
	hsai_BlockB1.Instance = SAI1_Block_B;
	
	hsai_BlockB1.Init.AudioMode = SAI_MODESLAVE_RX;
	hsai_BlockB1.Init.Synchro = SAI_SYNCHRONOUS;
	hsai_BlockB1.Init.OutputDrive = SAI_OUTPUTDRIVE_ENABLE;
	hsai_BlockB1.Init.NoDivider = SAI_MASTERDIVIDER_ENABLE;
	hsai_BlockB1.Init.FIFOThreshold = SAI_FIFOTHRESHOLD_1QF;
	hsai_BlockB1.Init.MonoStereoMode = SAI_STEREOMODE;
	hsai_BlockB1.Init.AudioFrequency = _usAudioFreq;
	
	hsai_BlockB1.Init.Protocol = SAI_FREE_PROTOCOL;
	hsai_BlockB1.Init.DataSize = SAI_DATASIZE_16;
	hsai_BlockB1.Init.FirstBit = SAI_FIRSTBIT_MSB;
	hsai_BlockB1.Init.ClockStrobing = SAI_CLOCKSTROBING_FALLINGEDGE;
	
	hsai_BlockB1.FrameInit.FrameLength = 32;
	hsai_BlockB1.FrameInit.ActiveFrameLength = 16;
	hsai_BlockB1.FrameInit.FSDefinition = SAI_FS_CHANNEL_IDENTIFICATION;
	hsai_BlockB1.FrameInit.FSPolarity = SAI_FS_ACTIVE_LOW;
	hsai_BlockB1.FrameInit.FSOffset = SAI_FS_BEFOREFIRSTBIT;
	
	hsai_BlockB1.SlotInit.FirstBitOffset = 0;
	hsai_BlockB1.SlotInit.SlotSize = SAI_SLOTSIZE_16B;
	hsai_BlockB1.SlotInit.SlotNumber = 2;
	hsai_BlockB1.SlotInit.SlotActive = SAI_SLOTACTIVE_0|SAI_SLOTACTIVE_1;
	
	HAL_SAI_Init(&hsai_BlockB1);
	SAI1_Block_B->CR1|= 1<<17;
	__HAL_SAI_ENABLE(&hsai_BlockB1);
}

void SAI_Tx_DMA_Init(uint32_t buffer0, uint32_t buffer1, const uint32_t num)
{
	__HAL_RCC_DMA1_CLK_ENABLE();
	
	h_txdma.Instance = DMA1_Stream2;
	h_txdma.Init.Request = DMA_REQUEST_SAI1_A;
	h_txdma.Init.Direction = DMA_MEMORY_TO_PERIPH;
	h_txdma.Init.PeriphInc = DMA_PINC_DISABLE;
	h_txdma.Init.MemInc = DMA_MINC_ENABLE;
	h_txdma.Init.Mode = DMA_CIRCULAR;
	h_txdma.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;
	h_txdma.Init.MemDataAlignment = DMA_MDATAALIGN_HALFWORD;
	h_txdma.Init.FIFOMode = DMA_FIFOMODE_DISABLE;
	h_txdma.Init.Priority = DMA_PRIORITY_HIGH;
	h_txdma.Init.MemBurst = DMA_MBURST_SINGLE;
	h_txdma.Init.PeriphBurst = DMA_PBURST_SINGLE;
	
	__HAL_LINKDMA(&hsai_BlockA1,hdmatx, h_txdma);
	HAL_DMA_Init(&h_txdma);
	
	__HAL_DMA_ENABLE_IT(&h_txdma, DMA_IT_TC);
	HAL_DMAEx_MultiBufferStart(&h_txdma, (uint32_t)buffer0, (uint32_t)&SAI1_Block_A->DR, (uint32_t)buffer1, num);

	HAL_NVIC_SetPriority(DMA1_Stream2_IRQn, 5, 0);
	HAL_NVIC_EnableIRQ(DMA1_Stream2_IRQn);
}

void SAI_Tx_DMA_DeInit()
{
	GPIO_InitTypeDef GPIO_InitStruct; 
	
	HAL_NVIC_DisableIRQ(DMA1_Stream2_IRQn);
	
	HAL_DMA_DeInit(&h_txdma);
	
	__HAL_SAI_DISABLE(&hsai_BlockA1);
}

void SAI_Rx_DMA_Init(uint32_t buffer0, uint32_t buffer1, const uint32_t num)
{
  __HAL_RCC_DMA1_CLK_ENABLE();
  
  h_rxdma.Instance = DMA1_Stream3;
  h_rxdma.Init.Request = DMA_REQUEST_SAI1_B;
  h_rxdma.Init.Direction = DMA_PERIPH_TO_MEMORY;
  h_rxdma.Init.PeriphInc = DMA_PINC_DISABLE;
  h_rxdma.Init.MemInc = DMA_MINC_ENABLE;
  h_rxdma.Init.Mode = DMA_CIRCULAR;
  h_rxdma.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;
  h_rxdma.Init.MemDataAlignment = DMA_MDATAALIGN_HALFWORD ;
  h_rxdma.Init.FIFOMode = DMA_FIFOMODE_DISABLE ;
  h_rxdma.Init.Priority = DMA_PRIORITY_HIGH;
  h_rxdma.Init.MemBurst=DMA_MBURST_SINGLE;             //存储器单次突发传输
  h_rxdma.Init.PeriphBurst=DMA_PBURST_SINGLE;          //外设突发单次传输 
  
  __HAL_LINKDMA(&hsai_BlockA1,hdmarx,h_rxdma);        //将DMA与SAI联系起来
  HAL_DMA_Init(&h_rxdma);	                            //初始化DMA
  
  __HAL_DMA_ENABLE_IT(&h_rxdma,DMA_IT_TC);
  HAL_DMAEx_MultiBufferStart(&h_rxdma,(uint32_t)&SAI1_Block_B->DR,(uint32_t)buffer0,(uint32_t)buffer1,num);//开启双缓冲
  
  HAL_NVIC_SetPriority(DMA1_Stream3_IRQn,5,0);                    //DMA中断优先级
  HAL_NVIC_EnableIRQ(DMA1_Stream3_IRQn);
}

void SAI_BSP_Init(uint32_t AudioFreq)
{
	GPIO_InitTypeDef GPIO_InitStruct;
	
	__HAL_RCC_SAI1_CLK_ENABLE();
	
	GPIO_InitStruct.Pin = GPIO_PIN_2|GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5;
	GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = GPIO_AF6_SAI1;
	HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);
	
	GPIO_InitStruct.Pin = GPIO_PIN_2;
	GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = GPIO_AF6_SAI1;
	HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

	__HAL_SAI_DISABLE(&hsai_BlockA1);
	
	hsai_BlockA1.Instance = SAI1_Block_A;
	hsai_BlockA1.Init.MonoStereoMode       = SAI_STEREOMODE;
	if(AudioFreq)
	{
		
	}
//	myprintf("The AudioFreq id %x\r\n", AudioFreq);
  hsai_BlockA1.Init.AudioFrequency       = SAI_AUDIO_FREQUENCY_48K;
  hsai_BlockA1.Init.AudioMode            = SAI_MODEMASTER_TX;
  hsai_BlockA1.Init.NoDivider            = SAI_MASTERDIVIDER_ENABLE;
  hsai_BlockA1.Init.Protocol             = SAI_FREE_PROTOCOL;
  hsai_BlockA1.Init.DataSize             = SAI_DATASIZE_16;
  hsai_BlockA1.Init.FirstBit             = SAI_FIRSTBIT_MSB;
  hsai_BlockA1.Init.ClockStrobing        = SAI_CLOCKSTROBING_RISINGEDGE;
  hsai_BlockA1.Init.Synchro              = SAI_ASYNCHRONOUS;
  hsai_BlockA1.Init.OutputDrive          = SAI_OUTPUTDRIVE_ENABLE;
  hsai_BlockA1.Init.FIFOThreshold        = SAI_FIFOTHRESHOLD_1QF;
  hsai_BlockA1.Init.SynchroExt           = SAI_SYNCEXT_DISABLE;
  hsai_BlockA1.Init.CompandingMode       = SAI_NOCOMPANDING;
  hsai_BlockA1.Init.TriState             = SAI_OUTPUT_NOTRELEASED;
  hsai_BlockA1.Init.Mckdiv               = 0;
  hsai_BlockA1.Init.MckOverSampling      = SAI_MCK_OVERSAMPLING_DISABLE;
  hsai_BlockA1.Init.MckOutput            = SAI_MCK_OUTPUT_DISABLE;
  hsai_BlockA1.Init.PdmInit.Activation   = DISABLE;
  hsai_BlockA1.Init.PdmInit.ClockEnable  = 0;
  hsai_BlockA1.Init.PdmInit.MicPairsNbr  = 0;

  /* Configure SAI_Block_x Frame */
  hsai_BlockA1.FrameInit.FrameLength       = 128;
  hsai_BlockA1.FrameInit.ActiveFrameLength = 64;
  hsai_BlockA1.FrameInit.FSDefinition      = SAI_FS_CHANNEL_IDENTIFICATION;
  hsai_BlockA1.FrameInit.FSPolarity        = SAI_FS_ACTIVE_LOW;
  hsai_BlockA1.FrameInit.FSOffset          = SAI_FS_BEFOREFIRSTBIT;

  /* Configure SAI Block_x Slot */
  hsai_BlockA1.SlotInit.FirstBitOffset     = 0;
  hsai_BlockA1.SlotInit.SlotSize           = SAI_SLOTSIZE_DATASIZE;
  hsai_BlockA1.SlotInit.SlotNumber         = 4;
  hsai_BlockA1.SlotInit.SlotActive         = SAI_SLOTACTIVE_0 | SAI_SLOTACTIVE_1 | SAI_SLOTACTIVE_2 | SAI_SLOTACTIVE_3;
	
	__HAL_RCC_DMA2_CLK_ENABLE();
	
	h_txdma.Instance = DMA2_Stream1;
	h_txdma.Init.Request = DMA_REQUEST_SAI1_A;
	h_txdma.Init.Direction = DMA_MEMORY_TO_PERIPH;
	h_txdma.Init.PeriphInc = DMA_PINC_DISABLE;
	h_txdma.Init.MemInc = DMA_MINC_ENABLE;
	h_txdma.Init.Mode = DMA_CIRCULAR;
	h_txdma.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;
	h_txdma.Init.MemDataAlignment = DMA_MDATAALIGN_HALFWORD;
	h_txdma.Init.FIFOMode = DMA_FIFOMODE_ENABLE;
	h_txdma.Init.FIFOThreshold = DMA_FIFO_THRESHOLD_FULL;
	h_txdma.Init.Priority = DMA_PRIORITY_HIGH;
	h_txdma.Init.MemBurst = DMA_MBURST_SINGLE;
	h_txdma.Init.PeriphBurst = DMA_PBURST_SINGLE;
	
	__HAL_LINKDMA(&hsai_BlockA1,hdmatx, h_txdma);
	
	HAL_DMA_DeInit(&h_txdma);
	HAL_DMA_Init(&h_txdma);
	
	HAL_NVIC_SetPriority(DMA2_Stream1_IRQn, 5, 0);
	HAL_NVIC_EnableIRQ(DMA2_Stream1_IRQn);
	
	if(HAL_SAI_Init(&hsai_BlockA1) != HAL_OK)
  {
  }

  __HAL_SAI_ENABLE(&hsai_BlockA1);
}

void SAI_Play_Stop()
{
	__HAL_SAI_DISABLE(&hsai_BlockA1);
	__HAL_DMA_DISABLE(&h_txdma);
}

void SAI_Play_Start()
{
	SAI1_Block_A->CR1 |= 1<<17;
	__HAL_SAI_ENABLE(&hsai_BlockA1);
	__HAL_DMA_ENABLE(&h_txdma);
}

void SAI_Play_Pause()
{
	SAI_Play_Stop();
}

void SAI_Play_Resume()
{
	SAI_Play_Start();
}

void SAI_Rec_Start()
{
	__HAL_DMA_ENABLE(&h_rxdma);
}

void SAI_Rec_Stop()
{
	__HAL_DMA_DISABLE(&h_rxdma);
}

uint8_t Audio_OUT_Play(uint8_t* pData, uint32_t NbrOfBytes)
{
	uint8_t ret = 1;
	
	if((NbrOfBytes/ 2) > 0xFFFFU)
	{
		ret =  0;
	}
	
	if(HAL_SAI_Transmit_DMA(&hsai_BlockA1, pData, (uint16_t)(NbrOfBytes/ 2)) != HAL_OK)
	{
		ret = 0;
	}
	
	return ret;
}

uint8_t Audio_OUT_Pause()
{
	uint8_t ret = 1;
	
	if(HAL_SAI_DMAPause(&hsai_BlockA1) != HAL_OK)
	{
		ret = 0;
	}
	
	return ret;
}

uint8_t Audio_OUT_Resume()
{
	uint8_t ret = 1;
	
	if(HAL_SAI_DMAResume(&hsai_BlockA1) != HAL_OK)
	{
		ret = 0;
	}
	
	return ret;
}

uint8_t Audio_OUT_Stop()
{
	uint8_t ret = 1;
	
	if(HAL_SAI_DMAStop(&hsai_BlockA1) != HAL_OK)
	{
		ret = 0;
	}
	
	return ret;
}

void SAI_DMAConvCplt(DMA_HandleTypeDef *hdma)
{
//	MusicPlayer_SAI_DMA_TX_Callback();
	BaseType_t xbits, xHigherPriorityTaskWoken;
	
	xHigherPriorityTaskWoken = pdFAIL;
	
	if(DMA1_Stream2->CR & (1<<19))
	{
		xbits = xEventGroupSetBitsFromISR(Event_Music,
//											MusicTaskAudioFillBuffer1_9);
												0x200,
												&xHigherPriorityTaskWoken);
	}
	else
	{
		xbits = xEventGroupSetBitsFromISR(Event_Music,
//											MusicTaskAudioFillBuffer0_10);
												0x400,
												&xHigherPriorityTaskWoken);
	}
	if(xbits != pdFAIL)
	{
		portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
	}
}

void SAIB_DMAConvCplt(DMA_HandleTypeDef *hdma)
{
//	MusicPlayer_SAI_DMA_RX_Callback();
}

/**
	* @brief  SPIx_TX_DMA_STREAM中断服务函数
	* @param  无
	* @retval 无
	*/
void SAI_TX_DMA_STREAM_IRQFUN(void)
{  
	//执行回调函数,读取数据等操作在这里面处理	
	h_txdma.XferCpltCallback = SAI_DMAConvCplt;
	h_txdma.XferM1CpltCallback = SAI_DMAConvCplt;
	HAL_DMA_IRQHandler(&h_txdma);   	
	
} 
void SAI_RX_DMA_STREAM_IRQFUN(void)
{  
	//执行回调函数,读取数据等操作在这里面处理	
	h_rxdma.XferCpltCallback = SAIB_DMAConvCplt;
	h_rxdma.XferM1CpltCallback = SAIB_DMAConvCplt;
	HAL_DMA_IRQHandler(&h_rxdma);   	
	
} 

void DMA2_Stream1_IRQHandler()
{
	HAL_DMA_IRQHandler(&h_txdma);
}