#ifndef I2C_H
#define I2C_H

void MX_I2C1_Init(void);
void MX_I2C2_Init(void);
void MX_I2C4_Init(void);

uint8_t I2C1_Send(uint8_t addr, uint16_t reg, uint8_t len, uint8_t data);
uint8_t I2C1_Receive(uint8_t addr, uint16_t reg, uint8_t len, uint8_t data);

uint8_t I2C2_Send(uint8_t addr, uint8_t reg, uint8_t len, uint8_t *data);
uint8_t I2C2_Receive(uint8_t addr, uint8_t reg, uint8_t len, uint8_t *data);

uint8_t I2C4_Send(uint8_t addr, uint16_t reg, uint8_t len, uint8_t *data);
uint8_t I2C4_Receive(uint8_t addr, uint16_t reg, uint8_t len, uint8_t *data);
uint8_t I2C4_SendData(uint8_t addr, uint8_t *data, uint8_t len);

#endif