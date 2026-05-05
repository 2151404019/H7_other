#include "stm32h7xx.h"

#include "FreeRTOS.h"
#include "task.h"

#include "lpuart.h"

SRAM_HandleTypeDef hsram;
DMA_HandleTypeDef fmc_dma;

#define lcd_delay(ms)				vTaskDelay(ms)

#define LONG_SIDE					480
#define	SHORT_SIDE				320

#define LCD_I8080_CMD			((uint32_t)0x60000000)
#define LCD_I8080_DATA		((uint32_t)0x60000008)

uint16_t LCD_Width = SHORT_SIDE;
uint16_t LCD_Height = LONG_SIDE;

#if 0
typedef struct
{
	volatile uint16_t	LCD_REG;
	volatile uint16_t LCD_RAM;
}LCD_TypeDef;

#define LCD_FMC_NEX			1
#define LCD_FMC_AX			2

#define LCD_BASE        (uint32_t)((0X60000000 + (0X4000000 * (LCD_FMC_NEX - 1))) | (((1 << LCD_FMC_AX) * 2)))
#define LCD             ((LCD_TypeDef *) LCD_BASE)

void TestSRAM(void)
{
  volatile uint16_t x = 0;

  x = LCD->LCD_REG;
  x = LCD->LCD_RAM;
  LCD->LCD_REG = 0xAA;
  LCD->LCD_RAM = 0xAA;
}

void lcd_wr_data(volatile uint16_t data)
{
	data = data;
	LCD->LCD_RAM = data;
}

void lcd_wr_cmd(volatile uint16_t cmd)
{
	cmd = cmd;
	LCD->LCD_REG = cmd;
}

static uint16_t lcd_rd_data()
{
	volatile uint16_t ram;
	HAL_Delay(2);
	ram = LCD->LCD_RAM;
	return ram;
}
#endif

void LCD_Write_Cmd(uint16_t cmd)
{
//	lcd_delay(1);
	*(__IO uint16_t *) (LCD_I8080_CMD) = cmd;
}

void LCD_Write_Data(uint16_t data)
{
//	lcd_delay(1);
	*(__IO uint16_t *) (LCD_I8080_DATA) = data;
}

__INLINE uint16_t LCD_Read_Data()
{
	return (*(__IO uint16_t *) (LCD_I8080_DATA));
}

void FMC_DMA_Config()
{
	__HAL_RCC_DMA2_CLK_ENABLE();
	
	fmc_dma.Instance = DMA2_Stream7;
	fmc_dma.Init.Request = DMA_REQUEST_MEM2MEM;
	fmc_dma.Init.Direction = DMA_MEMORY_TO_MEMORY;
	fmc_dma.Init.PeriphInc = DMA_PINC_ENABLE;
	fmc_dma.Init.MemInc = DMA_MINC_DISABLE;
	fmc_dma.Init.PeriphDataAlignment = DMA_PDATAALIGN_WORD;
	fmc_dma.Init.MemDataAlignment = DMA_MDATAALIGN_HALFWORD;
	fmc_dma.Init.Mode = DMA_NORMAL;
	fmc_dma.Init.Priority = DMA_PRIORITY_VERY_HIGH;
	fmc_dma.Init.FIFOMode = DMA_FIFOMODE_ENABLE;
	fmc_dma.Init.FIFOThreshold = DMA_FIFO_THRESHOLD_FULL;
	fmc_dma.Init.MemBurst = DMA_MBURST_SINGLE;
	fmc_dma.Init.PeriphBurst = DMA_PBURST_SINGLE;
	if(HAL_DMA_Init(&fmc_dma) != HAL_OK)
	{
		
	}
	
	HAL_NVIC_SetPriority(DMA2_Stream7_IRQn, 7, 0);
	HAL_NVIC_EnableIRQ(DMA2_Stream7_IRQn);
}

void FMC_LCD_Init()
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	
	RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};
	
	PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_FMC;
	PeriphClkInitStruct.FmcClockSelection = RCC_FMCCLKSOURCE_PLL;
	if(HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
	{
	}
	
	__HAL_RCC_FMC_CLK_ENABLE();
	
	__HAL_RCC_GPIOD_CLK_ENABLE();
	__HAL_RCC_GPIOE_CLK_ENABLE();
	__HAL_RCC_GPIOF_CLK_ENABLE();
	
  GPIO_InitStruct.Pin = GPIO_PIN_2;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF12_FMC;
  HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = GPIO_PIN_7|GPIO_PIN_8|GPIO_PIN_9|GPIO_PIN_10
                          |GPIO_PIN_11|GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_14
                          |GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF12_FMC;
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = GPIO_PIN_8|GPIO_PIN_9|GPIO_PIN_10|GPIO_PIN_14
                          |GPIO_PIN_15|GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_4
                          |GPIO_PIN_5|GPIO_PIN_7;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF12_FMC;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);
	
	FMC_NORSRAM_TimingTypeDef Timing ={0};
//	FMC_NORSRAM_TimingTypeDef ExtTiming = {0};
	
  hsram.Instance = FMC_NORSRAM_DEVICE;
  hsram.Extended = FMC_NORSRAM_EXTENDED_DEVICE;
  /* hsram1.Init */
  hsram.Init.NSBank = FMC_NORSRAM_BANK1;
  hsram.Init.DataAddressMux = FMC_DATA_ADDRESS_MUX_DISABLE;
  hsram.Init.MemoryType = FMC_MEMORY_TYPE_SRAM;
  hsram.Init.MemoryDataWidth = FMC_NORSRAM_MEM_BUS_WIDTH_16;
  hsram.Init.BurstAccessMode = FMC_BURST_ACCESS_MODE_DISABLE;
  hsram.Init.WaitSignalPolarity = FMC_WAIT_SIGNAL_POLARITY_LOW;
  hsram.Init.WaitSignalActive = FMC_WAIT_TIMING_BEFORE_WS;
  hsram.Init.WriteOperation = FMC_WRITE_OPERATION_ENABLE;
  hsram.Init.WaitSignal = FMC_WAIT_SIGNAL_DISABLE;
  hsram.Init.ExtendedMode = FMC_EXTENDED_MODE_DISABLE;
  hsram.Init.AsynchronousWait = FMC_ASYNCHRONOUS_WAIT_DISABLE;
  hsram.Init.WriteBurst = FMC_WRITE_BURST_DISABLE;
  hsram.Init.ContinuousClock = FMC_CONTINUOUS_CLOCK_SYNC_ONLY;
  hsram.Init.WriteFifo = FMC_WRITE_FIFO_ENABLE;
  hsram.Init.PageSize = FMC_PAGE_SIZE_NONE;
	
  /* Timing */
  Timing.AddressSetupTime = 0;
  Timing.AddressHoldTime = 1;
  Timing.DataSetupTime = 5;
  Timing.BusTurnAroundDuration = 0;
  Timing.CLKDivision = 2;
  Timing.DataLatency = 2;
  Timing.AccessMode = FMC_ACCESS_MODE_A;
	
//  ExtTiming.AddressSetupTime = 0x15;
//  ExtTiming.AddressHoldTime = 0x00;
//  ExtTiming.DataSetupTime = 0x15;
//  ExtTiming.BusTurnAroundDuration = 15;
//  ExtTiming.CLKDivision = 16;
//  ExtTiming.DataLatency = 17;
//  ExtTiming.AccessMode = FMC_ACCESS_MODE_A;	
	
	if (HAL_SRAM_Init(&hsram, &Timing, NULL) != HAL_OK)
  {
    
  }
	else
	{
		
	}
	
}

void LCD_Port_Init()
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};	

	__HAL_RCC_GPIOG_CLK_ENABLE();

	//BackLight
	GPIO_InitStruct.Pin = GPIO_PIN_3;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

	//Rst
	GPIO_InitStruct.Pin = GPIO_PIN_15;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);
//	HAL_GPIO_WritePin(GPIOD, GPIO_PIN_11, 1);
	
	HAL_GPIO_WritePin(GPIOG, GPIO_PIN_15, 0);
	lcd_delay(20);
	HAL_GPIO_WritePin(GPIOG, GPIO_PIN_15, 1);
}

uint16_t LCD_ReadID()
{
	uint16_t id = 0;
	
	LCD_Write_Cmd(0x04);
	LCD_Read_Data();
	LCD_Read_Data();
	id = LCD_Read_Data();
	id <<= 8;
	id |= LCD_Read_Data();
	
	return id;
}

void LCD_Backlight(GPIO_PinState state)
{
	HAL_GPIO_WritePin(GPIOG, GPIO_PIN_3, state);
}

void LCD_SetScan(uint8_t mode)
{
	if(mode % 2 == 0)
	{
		LCD_Width = SHORT_SIDE;
		LCD_Height = LONG_SIDE;
	}
	else
	{
		LCD_Width = LONG_SIDE;
		LCD_Height = SHORT_SIDE;
	}
	
	LCD_Write_Cmd(0x36);	LCD_Write_Data(((mode << 5) | 0x08));
	
	LCD_Write_Cmd(0x2a);	LCD_Write_Data(0);	LCD_Write_Data(0);	LCD_Write_Data(((LCD_Width - 1) >> 8) & 0xff);	LCD_Write_Data((LCD_Width - 1) & 0xff);
	LCD_Write_Cmd(0x2b);	LCD_Write_Data(0);	LCD_Write_Data(0);	LCD_Write_Data(((LCD_Height - 1) >> 8) & 0xff);	LCD_Write_Data((LCD_Height - 1) & 0xff);
	LCD_Write_Cmd(0x2c);
}

void LCD_SetWindow(uint16_t X, uint16_t Y, uint16_t Width, uint16_t Height)
{
	LCD_Write_Cmd(0x2a);
	LCD_Write_Data(X >> 8);
	LCD_Write_Data(X & 0xff);
	LCD_Write_Data((X + Width - 1) >> 8);
	LCD_Write_Data((X + Width - 1) & 0xff);
	
	LCD_Write_Cmd(0x2b);
	LCD_Write_Data(Y >> 8);
	LCD_Write_Data(Y & 0xff);
	LCD_Write_Data((Y + Height - 1) >> 8);
	LCD_Write_Data((Y + Height - 1) & 0xff);
	
	LCD_Write_Cmd(0x2c);
}

void LCD_SetCursor(uint16_t X, uint16_t Y)
{
	LCD_SetWindow(X, Y, 1, 1);
}

void LCD_SetPoint(uint16_t X, uint16_t Y, uint16_t color)
{
	if((X < LCD_Width) && (Y < LCD_Height))
	{
		LCD_SetCursor(X, Y);
		
		LCD_Write_Data(color);
	}
}

void LCD_FillScreen(uint16_t color)
{
	LCD_SetWindow(0, 0, LCD_Width, LCD_Height);
	
	for(uint32_t i = 0; i < LCD_Width * LCD_Height; i++)
	{
		LCD_Write_Data(color);
	}
}

void LCD_Fill(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t *color)
{
	LCD_SetWindow(x, y, width, height);
	
	for(uint16_t i = 0; i < height; i++)
	{
		for(uint16_t j = 0; j < width; j++)
		{
			LCD_Write_Data(color[i * width + j]);

		}
	}
}

void LCD_color_fill(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t *color)
{
	uint16_t height, width;
	
	width = x2 - x1 + 1;
	height = y2 - y1 + 1;
	
	for(uint16_t i = 0; i < height; i++)
	{
		LCD_SetCursor(x1, y1 + i);

		for(uint16_t j = 0; j < width; j++)
		{
			LCD_Write_Data(color[i * width + j]);
		}
	}
}

void LCD_Init()
{
	FMC_LCD_Init();
	LCD_Port_Init();
	FMC_DMA_Config();
	
	LCD_Write_Cmd(0xcf);	lcd_delay(1);	LCD_Write_Data(0x00);	LCD_Write_Data(0x83);	LCD_Write_Data(0x30);
	LCD_Write_Cmd(0xed);	lcd_delay(1);	LCD_Write_Data(0x64);	LCD_Write_Data(0x03);	LCD_Write_Data(0x12);	LCD_Write_Data(0x81);
	LCD_Write_Cmd(0xe8);	lcd_delay(1);	LCD_Write_Data(0x85);	LCD_Write_Data(0x01);	LCD_Write_Data(0x79);
	LCD_Write_Cmd(0xcb);	lcd_delay(1);	LCD_Write_Data(0x39);	LCD_Write_Data(0x2c);	LCD_Write_Data(0x00);	LCD_Write_Data(0x34);	LCD_Write_Data(0x02);
	LCD_Write_Cmd(0xf7);	lcd_delay(1);	LCD_Write_Data(0x20);
	LCD_Write_Cmd(0xea);	lcd_delay(1);	LCD_Write_Data(0x00);	LCD_Write_Data(0x00);
	LCD_Write_Cmd(0xc0);	lcd_delay(1);	LCD_Write_Data(0x26);
	LCD_Write_Cmd(0xc1);	lcd_delay(1);	LCD_Write_Data(0x11);
	LCD_Write_Cmd(0xc5);	lcd_delay(1);	LCD_Write_Data(0x35);	LCD_Write_Data(0x3e);
	LCD_Write_Cmd(0xc7);	lcd_delay(1);	LCD_Write_Data(0xbe);
	LCD_Write_Cmd(0x36);	lcd_delay(1);	LCD_Write_Data(0x88);
	LCD_Write_Cmd(0x3a);	lcd_delay(1);	LCD_Write_Data(0x05);
	LCD_Write_Cmd(0xb1);	lcd_delay(1);	LCD_Write_Data(0x00);	LCD_Write_Data(0x1b);
	LCD_Write_Cmd(0xc5);	lcd_delay(1);	LCD_Write_Data(0x35);	LCD_Write_Data(0x3e);
	LCD_Write_Cmd(0xc7);	lcd_delay(1);	LCD_Write_Data(0xbe);
	LCD_Write_Cmd(0x36);	lcd_delay(1);	LCD_Write_Data(0x28);
	LCD_Write_Cmd(0x3a);	lcd_delay(1);	LCD_Write_Data(0x05);
	LCD_Write_Cmd(0xb1);	lcd_delay(1);	LCD_Write_Data(0x00);	LCD_Write_Data(0x1b);
	LCD_Write_Cmd(0xf2);	lcd_delay(1);	LCD_Write_Data(0x08);
	LCD_Write_Cmd(0x26);	lcd_delay(1);	LCD_Write_Data(0x01);
	LCD_Write_Cmd(0xe0);	lcd_delay(1);	LCD_Write_Data(0x1f);	LCD_Write_Data(0x1a);	LCD_Write_Data(0x18);	LCD_Write_Data(0x0a);	LCD_Write_Data(0x0f);	LCD_Write_Data(0x06);	LCD_Write_Data(0x45);	LCD_Write_Data(0x87);	LCD_Write_Data(0x32);	LCD_Write_Data(0x0a);	LCD_Write_Data(0x07);	LCD_Write_Data(0x02);	LCD_Write_Data(0x07);	LCD_Write_Data(0x05);	LCD_Write_Data(0x00);
	LCD_Write_Cmd(0xe1);	lcd_delay(1);	LCD_Write_Data(0x00);	LCD_Write_Data(0x25);	LCD_Write_Data(0x27);	LCD_Write_Data(0x05);	LCD_Write_Data(0x10);	LCD_Write_Data(0x09);	LCD_Write_Data(0x3a);	LCD_Write_Data(0x78);	LCD_Write_Data(0x4d);	LCD_Write_Data(0x05);	LCD_Write_Data(0x18);	LCD_Write_Data(0x0d);	LCD_Write_Data(0x38);	LCD_Write_Data(0x3a);	LCD_Write_Data(0x1f);
	LCD_Write_Cmd(0x2a);	lcd_delay(1);	LCD_Write_Data(0x00);	LCD_Write_Data(0x00);	LCD_Write_Data(0x00);	LCD_Write_Data(0xef);
	LCD_Write_Cmd(0x2b);	lcd_delay(1);	LCD_Write_Data(0x00);	LCD_Write_Data(0x00);	LCD_Write_Data(0x01);	LCD_Write_Data(0x3f);
	LCD_Write_Cmd(0x2c);  lcd_delay(1);	
	LCD_Write_Cmd(0xb7);	lcd_delay(1);	LCD_Write_Data(0x07);
	LCD_Write_Cmd(0xb6);	lcd_delay(1);	LCD_Write_Data(0x0a);	LCD_Write_Data(0x82);	LCD_Write_Data(0x27);	LCD_Write_Data(0x00);
	LCD_Write_Cmd(0x21); 	lcd_delay(1);			//开启颜色反转显示才正常
	LCD_Write_Cmd(0x11);
	lcd_delay(10);
	LCD_Write_Cmd(0x29);
	
	LCD_SetScan(2);

}

void DMA2_Stream7_IRQHandler(void)
{
  /* USER CODE BEGIN DMA2_Stream7_IRQn 0 */

  /* USER CODE END DMA2_Stream7_IRQn 0 */
  HAL_DMA_IRQHandler(&fmc_dma);
  /* USER CODE BEGIN DMA2_Stream7_IRQn 1 */

  /* USER CODE END DMA2_Stream7_IRQn 1 */
}