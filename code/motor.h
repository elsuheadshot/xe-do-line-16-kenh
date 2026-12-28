/* 2 motor qua 4 x BTS7960 (2 cầu H)
 * Motor A (H3): PA4 = MA_DIR (GPIO), PA5 = TIM2_CH1 (PWM)
 * Motor B (H2): PA6 = TIM3_CH1, PA7 = TIM3_CH2 (PWM)
 * TIM2, TIM3: Prescaler 4, Period 999 -> 20 kHz
 */
#ifndef MOTOR_H
#define MOTOR_H

#include "main.h"
#include <stdint.h>

#define MOTOR_PWM_MAX  999
#define MOTOR_A_INVERT 0     /* đổi 0 <-> 1 nếu motor A quay ngược */
#define MOTOR_B_INVERT 0     /* đổi 0 <-> 1 nếu motor B quay ngược */

extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3;

void Motor_Init(void);
void Motor_SetA(int16_t speed);          /* -999..999 */
void Motor_SetB(int16_t speed);          /* -999..999 */
void Motor_Set(int16_t a, int16_t b);
void Motor_Stop(void);                   /* thả trôi */
void Motor_Brake(void);                  /* hãm */

#endif
