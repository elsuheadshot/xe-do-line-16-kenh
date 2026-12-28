/* Bluetooth HC-05 qua USART1 (PA9 TX, PA10 RX), STATE -> PC13 (BT_STATE)
 * Yêu cầu: bật "USART1 global interrupt" trong NVIC.
 * Nhận theo dòng, kết thúc bằng '\n' hoặc '\r'.
 */
#ifndef BLUETOOTH_H
#define BLUETOOTH_H

#include "main.h"
#include <stdint.h>

#define BT_UART     huart1
#define BT_LINE_MAX 32

extern UART_HandleTypeDef BT_UART;

void    BT_Init(void);
uint8_t BT_ReadLine(char *out, uint16_t size);   /* 1 = có dòng mới */
void    BT_Print(const char *s);
void    BT_SendIT(const char *s);                /* gửi ngắt, không làm chậm PID */
uint8_t BT_IsConnected(void);

#endif
