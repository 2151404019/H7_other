#ifndef __OV2640_H
#define __OV2640_H

#include "DCMI.h"

uint8_t OV2640_Init();

void OV2640_QQVGAConfig(void);
void OV2640_UXGAConfig(void);
void OV2640_JPEGConfig(ImageFormat_TypeDef ImageFormat);

void OV2640_LightMode(uint8_t mode);
void OV2640_SpecialEffects(uint8_t mode);
void OV2640_BrightnessConfig(uint8_t Brightness);
void OV2640_BandWConfig(uint8_t BlackWhite);
void OV2640_ColorEffectsConfig(uint8_t value1, uint8_t value2);
void OV2640_ContrastConfig(uint8_t value1, uint8_t value2);

#endif