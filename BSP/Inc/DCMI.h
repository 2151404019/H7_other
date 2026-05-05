#ifndef DCMI_H
#define DCMI_H

typedef struct{
	uint8_t Manufacturer_ID1;
	uint8_t Manufacturer_ID2;
	uint8_t PIDH;
	uint8_t PIDL;
}OV2640_IDTypeDef;

typedef enum   
{
  BMP_QQVGA             =   0x00,	    /* BMP Image QQVGA 160x120 Size */
  BMP_QVGA              =   0x01,      /* BMP Image VGA 800*480 Size */
  JPEG_160x120          =   0x02,	    /* JPEG Image 160x120 Size */
  JPEG_176x144          =   0x03,	    /* JPEG Image 176x144 Size */
  JPEG_320x240          =   0x04,	    /* JPEG Image 320x240 Size */
  JPEG_352x288          =   0x05	    /* JPEG Image 352x288 Size */
}ImageFormat_TypeDef;

void SCCB_Init();

void DCMI_Init(void);
void DCMI_DMA_Config(uint32_t DMA_Memory0BaseAddr, uint32_t DMA_BufferSize);

void CAM_PWDN(uint8_t state);


#endif