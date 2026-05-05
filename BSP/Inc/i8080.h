#ifndef __I8080_H
#define __I8080_H

#include "stm32h7xx_hal.h"

#define LCD_I8080_CMD			((uint32_t)0x60000000)
#define LCD_I8080_DATA		((uint32_t)0x60000008)

#define FMC_DMA	1

void LCD_Init();

void LCD_Write_Cmd(uint16_t cmd);
void LCD_Write_Data(uint16_t data);

void LCD_Backlight(GPIO_PinState state);

void LCD_SetScan(uint8_t mode);
void LCD_SetWindow(uint16_t X, uint16_t Y, uint16_t Width, uint16_t Height);
void LCD_SetCursor(uint16_t X, uint16_t Y);
void LCD_SetPoint(uint16_t X, uint16_t Y, uint16_t color);
void LCD_FillScreen(uint16_t color);
void LCD_Fill(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t *color);
void LCD_color_fill(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t *color);

#endif
