#ifndef __JPEG_DECODE_H
#define __JPEG_DECODE_H

extern volatile uint32_t Jpeg_HWDecodingEnd;			/* 解码完成标志，0表示开始解码，1表示解码完成 */
extern JPEG_HandleTypeDef 		JPEG_Handle;
extern JPEG_ConfTypeDef			JPEG_Info;

uint32_t JPEG_Decode_DMA(JPEG_HandleTypeDef *hjpeg, uint32_t FrameSourceAddress, uint32_t FrameSize, uint32_t DestAddress);
void DMA2D_Copy_YCbCr_To_RGB(uint32_t *pSrc, 
	                                uint32_t *pDst, 
                                    uint16_t x, 
                                    uint16_t y, 
                                    uint16_t xsize, 
                                    uint16_t ysize, 
                                    uint32_t PixelFormat,
                                    uint32_t ChromaSampling);

#endif