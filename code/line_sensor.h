/* Đọc 16 kênh TCRT5000 qua mux 16->1 (CD74HC4067)
 * MUX_S0..S3 = PB9, PB8, PA8, PB14 ; ngõ ra mux -> PA0 (ADC1_IN0)
 */
#ifndef LINE_SENSOR_H
#define LINE_SENSOR_H

#include "main.h"
#include <stdint.h>

#define LS_NUM        16
#define LS_CENTER     7500          /* vị trí giữa: 0 .. 15000 */
#define LS_REVERSE    0             /* đổi 0 <-> 1 nếu thứ tự mắt trái/phải trên mux bị ngược */

extern ADC_HandleTypeDef hadc1;

extern uint8_t  ls_line_black;      /* 1: line đen nền trắng, 0: line trắng nền đen */

extern uint16_t ls_raw[LS_NUM];     /* 0..4095 */
extern uint16_t ls_norm[LS_NUM];    /* 0..1000, 1000 = nằm trên line */
extern uint16_t ls_min[LS_NUM], ls_max[LS_NUM];

void     LS_Init(void);
void     LS_ReadAll(void);
void     LS_CalibStart(void);
void     LS_CalibUpdate(void);      /* gọi liên tục trong lúc quét xe qua lại */
uint8_t  LS_IsCalibrated(void);
/* Trả về vị trí line 0..15000. *on_line = 0 nếu mất line (giữ hướng cuối). */
int32_t  LS_GetPosition(uint8_t *on_line);
uint16_t LS_Bitmask(void);          /* bit i = 1 nếu kênh i thấy line */

#endif
