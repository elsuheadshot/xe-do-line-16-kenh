#include "line_sensor.h"

uint8_t  ls_line_black = 1;
uint16_t ls_raw[LS_NUM];
uint16_t ls_norm[LS_NUM];
uint16_t ls_min[LS_NUM], ls_max[LS_NUM];

static uint8_t calibrated = 0;
static int32_t last_pos = LS_CENTER;

static const uint16_t ls_weight[LS_NUM] = {
    0, 700, 1700, 2800, 3900,
    5000, 6000, 7000, 8000, 9000, 10000,
    11100, 12200, 13300, 14300, 15000
};

static void mux_select(uint8_t ch)
{
    HAL_GPIO_WritePin(MUX_S0_GPIO_Port, MUX_S0_Pin, (ch & 1) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(MUX_S1_GPIO_Port, MUX_S1_Pin, (ch & 2) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(MUX_S2_GPIO_Port, MUX_S2_Pin, (ch & 4) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(MUX_S3_GPIO_Port, MUX_S3_Pin, (ch & 8) ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static uint16_t adc_read(void)
{
    HAL_ADC_Start(&hadc1);
    HAL_ADC_PollForConversion(&hadc1, 2);
    return (uint16_t)HAL_ADC_GetValue(&hadc1);
}

void LS_Init(void)
{
    for (int i = 0; i < LS_NUM; i++) { ls_min[i] = 0; ls_max[i] = 4095; }
    calibrated = 0;
}

void LS_ReadAll(void)
{
    for (uint8_t i = 0; i < LS_NUM; i++) {
        uint8_t ch = LS_REVERSE ? (uint8_t)(LS_NUM - 1 - i) : i;
        mux_select(ch);
        for (volatile int d = 0; d < 60; d++);   /* chờ mux ổn định ~2us */
        ls_raw[i] = adc_read();
    }
}

void LS_CalibStart(void)
{
    for (int i = 0; i < LS_NUM; i++) { ls_min[i] = 4095; ls_max[i] = 0; }
    calibrated = 0;
}

void LS_CalibUpdate(void)
{
    LS_ReadAll();
    for (int i = 0; i < LS_NUM; i++) {
        if (ls_raw[i] < ls_min[i]) ls_min[i] = ls_raw[i];
        if (ls_raw[i] > ls_max[i]) ls_max[i] = ls_raw[i];
    }
    calibrated = 1;
}

uint8_t LS_IsCalibrated(void) { return calibrated; }

static void normalize(void)
{
    for (int i = 0; i < LS_NUM; i++) {
        int32_t range = (int32_t)ls_max[i] - ls_min[i];
        if (range < 100) range = 100;
        int32_t v = ((int32_t)ls_raw[i] - ls_min[i]) * 1000 / range;
        if (v < 0) v = 0;
        if (v > 1000) v = 1000;
        if (!ls_line_black) v = 1000 - v;
        ls_norm[i] = (uint16_t)v;
    }
}

int32_t LS_GetPosition(uint8_t *on_line)
{
    uint32_t wsum = 0, sum = 0;
    uint8_t seen_cnt = 0;

    LS_ReadAll();
    normalize();
    for (int i = 0; i < LS_NUM; i++) {
        uint16_t v = ls_norm[i];
        if (v > 400) seen_cnt++;
        if (v > 120) {
            wsum += (uint32_t)v * ls_weight[i];
            sum  += v;
        }
    }

    uint8_t seen = (seen_cnt > 0 && seen_cnt < 14);
    if (on_line) *on_line = seen;
    if (!seen || sum == 0)
        return (last_pos < LS_CENTER) ? 0 : 15000;

    last_pos = (int32_t)(wsum / sum);
    return last_pos;
}

uint16_t LS_Bitmask(void)
{
    uint16_t m = 0;
    for (int i = 0; i < LS_NUM; i++)
        if (ls_norm[i] > 500) m |= (1U << i);
    return m;
}
