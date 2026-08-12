#ifndef TOUCH_XPT2046_H
#define TOUCH_XPT2046_H

#include "stm32f4xx_hal.h"

/* EDIT these to whatever GPIOs you actually wired TSCK/TCS/TDI/TDO/TIRQ to */
#define TP_SCK_Port   GPIOA
#define TP_SCK_Pin    GPIO_PIN_5
#define TP_CS_Port    GPIOA
#define TP_CS_Pin     GPIO_PIN_4
#define TP_DIN_Port   GPIOA   /* STM32 -> touch chip (module labels this TDI/T_DIN) */
#define TP_DIN_Pin    GPIO_PIN_6
#define TP_DOUT_Port  GPIOA   /* touch chip -> STM32 (module labels this TDO/T_DO) */
#define TP_DOUT_Pin   GPIO_PIN_7
#define TP_IRQ_Port   GPIOA   /* goes low while the screen is being touched */
#define TP_IRQ_Pin    GPIO_PIN_3

typedef struct {
    uint16_t raw_x;
    uint16_t raw_y;
    uint8_t  pressed;
} TouchPoint;

/* Touch screen calibration structure
 * Maps raw ADC coordinates (0-4095) to screen coordinates (0-239 for X, 0-319 for Y)
 * Calibration is performed by acquiring raw values at 3-5 known screen points
 * and solving for the linear transformation coefficients */
typedef struct {
    float scale_x;    /* X multiplier: screen_x = raw_x * scale_x + offset_x */
    float offset_x;   /* X offset */
    float scale_y;    /* Y multiplier: screen_y = raw_y * scale_y + offset_y */
    float offset_y;   /* Y offset */
    uint8_t swapXY;   /* Set to 1 if X and Y are swapped on your hardware */
    uint8_t invertX;  /* Set to 1 to invert X coordinate */
    uint8_t invertY;  /* Set to 1 to invert Y coordinate */
} TouchCalibration;

void Touch_Init(void);                              /* Initialize touch GPIO and calibration */
uint8_t Touch_IsPressed(void);                      /* reads TIRQ, cheap - poll this first */
TouchPoint Touch_Read(void);                        /* does the actual SPI-bitbang ADC read */
TouchPoint Touch_ReadCalibrated(const TouchCalibration *cal);  /* Read and apply calibration */
void Touch_CalibrationInit(TouchCalibration *cal);  /* Initialize calibration with identity mapping */

#endif
