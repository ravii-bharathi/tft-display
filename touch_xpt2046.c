#include "touch_xpt2046.h"

/* Standard XPT2046/ADS7843 control bytes:
 * 0xD0 = start X read (12-bit, differential, power-down between)
 * 0x90 = start Y read
 */
#define CMD_READ_X  0xD0
#define CMD_READ_Y  0x90

/* Timing delay - microsecond based for reliability
 * XPT2046 typical clock frequency: 100 kHz to 2 MHz
 * For safety, we use conservative timing (1-2 microseconds)
 * Note: HAL_Delay(1) has ~1ms granularity; for sub-millisecond delays,
 * use busy-wait or timer-based approach */
static void tp_delay_us(uint16_t microseconds)
{
    /* Simple busy-wait delay based on SystemCoreClock
     * Assumes each loop iteration takes ~4 cycles (conservative)
     * For STM32F407 at 168MHz: each instruction cycle = ~5.95ns
     * 4 cycles = ~23.8ns, so 1 loop ≈ 24ns
     * To achieve 1us, need ~42 iterations
     */
    uint32_t cycles = (SystemCoreClock / 1000000) * microseconds / 4;
    while (cycles--) { __NOP(); }
}

/* Legacy delay function - kept for compatibility, uses tp_delay_us */
static void tp_delay(void)
{
    tp_delay_us(1);  /* 1 microsecond delay is sufficient for XPT2046 */
}

/* Initialize GPIO pins for touch interface */
static void Touch_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* Enable GPIO port clock */
    __HAL_RCC_GPIOA_CLK_ENABLE();

    /* Configure Touch pins: PA3(IRQ-input), PA4(CS-output), PA5(SCK-output), 
       PA6(DIN-output), PA7(DOUT-input) */

    /* Configure Output pins: CS, SCK, DIN */
    GPIO_InitStruct.Pin = TP_CS_Pin | TP_SCK_Pin | TP_DIN_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;    /* Push-pull output */
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(TP_CS_Port, &GPIO_InitStruct);

    /* Configure Input pins: DOUT, IRQ */
    GPIO_InitStruct.Pin = TP_DOUT_Pin | TP_IRQ_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;        /* Input floating */
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(TP_DOUT_Port, &GPIO_InitStruct);
}

void Touch_Init(void)
{
    /* Initialize GPIO pins for touch interface */
    Touch_GPIO_Init();

    /* Set initial pin states */
    HAL_GPIO_WritePin(TP_CS_Port, TP_CS_Pin, GPIO_PIN_SET);      /* CS high (idle) */
    HAL_GPIO_WritePin(TP_SCK_Port, TP_SCK_Pin, GPIO_PIN_RESET);  /* SCK low (idle) */
}

uint8_t Touch_IsPressed(void)
{
    /* TIRQ is active-low: 0 = touched, 1 = idle */
    return (HAL_GPIO_ReadPin(TP_IRQ_Port, TP_IRQ_Pin) == GPIO_PIN_RESET);
}

static uint16_t tp_transfer(uint8_t cmd)
{
    uint16_t result = 0;

    HAL_GPIO_WritePin(TP_CS_Port, TP_CS_Pin, GPIO_PIN_RESET);

    /* Shift out the 8-bit command, MSB first */
    for (int i = 7; i >= 0; i--)
    {
        HAL_GPIO_WritePin(TP_SCK_Port, TP_SCK_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(TP_DIN_Port, TP_DIN_Pin,
            (cmd & (1 << i)) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        tp_delay();
        HAL_GPIO_WritePin(TP_SCK_Port, TP_SCK_Pin, GPIO_PIN_SET);
        tp_delay();
    }
    HAL_GPIO_WritePin(TP_SCK_Port, TP_SCK_Pin, GPIO_PIN_RESET);

    /* Clock in 12 bits of result (XPT2046 sends result MSB-first,
     * with a leading dummy bit) */
    for (int i = 0; i < 16; i++)
    {
        HAL_GPIO_WritePin(TP_SCK_Port, TP_SCK_Pin, GPIO_PIN_SET);
        tp_delay();
        result <<= 1;
        if (HAL_GPIO_ReadPin(TP_DOUT_Port, TP_DOUT_Pin) == GPIO_PIN_SET)
            result |= 1;
        HAL_GPIO_WritePin(TP_SCK_Port, TP_SCK_Pin, GPIO_PIN_RESET);
        tp_delay();
    }

    HAL_GPIO_WritePin(TP_CS_Port, TP_CS_Pin, GPIO_PIN_SET);

    return (result >> 3) & 0x0FFF;   /* right-align the 12-bit sample */
}

TouchPoint Touch_Read(void)
{
    TouchPoint tp = {0, 0, 0};

    if (!Touch_IsPressed())
    {
        return tp;
    }

    /* Take a couple of samples and keep it simple for the first test -
     * add averaging/filtering once you confirm raw values move sensibly
     * as you touch different corners of the screen. */
    tp.raw_x = tp_transfer(CMD_READ_X);
    tp.raw_y = tp_transfer(CMD_READ_Y);
    tp.pressed = 1;

    return tp;
}

/**
 * @brief Initialize calibration structure with identity mapping
 * 
 * Identity mapping: screen_x = raw_x * (240/4096), screen_y = raw_y * (320/4096)
 * This provides a basic mapping without actual calibration.
 * 
 * For better accuracy, use a proper calibration routine that samples
 * the corners and center of the screen, then solves for the linear transformation.
 */
void Touch_CalibrationInit(TouchCalibration *cal)
{
    if (cal == NULL) return;

    /* Identity mapping: scale raw ADC range (0-4095) to screen size */
    cal->scale_x = 240.0f / 4095.0f;   /* X: 0-4095 -> 0-240 */
    cal->offset_x = 0.0f;
    cal->scale_y = 320.0f / 4095.0f;   /* Y: 0-4095 -> 0-320 */
    cal->offset_y = 0.0f;

    /* No coordinate transformations by default */
    cal->swapXY = 0;
    cal->invertX = 0;
    cal->invertY = 0;
}

/**
 * @brief Read touch with calibration applied
 * 
 * Reads raw coordinates and applies calibration transformation:
 * - Swap X/Y if needed (for rotated displays)
 * - Apply linear transformation to screen coordinates
 * - Invert X/Y if needed
 */
TouchPoint Touch_ReadCalibrated(const TouchCalibration *cal)
{
    TouchPoint raw = Touch_Read();
    TouchPoint screen = raw;

    if (cal == NULL || !raw.pressed)
    {
        return raw;  /* Return raw coordinates if not pressed or no calibration */
    }

    /* Apply coordinate swap if display is rotated */
    if (cal->swapXY)
    {
        uint16_t temp = raw.raw_x;
        raw.raw_x = raw.raw_y;
        raw.raw_y = temp;
    }

    /* Apply calibration transformation (linear mapping) */
    screen.raw_x = (uint16_t)(raw.raw_x * cal->scale_x + cal->offset_x);
    screen.raw_y = (uint16_t)(raw.raw_y * cal->scale_y + cal->offset_y);

    /* Clamp to screen bounds */
    if (screen.raw_x > 239) screen.raw_x = 239;
    if (screen.raw_y > 319) screen.raw_y = 319;

    /* Apply inversion if needed */
    if (cal->invertX)
        screen.raw_x = 239 - screen.raw_x;
    if (cal->invertY)
        screen.raw_y = 319 - screen.raw_y;

    screen.pressed = raw.pressed;
    return screen;
}
