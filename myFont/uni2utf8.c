#include "stdint.h"
#include "uni2utf8.h"

typedef struct{
	uint16_t bit0_5:6;
	uint16_t bit6_11:6;
	uint16_t bit12_15:4;
}_uni_bit;

typedef union
{
	_uni_bit uni_bit;
	uint16_t Data;
}UNI_t;

typedef struct 
{
	uint32_t bit0_5:6;
	uint32_t bit6_7:2;				//固定10
	uint32_t bit8_13:6;
	uint32_t bit14_15:2;			//固定10
	uint32_t bit16_19:4;
	uint32_t bit20_23:4;			//固定1110
	uint32_t bit24_31:8;			//固定00000000
}_utf8_bit;

typedef union
{
	_utf8_bit utf8_bit;
	uint32_t Data;
}UTF8_t;

//i 大端/小端
void UNI2UTF8(char *unicode, char *utf8, uint8_t i)
{
	UNI_t uni;
	UTF8_t utf;

	while(*unicode != '\0')
	{
		if(i)				
		{
			uni.Data = (unicode[0] << 8) + unicode[1];
			
		}
		else
		{
			uni.Data = (unicode[1] << 8) + unicode[0];
		
		}

		if(uni.Data < 0x80)
		{
			utf8[0] = uni.Data;
			
			unicode += 2;
			utf8++;
		}
		else
		{
			utf.utf8_bit.bit0_5 = uni.uni_bit.bit0_5;
			utf.utf8_bit.bit8_13 = uni.uni_bit.bit6_11;
			utf.utf8_bit.bit16_19 = uni.uni_bit.bit12_15;
			
			utf.utf8_bit.bit6_7 = 2;
			utf.utf8_bit.bit14_15 = 2;
			utf.utf8_bit.bit20_23 = 14;
			utf.utf8_bit.bit24_31 = 0;
			
			utf8[0] = (uint8_t)(utf.Data >> 16);
			utf8[1] = (uint8_t)(utf.Data >> 8);
			utf8[2] = (uint8_t)(utf.Data);
			
			unicode += 2;
			utf8 += 3;	
		}
	}	
	
	*utf8 = '\0';
}