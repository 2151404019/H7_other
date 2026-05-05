#ifndef LPUART_H
#define LPUART_H

void MX_LPUART1_UART_Init(void);
//void lpuart_Send(uint8_t data);
void lpuart_SendString(char* str);
void myprintf(char *str, ...);

#endif