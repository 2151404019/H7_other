#include "stm32h7xx.h"

#include "W25Qxx.h"

#include "lpuart.h"

#define QSPI_IO0_GPIO		GPIO_PIN_11
#define QSPI_IO0_PORT		GPIOD
#define QSPI_IO1_GPIO		GPIO_PIN_10
#define QSPI_IO1_PORT		GPIOC
#define QSPI_IO2_GPIO		GPIO_PIN_7
#define QSPI_IO2_PORT		GPIOF
#define QSPI_IO3_GPIO		GPIO_PIN_6
#define QSPI_IO3_PORT		GPIOF
#define QSPI_CS_GPIO		GPIO_PIN_6
#define QSPI_CS_PORT		GPIOG
#define QSPI_SCK_GPIO		GPIO_PIN_10
#define QSPI_SCK_PORT		GPIOF

QSPI_HandleTypeDef qspi;
MDMA_HandleTypeDef hmdma;

volatile uint8_t CmdCplt, RxCplt, TxCplt, StatusMatch, TimeOut;

void W25Qxx_Init()
{
	qspi.Instance = QUADSPI;
	
	if(HAL_QSPI_DeInit(&qspi) != HAL_OK)
	{
	}
	
	qspi.Init.ClockPrescaler 			= 1;
	qspi.Init.FifoThreshold 			= 32;
	qspi.Init.SampleShifting 			= QSPI_SAMPLE_SHIFTING_HALFCYCLE;
	qspi.Init.FlashSize 					= QSPI_FLASH_SIZE;
	qspi.Init.ChipSelectHighTime	= QSPI_CS_HIGH_TIME_2_CYCLE;
	qspi.Init.ClockMode						= QSPI_CLOCK_MODE_0;
	qspi.Init.FlashID 						= QSPI_FLASH_ID_1;
	qspi.Init.DualFlash 					= QSPI_DUALFLASH_DISABLE;
	
	if(HAL_QSPI_Init(&qspi) != HAL_OK)
	{
	}
	
}

void HAL_QSPI_MspInit(QSPI_HandleTypeDef *hqspi)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};
	
	PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_QSPI;
	PeriphClkInitStruct.QspiClockSelection = RCC_QSPICLKSOURCE_PLL;
	if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
	{
	}	
	else
	
	__HAL_RCC_QSPI_CLK_ENABLE();
	
	__HAL_RCC_QSPI_FORCE_RESET();
	__HAL_RCC_QSPI_RELEASE_RESET();
	
	GPIO_InitStruct.Pin 			= QSPI_IO0_GPIO;
	GPIO_InitStruct.Mode 			= GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull 			= GPIO_NOPULL;
	GPIO_InitStruct.Speed 		= GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = GPIO_AF9_QUADSPI;
	HAL_GPIO_Init(QSPI_IO0_PORT, &GPIO_InitStruct);
	
	GPIO_InitStruct.Pin 			= QSPI_IO1_GPIO;
	GPIO_InitStruct.Mode 			= GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull 			= GPIO_NOPULL;
	GPIO_InitStruct.Speed 		= GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = GPIO_AF9_QUADSPI;
	HAL_GPIO_Init(QSPI_IO1_PORT, &GPIO_InitStruct);
	
	GPIO_InitStruct.Pin 			= QSPI_IO2_GPIO;
	GPIO_InitStruct.Mode 			= GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull 			= GPIO_NOPULL;
	GPIO_InitStruct.Speed 		= GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = GPIO_AF9_QUADSPI;
	HAL_GPIO_Init(QSPI_IO2_PORT, &GPIO_InitStruct);	
	
	GPIO_InitStruct.Pin 			= QSPI_IO3_GPIO;
	GPIO_InitStruct.Mode 			= GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull 			= GPIO_NOPULL;
	GPIO_InitStruct.Speed 		= GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = GPIO_AF9_QUADSPI;
	HAL_GPIO_Init(QSPI_IO3_PORT, &GPIO_InitStruct);	
	
	GPIO_InitStruct.Pin 			= QSPI_SCK_GPIO;
	GPIO_InitStruct.Mode 			= GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull 			= GPIO_NOPULL;
	GPIO_InitStruct.Speed 		= GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = GPIO_AF9_QUADSPI;
	HAL_GPIO_Init(QSPI_SCK_PORT, &GPIO_InitStruct);	

	GPIO_InitStruct.Pin 			= QSPI_CS_GPIO;
	GPIO_InitStruct.Mode 			= GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull 			= GPIO_PULLUP;
	GPIO_InitStruct.Speed 		= GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = GPIO_AF10_QUADSPI;
	HAL_GPIO_Init(QSPI_CS_PORT, &GPIO_InitStruct);	
	
	HAL_NVIC_SetPriority(QUADSPI_IRQn, 0x10, 0);
	HAL_NVIC_EnableIRQ(QUADSPI_IRQn);
	
	__HAL_RCC_MDMA_CLK_ENABLE();
	
	hmdma.Instance 									= MDMA_Channel1;
	hmdma.Init.Request 							= MDMA_REQUEST_QUADSPI_FIFO_TH;
	hmdma.Init.TransferTriggerMode	= MDMA_BUFFER_TRANSFER;
	hmdma.Init.Priority 						= MDMA_PRIORITY_HIGH;
	hmdma.Init.Endianness 					= MDMA_LITTLE_ENDIANNESS_PRESERVE;
	hmdma.Init.SourceInc 						= MDMA_SRC_INC_BYTE;
	hmdma.Init.DestinationInc 			= MDMA_DEST_INC_DISABLE;
	hmdma.Init.SourceDataSize 			= MDMA_SRC_DATASIZE_BYTE;
	hmdma.Init.DestDataSize 				= MDMA_DEST_DATASIZE_BYTE;
	hmdma.Init.DataAlignment			 	= MDMA_DATAALIGN_PACKENABLE;
	hmdma.Init.BufferTransferLength = 128;
	hmdma.Init.SourceBurst 					= MDMA_SOURCE_BURST_SINGLE;
	hmdma.Init.DestBurst 						= MDMA_DEST_BURST_SINGLE;
	
	hmdma.Init.SourceBlockAddressOffset = 0;
	hmdma.Init.DestBlockAddressOffset = 0;
	
	__HAL_LINKDMA(hqspi, hmdma, hmdma);
	
	HAL_MDMA_DeInit(&hmdma);
	HAL_MDMA_Init(&hmdma);
	
	HAL_NVIC_SetPriority(MDMA_IRQn, 0x11, 0);
	HAL_NVIC_EnableIRQ(MDMA_IRQn);
}

void HAL_QSPI_MspDeInit(QSPI_HandleTypeDef *hqspi)
{
	HAL_GPIO_DeInit(QSPI_IO0_PORT, QSPI_IO0_GPIO);
	HAL_GPIO_DeInit(QSPI_IO1_PORT, QSPI_IO1_GPIO);
	HAL_GPIO_DeInit(QSPI_IO2_PORT, QSPI_IO2_GPIO);
	HAL_GPIO_DeInit(QSPI_IO3_PORT, QSPI_IO3_GPIO);
	HAL_GPIO_DeInit(QSPI_CS_PORT, QSPI_CS_GPIO);
	HAL_GPIO_DeInit(QSPI_SCK_PORT, QSPI_SCK_GPIO);
	
	__HAL_RCC_QSPI_FORCE_RESET();
	__HAL_RCC_QSPI_RELEASE_RESET();
	
	__HAL_RCC_QSPI_CLK_DISABLE();
}

void QSPI_WriteEnable()
{
	QSPI_CommandTypeDef sCommand = {0};
	
	sCommand.InstructionMode 			= QSPI_INSTRUCTION_1_LINE;
	sCommand.AddressSize 					= QSPI_ADDRESS_32_BITS;
	sCommand.AlternateByteMode 		= QSPI_ALTERNATE_BYTES_NONE;
	sCommand.DdrMode							= QSPI_DDR_MODE_DISABLE;
	sCommand.DdrHoldHalfCycle 		= QSPI_DDR_HHC_ANALOG_DELAY;
	sCommand.SIOOMode 						= QSPI_SIOO_INST_EVERY_CMD;
	
	sCommand.Instruction 					= WRITE_ENABLE_CMD;
	sCommand.AddressMode 					= QSPI_ADDRESS_NONE;
	sCommand.DataMode 						= QSPI_DATA_NONE;
	sCommand.DummyCycles = 0;
	
	if(HAL_QSPI_Command(&qspi, &sCommand, HAL_QSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
	{
		
	}
}

void QSPI_AutoPollingMemReady()
{
	QSPI_CommandTypeDef sCommand = {0};
	QSPI_AutoPollingTypeDef sConfig = {0};
	
	sCommand.InstructionMode			= QSPI_INSTRUCTION_1_LINE;
	sCommand.AddressSize 					= QSPI_ADDRESS_32_BITS;
	sCommand.AlternateByteMode 		= QSPI_ALTERNATE_BYTES_NONE;
	sCommand.DdrMode 							= QSPI_DDR_MODE_DISABLE;
	sCommand.DdrHoldHalfCycle 		= QSPI_DDR_HHC_ANALOG_DELAY;
	sCommand.SIOOMode 						= QSPI_SIOO_INST_EVERY_CMD;
	
	sCommand.Instruction 					= READ_STATUS_REG_CMD;
	sCommand.AddressMode 					= QSPI_ADDRESS_NONE;
	sCommand.DataMode 						= QSPI_DATA_1_LINE;
	sCommand.DummyCycles 					= 0;
	
	sConfig.Mask = 0x01;
	sConfig.Match = 0x00;
	sConfig.MatchMode = QSPI_MATCH_MODE_AND;
	sConfig.StatusBytesSize = 1;
	sConfig.Interval = 0x10;
	sConfig.AutomaticStop = QSPI_AUTOMATIC_STOP_ENABLE;
	
	if(HAL_QSPI_AutoPolling_IT(&qspi, &sCommand, &sConfig) != HAL_OK)
	{
		
	}
}

void QSPI_EraseSector(uint32_t _uiSectorAddr)
{
	QSPI_CommandTypeDef sCommand = {0};
	
	CmdCplt = 0;
	
	QSPI_WriteEnable();
	
	sCommand.InstructionMode 			= QSPI_INSTRUCTION_1_LINE;
	sCommand.AddressSize 					= QSPI_ADDRESS_24_BITS;
	sCommand.AlternateByteMode 		= QSPI_ALTERNATE_BYTES_NONE;
	sCommand.DdrMode 							= QSPI_DDR_MODE_DISABLE;
	sCommand.DdrHoldHalfCycle 		= QSPI_DDR_HHC_ANALOG_DELAY;
	sCommand.SIOOMode 						= QSPI_SIOO_INST_EVERY_CMD;
	
	sCommand.Instruction 					= SECTOR_ERASE_4KB;
	sCommand.AddressMode 					= QSPI_ADDRESS_1_LINE;
	sCommand.Address 							= _uiSectorAddr;
	sCommand.DataMode 						= QSPI_DATA_NONE;
	sCommand.DummyCycles 					= 0;
	
	if(HAL_QSPI_Command_IT(&qspi, &sCommand) != HAL_OK)
	{
		
	}
	
	while(CmdCplt == 0);
	CmdCplt = 0;
	
	StatusMatch = 0;
	QSPI_AutoPollingMemReady();
	while(StatusMatch == 0);
	StatusMatch = 0;
}

void QSPI_EraseChip()
{
	QSPI_CommandTypeDef sCommand = {0};
	
	CmdCplt = 0;
	
	QSPI_WriteEnable();
	
	sCommand.InstructionMode 			= QSPI_INSTRUCTION_1_LINE;
	sCommand.AddressSize 					= QSPI_ADDRESS_32_BITS;
	sCommand.AlternateByteMode 		= QSPI_ALTERNATE_BYTES_NONE;
	sCommand.DdrMode 							= QSPI_DDR_MODE_DISABLE;
	sCommand.DdrHoldHalfCycle 		= QSPI_DDR_HHC_ANALOG_DELAY;
	sCommand.SIOOMode 						= QSPI_SIOO_INST_EVERY_CMD;
	
	sCommand.Instruction 					= BULK_ERASE_CMD;
	sCommand.AddressMode 					= QSPI_ADDRESS_1_LINE;
	sCommand.Address 							= 0;
	sCommand.DataMode 						= QSPI_DATA_NONE;
	sCommand.DummyCycles 					= 0;
	
	if(HAL_QSPI_Command_IT(&qspi, &sCommand) != HAL_OK)
	{
		
	}
	
	while(CmdCplt == 0);
	CmdCplt = 0;
	
	StatusMatch = 0;
	QSPI_AutoPollingMemReady();
	StatusMatch = 0;
}

uint8_t QSPI_WriteBuffer(uint8_t *_pBuf, uint32_t _uiWriteAddr, uint16_t _usWriteSize)
{
	QSPI_CommandTypeDef sCommand = {0};
	
	TxCplt = 0;
	
	QSPI_WriteEnable();
	
	sCommand.InstructionMode 			= QSPI_INSTRUCTION_1_LINE;
	sCommand.AddressSize 					= QSPI_ADDRESS_24_BITS;
	sCommand.AlternateByteMode 		= QSPI_ALTERNATE_BYTES_NONE;
	sCommand.DdrMode 							= QSPI_DDR_MODE_DISABLE;
	sCommand.DdrHoldHalfCycle 		= QSPI_DDR_HHC_ANALOG_DELAY;
	sCommand.SIOOMode 						= QSPI_SIOO_INST_ONLY_FIRST_CMD;
	
	sCommand.Instruction 					= QUAD_INPUT_PAGE_PROG;
	sCommand.DummyCycles 					= 0;
	sCommand.AddressMode 					= QSPI_ADDRESS_1_LINE;
	sCommand.DataMode 						= QSPI_DATA_4_LINES;
	sCommand.NbData 							= _usWriteSize;
	sCommand.Address 							= _uiWriteAddr;
	
	if(HAL_QSPI_Command(&qspi, &sCommand, HAL_QSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
	{
		return 0;
	}
	
	if(HAL_QSPI_Transmit_DMA(&qspi, _pBuf) != HAL_OK)
	{
		return 0;
	}
	
	while(TxCplt == 0);
	TxCplt = 0;
	
	StatusMatch = 0;
	QSPI_AutoPollingMemReady();
	while(StatusMatch == 0);
	StatusMatch = 0;
	
	return 1;
}

void QSPI_ReadBuffer(uint8_t *_pBuf, uint32_t _uiReadAddr, uint32_t _uiSize)
{
	QSPI_CommandTypeDef sCommand = {0};
	
	RxCplt = 0;
	
	sCommand.InstructionMode 			= QSPI_INSTRUCTION_1_LINE;
	sCommand.AddressSize 					= QSPI_ADDRESS_24_BITS;
	sCommand.AlternateByteMode 		= QSPI_ALTERNATE_BYTES_NONE;
	sCommand.DdrMode 							= QSPI_DDR_MODE_DISABLE;
	sCommand.DdrHoldHalfCycle 		= QSPI_DDR_HHC_ANALOG_DELAY;
	sCommand.SIOOMode 						= QSPI_SIOO_INST_EVERY_CMD;
	
	sCommand.Instruction 					= QUAD_INOUT_FAST_READ;
	sCommand.DummyCycles 					= 6;
	sCommand.AddressMode 					= QSPI_ADDRESS_4_LINES;
	sCommand.DataMode 						= QSPI_DATA_4_LINES;
	sCommand.NbData 							= _uiSize;
	sCommand.Address 							= _uiReadAddr;
	
	if(HAL_QSPI_Command(&qspi, &sCommand, HAL_QSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
	{
		
	}
	
	if(HAL_QSPI_Receive_DMA(&qspi, _pBuf) != HAL_OK)
	{
		
	}
	
	while(RxCplt == 0);
	RxCplt = 0;
}

void QSPI_MemoryMapped()
{
	QSPI_CommandTypeDef sCommand = {0};
	QSPI_MemoryMappedTypeDef s_mem_mapped_cfg = {0};
	
	sCommand.InstructionMode 			= QSPI_INSTRUCTION_1_LINE;
	sCommand.AddressSize 					= QSPI_ADDRESS_24_BITS;
	sCommand.AlternateByteMode 		= QSPI_ALTERNATE_BYTES_NONE;
	sCommand.DdrMode 							= QSPI_DDR_MODE_DISABLE;
	sCommand.DdrHoldHalfCycle 		= QSPI_DDR_HHC_ANALOG_DELAY;
	sCommand.SIOOMode 						= QSPI_SIOO_INST_EVERY_CMD;
	
	sCommand.Instruction 					= QUAD_INOUT_FAST_READ;
	sCommand.AddressMode 					= QSPI_ADDRESS_4_LINES;
	sCommand.DataMode 						= QSPI_DATA_4_LINES;	
	sCommand.DummyCycles 					= 6;
	
	s_mem_mapped_cfg.TimeOutActivation = QSPI_TIMEOUT_COUNTER_DISABLE;
	s_mem_mapped_cfg.TimeOutPeriod = 0;
	
	if(HAL_QSPI_MemoryMapped(&qspi, &sCommand, &s_mem_mapped_cfg) != HAL_OK)
	{
		
	}
}

uint32_t W25Qxx_ReadID()
{
	uint32_t ID;
	uint8_t buf[3];
	
	QSPI_CommandTypeDef sCommand = {0};
	
	sCommand.InstructionMode 			= QSPI_INSTRUCTION_1_LINE;
	sCommand.AddressSize 					= QSPI_ADDRESS_32_BITS;
	sCommand.AlternateByteMode 		= QSPI_ALTERNATE_BYTES_NONE;
	sCommand.DdrMode 							= QSPI_DDR_MODE_DISABLE;
	sCommand.DdrHoldHalfCycle 		= QSPI_DDR_HHC_ANALOG_DELAY;
	sCommand.SIOOMode 						= QSPI_SIOO_INST_EVERY_CMD;
	
	sCommand.Instruction 					= READ_ID_CMD2;
	sCommand.AddressMode 					= QSPI_ADDRESS_NONE;
	sCommand.DataMode 						= QSPI_DATA_1_LINE;	
	sCommand.DummyCycles 					= 0;
	sCommand.NbData 							= 3;
	
	if(HAL_QSPI_Command(&qspi, &sCommand, HAL_QSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
	{
		return 0xffff0000;
	}
	
	if(HAL_QSPI_Receive(&qspi, buf, HAL_QSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
	{
		return 0x0000ffff;
	}
	
	ID = (buf[0] << 16) | (buf[1] << 8) | buf[2];
	
	return ID;
}

uint8_t W25Qxx_ReadReg(uint8_t sta)
{
	uint8_t status;
	uint8_t buf[1];
	
	QSPI_CommandTypeDef sCommand = {0};
	
	sCommand.InstructionMode 			= QSPI_INSTRUCTION_1_LINE;
	sCommand.AddressSize 					= QSPI_ADDRESS_32_BITS;
	sCommand.AlternateByteMode 		= QSPI_ALTERNATE_BYTES_NONE;
	sCommand.DdrMode 							= QSPI_DDR_MODE_DISABLE;
	sCommand.DdrHoldHalfCycle 		= QSPI_DDR_HHC_ANALOG_DELAY;
	sCommand.SIOOMode 						= QSPI_SIOO_INST_EVERY_CMD;
	
	sCommand.Instruction 					= sta;
	sCommand.AddressMode 					= QSPI_ADDRESS_NONE;
	sCommand.DataMode 						= QSPI_DATA_1_LINE;	
	sCommand.DummyCycles 					= 0;
	sCommand.NbData 							= 3;
	
	if(HAL_QSPI_Command(&qspi, &sCommand, HAL_QSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
	{
		
	}
	
	if(HAL_QSPI_Receive(&qspi, buf, HAL_QSPI_TIMEOUT_DEFAULT_VALUE) != HAL_OK)
	{
		
	}
	
	status = buf[0];
	
	return status;
}

void HAL_QSPI_CmdCpltCallback(QSPI_HandleTypeDef *hqspi)
{
	CmdCplt++;
}

void HAL_QSPI_RxCpltCallback(QSPI_HandleTypeDef *hqspi)
{
	RxCplt++;
}

void HAL_QSPI_TxCpltCallback(QSPI_HandleTypeDef *hqspi)
{
	TxCplt++;
}

void HAL_QSPI_StatusMatchdCpltCallback(QSPI_HandleTypeDef *hqspi)
{
	StatusMatch++;
}

void QUADSPI_IRQHandler(void)
{
	HAL_QSPI_IRQHandler(&qspi);
}

//void MDMA_IRQHandler(void)
//{
//	HAL_MDMA_IRQHandler(qspi.hmdma);
//}