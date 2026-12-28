#include "motor.h"

static int16_t clamp(int16_t v)
{
    if (v >  MOTOR_PWM_MAX) return  MOTOR_PWM_MAX;
    if (v < -MOTOR_PWM_MAX) return -MOTOR_PWM_MAX;
    return v;
}

void Motor_Init(void)
{
    HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
    Motor_Stop();
}

void Motor_SetA(int16_t s)
{
    s = clamp(MOTOR_A_INVERT ? -s : s);
    if (s >= 0) {
        HAL_GPIO_WritePin(MA_DIR_GPIO_Port, MA_DIR_Pin, GPIO_PIN_RESET);
        __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, s);
    } else {
        /* DIR = 1 -> đảo duty để motor quay ngược với tốc độ |s| */
        HAL_GPIO_WritePin(MA_DIR_GPIO_Port, MA_DIR_Pin, GPIO_PIN_SET);
        __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, MOTOR_PWM_MAX + s);
    }
}

void Motor_SetB(int16_t s)
{
    s = clamp(MOTOR_B_INVERT ? -s : s);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, (s > 0) ?  s : 0);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, (s < 0) ? -s : 0);
}

void Motor_Set(int16_t a, int16_t b) { Motor_SetA(a); Motor_SetB(b); }

void Motor_Stop(void) { Motor_Set(0, 0); }

void Motor_Brake(void)
{
    /* A: DIR=1, PWM 100% -> cả 2 nhánh HIGH ; B: cả 2 kênh 100% */
    HAL_GPIO_WritePin(MA_DIR_GPIO_Port, MA_DIR_Pin, GPIO_PIN_SET);
    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1, MOTOR_PWM_MAX + 1);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, MOTOR_PWM_MAX + 1);
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, MOTOR_PWM_MAX + 1);
}
