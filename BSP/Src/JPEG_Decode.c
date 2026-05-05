#include "stm32h7xx.h"
#include "lpuart.h"

#define LONG_SIDE					480
#define	SHORT_SIDE				320

#define CHUNK_SIZE_IN			((uint32_t)(64 * 1024))		 	/* 输入数据大小，单位字节 */
#define CHUNK_SIZE_OUT		((uint32_t)(64 * 1024))			/* 输出数据大小，单位字节 */

volatile uint32_t Jpeg_HWDecodingEnd = 0;			/* 解码完成标志，0表示开始解码，1表示解码完成 */
JPEG_HandleTypeDef 		JPEG_Handle;
JPEG_ConfTypeDef			JPEG_Info;

uint32_t FrameBufferAddress;			/* JPEG解码后数据地址 */
uint32_t JPEGSourceAddress;				/* JPEG数据源地址 */
uint32_t Input_frameSize;					/* JPEG源数据大小 */
uint32_t Input_frameIndex;				/* JPEG解码过程中，已经解码的数据大小 */

void HAL_JPEG_MspInit(JPEG_HandleTypeDef *hjpeg)
{
	static MDMA_HandleTypeDef hmdmaIn;
	static MDMA_HandleTypeDef hmdmaOut;
	
	__HAL_RCC_JPEG_CLK_ENABLE();
	
	__HAL_RCC_MDMA_CLK_ENABLE();
	
	HAL_NVIC_SetPriority(JPEG_IRQn, 0x10, 0x00);
	HAL_NVIC_EnableIRQ(JPEG_IRQn);
	
	hmdmaIn.Instance 											= MDMA_Channel7;
	hmdmaIn.Init.Priority 								= MDMA_PRIORITY_HIGH;
	hmdmaIn.Init.Endianness 							= MDMA_LITTLE_ENDIANNESS_PRESERVE;
	hmdmaIn.Init.SourceInc 								= MDMA_SRC_INC_BYTE;
	hmdmaIn.Init.DestinationInc 					= MDMA_DEST_INC_DISABLE;
	hmdmaIn.Init.SourceDataSize 					= MDMA_SRC_DATASIZE_BYTE;
	hmdmaIn.Init.DestDataSize 						= MDMA_DEST_DATASIZE_WORD;
	hmdmaIn.Init.DataAlignment 						= MDMA_DATAALIGN_PACKENABLE;
	hmdmaIn.Init.SourceBurst					 		= MDMA_SOURCE_BURST_32BEATS;
	hmdmaIn.Init.DestBurst 								= MDMA_DEST_BURST_16BEATS;
	hmdmaIn.Init.SourceBlockAddressOffset = 0;
	hmdmaIn.Init.DestBlockAddressOffset 	= 0;
	hmdmaIn.Init.Request 									= MDMA_REQUEST_JPEG_INFIFO_TH;
	hmdmaIn.Init.TransferTriggerMode 			= MDMA_BUFFER_TRANSFER;
	hmdmaIn.Init.BufferTransferLength 		= 32;
	
	__HAL_LINKDMA(hjpeg, hdmain, hmdmaIn);
	
	HAL_MDMA_DeInit(&hmdmaIn);
	HAL_MDMA_Init(&hmdmaIn);
	
	hmdmaOut.Instance							         = MDMA_Channel6;
	hmdmaOut.Init.Priority 								 = MDMA_PRIORITY_HIGH;
	hmdmaOut.Init.Endianness 							 = MDMA_LITTLE_ENDIANNESS_PRESERVE;
	hmdmaOut.Init.SourceInc 							 = MDMA_SRC_INC_DISABLE;
	hmdmaOut.Init.DestinationInc 					 = MDMA_DEST_INC_BYTE;
	hmdmaOut.Init.SourceDataSize 					 = MDMA_SRC_DATASIZE_WORD;
	hmdmaOut.Init.DestDataSize 						 = MDMA_DEST_DATASIZE_BYTE;
	hmdmaOut.Init.DataAlignment 					 = MDMA_DATAALIGN_PACKENABLE;
	hmdmaOut.Init.SourceBurst					 	   = MDMA_SOURCE_BURST_32BEATS;
	hmdmaOut.Init.DestBurst 							 = MDMA_DEST_BURST_32BEATS;
	hmdmaOut.Init.SourceBlockAddressOffset = 0;
	hmdmaOut.Init.DestBlockAddressOffset   = 0;
	hmdmaOut.Init.Request									 = MDMA_REQUEST_JPEG_INFIFO_TH;
	hmdmaOut.Init.TransferTriggerMode			 = MDMA_BUFFER_TRANSFER;
	hmdmaOut.Init.BufferTransferLength 		 = 32;	
	
	HAL_MDMA_DeInit(&hmdmaOut);
	HAL_MDMA_Init(&hmdmaOut);
	
	__HAL_LINKDMA(hjpeg, hdmaout, hmdmaOut);
	
	HAL_NVIC_SetPriority(MDMA_IRQn, 0x11, 0x00);
	HAL_NVIC_EnableIRQ(MDMA_IRQn);
}

void HAL_JPEG_MspDeInit(JPEG_HandleTypeDef *hjpeg)
{
	HAL_NVIC_DisableIRQ(MDMA_IRQn);
	
	HAL_MDMA_DeInit(hjpeg->hdmain);
	HAL_MDMA_DeInit(hjpeg->hdmaout);
}

uint32_t JPEG_Decode_DMA(JPEG_HandleTypeDef *hjpeg, uint32_t FrameSourceAddress, uint32_t FrameSize, uint32_t DestAddress)
{
	JPEGSourceAddress = FrameSourceAddress;
	FrameBufferAddress = DestAddress;
	Input_frameIndex = 0;
	Input_frameSize = FrameSize;
	
	Jpeg_HWDecodingEnd = 0;
	
	uint8_t a = HAL_JPEG_Decode_DMA(hjpeg, (uint8_t *)JPEGSourceAddress, CHUNK_SIZE_IN, (uint8_t *)FrameBufferAddress, CHUNK_SIZE_OUT);
	myprintf("return %d\r\n", a);
	
	return HAL_OK;
}

void HAL_JPEG_InfoReadyCallback(JPEG_HandleTypeDef *hjpeg, JPEG_ConfTypeDef *pInfo)
{
	
}

void HAL_JPEG_GetDataCallback(JPEG_HandleTypeDef *hjpeg, uint32_t NbDecodedData)
{
	uint32_t inDataLength;
	
	Input_frameIndex += NbDecodedData;
	
	if(Input_frameIndex < Input_frameSize)
	{
		JPEGSourceAddress = JPEGSourceAddress + NbDecodedData;
		
		if((Input_frameSize - Input_frameIndex) >= CHUNK_SIZE_IN)
		{
			inDataLength = CHUNK_SIZE_IN;
		}
		else
		{
			inDataLength = Input_frameSize - Input_frameIndex;
		}
	}
	else
	{
		inDataLength = 0;
	}
	
	HAL_JPEG_ConfigInputBuffer(hjpeg, (uint8_t *)JPEGSourceAddress, inDataLength);
}

void HAL_JPEG_DataReadyCallback(JPEG_HandleTypeDef *hjpeg, uint8_t *pDataOut, uint32_t OutDataLength)
{
	FrameBufferAddress += OutDataLength;
	
	HAL_JPEG_ConfigOutputBuffer(hjpeg, (uint8_t *)FrameBufferAddress, CHUNK_SIZE_OUT);
}

void HAL_JPEG_ErrorCallback(JPEG_HandleTypeDef *hjpeg)
{
	
}

void HAL_JPEG_DecodeCpltCallback(JPEG_HandleTypeDef *hjpeg)
{
	Jpeg_HWDecodingEnd = 1; 

}

void JPEG_IRQHandler(void)
{
	HAL_JPEG_IRQHandler(&JPEG_Handle);
}

//void MDMA_IRQHandler(void)
//{
//	HAL_MDMA_IRQHandler(JPEG_Handle.hdmain);
//	HAL_MDMA_IRQHandler(JPEG_Handle.hdmaout);
//}

void DMA2D_Copy_YCbCr_To_RGB(uint32_t *pSrc, 
	                                uint32_t *pDst, 
                                    uint16_t x, 
                                    uint16_t y, 
                                    uint16_t xsize, 
                                    uint16_t ysize, 
                                    uint32_t PixelFormat,
                                    uint32_t ChromaSampling)
{   
	uint32_t cssMode = DMA2D_CSS_420;
	uint32_t inputLineOffset = 0;  
	uint32_t destination = 0; 
	
	/* 处理输入行偏移 */
	if(ChromaSampling == JPEG_420_SUBSAMPLING)
	{
		cssMode = DMA2D_CSS_420;

		inputLineOffset = xsize % 16;
		if(inputLineOffset != 0)
		{
			inputLineOffset = 16 - inputLineOffset;
		}    
	}
	else if(ChromaSampling == JPEG_444_SUBSAMPLING)
	{
		cssMode = DMA2D_NO_CSS;

		inputLineOffset = xsize % 8;
		if(inputLineOffset != 0)
		{
			inputLineOffset = 8 - inputLineOffset;
		}    
	}
	else if(ChromaSampling == JPEG_422_SUBSAMPLING)
	{
		cssMode = DMA2D_CSS_422;

		inputLineOffset = xsize % 16;
		if(inputLineOffset != 0)
		{
			inputLineOffset = 16 - inputLineOffset;
		}      
	}  

	/* 输出地址，特别注意末尾乘以2对应RGB565，如果输出格式是ARGB8888，需要乘以4 */
	destination = (uint32_t)pDst + ((y * SHORT_SIDE) + x) * 2;
	  
  
	/* DMA2D采用存储器到存储器模式，并且执行FPC颜色格式转换, 这种模式是前景层作为DMA2D输入 */  
	DMA2D->CR      = 0x00010000UL | (1 << 9);
	DMA2D->OOR     = SHORT_SIDE - xsize;
	
	/* 输出格式 */
	DMA2D->OPFCCR  = PixelFormat 
				     | (DMA2D_REGULAR_ALPHA << 20) 
				     | (DMA2D_RB_REGULAR << 21);  
	
	/* 前景层输入格式 */	
	DMA2D->FGPFCCR = DMA2D_INPUT_YCBCR 
			         | (DMA2D_REPLACE_ALPHA << 16) 
			         | (DMA2D_REGULAR_ALPHA << 20)
			         | (DMA2D_RB_REGULAR << 21)   
			         | (0xFFU << 24)              
			         | (cssMode << 18);		

	DMA2D->FGOR    = inputLineOffset;
	DMA2D->NLR     = (uint32_t)(xsize << 16) | (uint16_t)ysize;      
	DMA2D->OMAR    = (uint32_t)destination;
	DMA2D->FGMAR   = (uint32_t)pSrc;  

	/* 启动传输 */
	DMA2D->CR   |= DMA2D_CR_START;   

	/* 等待DMA2D传输完成 */
	while (DMA2D->CR & DMA2D_CR_START) {} 
}

void jpegtest()
{
	
}