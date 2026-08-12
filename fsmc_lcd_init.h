#ifndef FSMC_LCD_INIT_H
#define FSMC_LCD_INIT_H

#include "stm32f4xx_hal.h"

/**
 * @brief Initialize FSMC for 8-bit LCD interface (ILI9341)
 * 
 * Configuration Details:
 * - Bank1 NE1 at base address 0x60000000
 * - 8-bit data width
 * - RS signal on A16 address line
 * - Address setup/hold, data setup/hold, access time optimized for common LCDs
 * 
 * GPIO Usage (typical STM32F407 configuration):
 * Port D: D0-D7 (data lines), D11 (NOE), D12 (NWE), D13 (NE1)
 * Port E: E3 (NE1 alternate), E5 (NWE alternate)
 * Port F: A0-A5 (address), A6-A9
 * Port G: A10-A15 (including A16 for RS)
 * 
 * Timing assumes 84MHz FSMC clock (STM32F407 typical)
 * For different boards, adjust timing parameters in the init function
 * 
 * @return HAL_OK on success, HAL_ERROR if configuration failed
 */
HAL_StatusTypeDef FSMC_LCD_Init(void);

#endif /* FSMC_LCD_INIT_H */
