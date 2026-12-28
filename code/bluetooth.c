#include "bluetooth.h"
#include <string.h>

static uint8_t  rx_byte;
static char     rx_buf[BT_LINE_MAX];
static uint16_t rx_len = 0;
static char     line[BT_LINE_MAX];
static volatile uint8_t line_ready = 0;
static char     tx_buf[128];

void BT_Init(void)
{
    HAL_UART_Receive_IT(&BT_UART, &rx_byte, 1);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance != BT_UART.Instance) return;

    char c = (char)rx_byte;
    if (c == '\n' || c == '\r') {
        if (rx_len > 0 && !line_ready) {
            memcpy(line, rx_buf, rx_len);
            line[rx_len] = '\0';
            line_ready = 1;
        }
        rx_len = 0;
    } else if (rx_len < BT_LINE_MAX - 1) {
        rx_buf[rx_len++] = c;
    }
    HAL_UART_Receive_IT(&BT_UART, &rx_byte, 1);
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    /* Lỗi overrun/noise sẽ dừng nhận -> khởi động lại */
    if (huart->Instance == BT_UART.Instance)
        HAL_UART_Receive_IT(&BT_UART, &rx_byte, 1);
}

uint8_t BT_ReadLine(char *out, uint16_t size)
{
    if (!line_ready) return 0;
    strncpy(out, line, size - 1);
    out[size - 1] = '\0';
    line_ready = 0;
    return 1;
}

void BT_Print(const char *s)
{
    HAL_UART_Transmit(&BT_UART, (uint8_t *)s, (uint16_t)strlen(s), 100);
}

void BT_SendIT(const char *s)
{
    if (BT_UART.gState != HAL_UART_STATE_READY) return;
    size_t n = strlen(s);
    if (n == 0) return;
    if (n >= sizeof(tx_buf)) n = sizeof(tx_buf) - 1;
    memcpy(tx_buf, s, n);
    HAL_UART_Transmit_IT(&BT_UART, (uint8_t *)tx_buf, (uint16_t)n);
}

uint8_t BT_IsConnected(void)
{
    return HAL_GPIO_ReadPin(BT_STATE_GPIO_Port, BT_STATE_Pin) == GPIO_PIN_SET;
}
