#ifndef FSMC_LCD_TEST_H
#define FSMC_LCD_TEST_H

#include "stm32f4xx_hal.h"
#include "fsmc_lcd_init.h"

/* =====================================================================
 * FSMC LCD bus addressing - 8-BIT MODE
 * =====================================================================
 * CS is tied low on the module (always selected), so FSMC's NE output
 * doesn't need to be physically wired anywhere - we still pick a bank
 * in software, it just won't be gating anything on the LCD side.
 *
 * RS is wired to one FSMC address line (An). In 8-bit mode each address
 * step is 1 BYTE, so:
 *   command address = <bank base>
 *   data address    = <bank base> + (1 << n)
 *
 * Default below assumes RS -> A16 (matches the 16-bit mapping we used
 * earlier - the physical trace doesn't change, only the multiplier
 * does when going from 16-bit to 8-bit mode). Confirm with the ID-read
 * smoke test below; if you get 0x00/0xFF only, this is the first thing
 * to re-check.
 * ===================================================================*/
#define LCD_BANK_BASE     0x60000000UL   /* Bank1 NE1 - not physically wired, that's fine */
#define LCD_RS_BIT         16            /* RS -> A16 */

#define LCD_CMD_ADDR       ((uint32_t)LCD_BANK_BASE)
#define LCD_DATA_ADDR      ((uint32_t)(LCD_BANK_BASE + (1UL << LCD_RS_BIT)))

#define LCD_CMD    (*(__IO uint8_t *)LCD_CMD_ADDR)
#define LCD_DATA   (*(__IO uint8_t *)LCD_DATA_ADDR)

/* Optional: hardware RST pin for LCD (comment out if not used) */
/* #define LCD_HAS_HARDWARE_RST 1 */
#ifdef LCD_HAS_HARDWARE_RST
    #define LCD_RST_Port   GPIOB  /* EDIT: Change to your actual port */
    #define LCD_RST_Pin    GPIO_PIN_0  /* EDIT: Change to your actual pin */
    void LCD_HardReset(void);
#endif

void LCD_WriteCmd(uint8_t cmd);
void LCD_WriteData8(uint8_t data);
uint8_t LCD_ReadData8(void);
void LCD_SoftReset(void);
uint32_t LCD_ReadID(void);
void LCD_FillTest(void);

#endif /* FSMC_LCD_TEST_H */
