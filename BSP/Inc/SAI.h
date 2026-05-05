#ifndef SAI_H
#define SAI_H

#include "stm32h7xx_hal.h"

extern DMA_HandleTypeDef h_txdma;

void SAI_Tx_Config(const uint16_t _usStandard, const uint16_t _usWordLen, const uint32_t _usAudioFreq);
void SAI_Tx_DMA_Init(uint32_t buffer0, uint32_t buffer1, const uint32_t num);
void SAI_Play_Stop();
void SAI_Play_Start();
void SAI_Play_Pause();
void SAI_Play_Resume();
void SAI_TX_DMA_STREAM_IRQFUN(void);

#if 1
void SAI_Rx_Config(const uint16_t _usStandard, const uint16_t _usWordLen, const uint32_t _usAudioFreq);
void SAI_Rx_DMA_Init(uint32_t buffer0, uint32_t buffer1, const uint32_t num);
void SAI_Rec_Start();
void SAI_Rec_Stop();
void SAI_Rx_DMA_Init(uint32_t buffer0, uint32_t buffer1, const uint32_t num);
void SAI_RX_DMA_STREAM_IRQFUN(void);
#endif

void SAI_Tx_DMA_DeInit();
void SAI_BSP_Init(uint32_t AudioFreq);
uint8_t Audio_OUT_Play(uint8_t* pData, uint32_t NbrOfBytes);
uint8_t Audio_OUT_Pause();
uint8_t Audio_OUT_Resume();
uint8_t Audio_OUT_Stop();

#endif