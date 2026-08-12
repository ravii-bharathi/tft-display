#include "fsmc_lcd_test.h"

void LCD_WriteCmd(uint8_t cmd)
{
    LCD_CMD = cmd;
}

void LCD_WriteData8(uint8_t data)
{
    LCD_DATA = data;
}

uint8_t LCD_ReadData8(void)
{
    return LCD_DATA;
}

#ifdef LCD_HAS_HARDWARE_RST
/* Initialize hardware RST pin for LCD */
void LCD_HardReset(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* Enable GPIO clock for RST pin */
    __HAL_RCC_GPIOB_CLK_ENABLE();  /* EDIT: Change to match your port */

    /* Configure RST as output */
    GPIO_InitStruct.Pin = LCD_RST_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(LCD_RST_Port, &GPIO_InitStruct);

    /* Drive RST low for 10ms, then high for 120ms (typical ILI9341 sequence) */
    HAL_GPIO_WritePin(LCD_RST_Port, LCD_RST_Pin, GPIO_PIN_RESET);
    HAL_Delay(10);
    HAL_GPIO_WritePin(LCD_RST_Port, LCD_RST_Pin, GPIO_PIN_SET);
    HAL_Delay(120);
}
#endif

/* No hardware RST wired, so we lean on the module's onboard pull-up
 * (if present) plus a software reset command. If the screen stays
 * blank/garbled after this, that's the signal to uncomment the
 * LCD_HAS_HARDWARE_RST define and wire RST pin for a true hardware reset. */
void LCD_SoftReset(void)
{
    LCD_WriteCmd(0x01);   /* SWRESET, works on ILI9341/9325/HX8347/etc */
    HAL_Delay(150);
}

/* Same ID smoke test as before, just over the 8-bit bus now.
 * Bus/CS/RS wiring is correct if this returns something other than
 * 0x00 or 0xFF. Tell me the returned value and I'll match the exact
 * init sequence to your controller. */
uint32_t LCD_ReadID(void)
{
    uint8_t id;

    LCD_WriteCmd(0xD3);            /* ILI9341-style extended read ID */
    (void)LCD_ReadData8();         /* dummy */
    (void)LCD_ReadData8();         /* manufacturer, usually 0x00 */
    id = LCD_ReadData8();          /* expect 0x93 for ILI9341 */
    if (id == 0x93)
    {
        uint8_t id_low = LCD_ReadData8();
        return ((uint32_t)id << 8) | id_low;
    }

    LCD_WriteCmd(0x00);            /* classic register 0x0000 read (ILI9325 etc) */
    id = LCD_ReadData8();
    return id;
}

static void ILI9341_MinimalInit8(void)
{
    LCD_SoftReset();

    LCD_WriteCmd(0x11);            /* sleep out */
    HAL_Delay(120);

    LCD_WriteCmd(0x3A);            /* pixel format */
    LCD_WriteData8(0x55);          /* 16bpp RGB565, sent as 2 bytes over 8-bit bus */

    LCD_WriteCmd(0x36);            /* memory access control */
    LCD_WriteData8(0x48);

    LCD_WriteCmd(0x29);            /* display ON */
    HAL_Delay(20);
}

static void ILI9341_SetWindow8(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    LCD_WriteCmd(0x2A);
    LCD_WriteData8(x0 >> 8); LCD_WriteData8(x0 & 0xFF);
    LCD_WriteData8(x1 >> 8); LCD_WriteData8(x1 & 0xFF);

    LCD_WriteCmd(0x2B);
    LCD_WriteData8(y0 >> 8); LCD_WriteData8(y0 & 0xFF);
    LCD_WriteData8(y1 >> 8); LCD_WriteData8(y1 & 0xFF);

    LCD_WriteCmd(0x2C);
}

void LCD_FillTest(void)
{
    ILI9341_MinimalInit8();

    const uint16_t WIDTH = 240;
    const uint16_t HEIGHT = 320;
    uint16_t colors[3] = { 0xF800, 0x07E0, 0x001F }; /* red, green, blue */

    for (int c = 0; c < 3; c++)
    {
        ILI9341_SetWindow8(0, 0, WIDTH - 1, HEIGHT - 1);
        for (uint32_t i = 0; i < (uint32_t)WIDTH * HEIGHT; i++)
        {
            /* 16-bit color sent as two 8-bit bus writes (high byte, low byte) */
            LCD_WriteData8(colors[c] >> 8);
            LCD_WriteData8(colors[c] & 0xFF);
        }
        HAL_Delay(500);
    }
}
