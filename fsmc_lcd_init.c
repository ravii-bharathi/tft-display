#include "fsmc_lcd_init.h"

/* Forward declarations */
static void FSMC_GPIO_Init(void);
static void FSMC_Bank1_Init(void);

/**
 * @brief Initialize GPIO pins for FSMC LCD interface
 * 
 * Configuration for STM32F407VET with typical TFT LCD module:
 * - Port D: D0-D7 (8-bit data), D11 (NOE), D12 (NWE), D13 (NE1/CS)
 * - Port F: A0-A5 (address lines)
 * - Port G: A10-A15 + A16 (address lines, A16 used as RS)
 * 
 * NOTE: Verify pin assignments match your specific board schematic
 * If using different pins, modify GPIO_PIN and GPIO_Port definitions accordingly
 */
static void FSMC_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* Enable GPIO clocks */
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_GPIOE_CLK_ENABLE();
    __HAL_RCC_GPIOF_CLK_ENABLE();
    __HAL_RCC_GPIOG_CLK_ENABLE();

    /* Configure Port D - Data Lines (D0-D7) + Control Signals */
    GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 |
                          GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7 |
                          GPIO_PIN_11 | GPIO_PIN_12 | GPIO_PIN_13;  /* D0-D7, NOE, NWE, NE1 */
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;        /* Alternate function push-pull */
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF12_FSMC;    /* FSMC alternate function */
    HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

    /* Configure Port E - Additional control/address (optional) */
    /* E2, E3, E4 can be used for additional signals if needed */
    /* For standard configuration, this can be left empty or configured for future use */

    /* Configure Port F - Address Lines A0-A5 */
    GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 |
                          GPIO_PIN_4 | GPIO_PIN_5;  /* A0-A5 */
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF12_FSMC;
    HAL_GPIO_Init(GPIOF, &GPIO_InitStruct);

    /* Configure Port G - Address Lines A10-A15, A16 (RS) */
    GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 |
                          GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_9 | GPIO_PIN_10 |
                          GPIO_PIN_11 | GPIO_PIN_12 | GPIO_PIN_13;  /* A10-A15, A16 */
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF12_FSMC;
    HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);
}

/**
 * @brief Initialize FSMC Bank1 for 8-bit LCD access
 * 
 * Timing parameters optimized for:
 * - STM32F407 with 84 MHz FSMC clock
 * - Common 8-bit parallel LCD modules (ILI9341, ILI9325, etc.)
 * 
 * These are conservative timings that work with most modules.
 * For faster operation, reduce timings based on your LCD datasheet.
 * 
 * Timing breakdown:
 * - Address setup: 1 cycle (11.9 ns @ 84MHz)
 * - Address hold: 1 cycle
 * - Write pulse: 3 cycles (35.7 ns)
 * - Read pulse: 3 cycles
 * - Data setup: 1 cycle
 * - Data hold: 2 cycles
 * - Access time: 4 cycles (47.6 ns)
 */
static void FSMC_Bank1_Init(void)
{
    FSMC_NORSRAM_HandleTypeDef fsmc_handle = {0};
    FSMC_NORSRAM_TimingTypeDef timing = {0};

    /* Configure timing for asynchronous 8-bit access */
    timing.AddressSetupTime = 1;      /* Address setup time in cycles */
    timing.AddressHoldTime = 1;       /* Address hold time in cycles */
    timing.DataSetupTime = 2;         /* Data setup time in cycles (minimum 2) */
    timing.DataHoldTime = 2;          /* Data hold time in cycles */
    timing.BusTurnAroundDuration = 1; /* Bus turnaround time */
    timing.CLKDivision = 2;           /* Clock division */
    timing.DataLatency = 2;           /* Data latency */
    timing.AccessMode = FSMC_ACCESS_MODE_A;  /* Access mode A */

    /* Initialize NORSRAM Bank1 (NE1) */
    fsmc_handle.Instance = FSMC_Bank1;
    fsmc_handle.Init.NSBank = FSMC_NORSRAM_BANK1;
    fsmc_handle.Init.DataAddressMux = FSMC_DATA_ADDRESS_MUX_DISABLE;
    fsmc_handle.Init.MemoryType = FSMC_MEMORY_TYPE_SRAM;
    fsmc_handle.Init.MemoryDataWidth = FSMC_NORSRAM_MEM_BUS_WIDTH_8;  /* 8-bit */
    fsmc_handle.Init.BurstAccessMode = FSMC_BURST_ACCESS_MODE_DISABLE;
    fsmc_handle.Init.WaitSignalPolarity = FSMC_WAIT_SIGNAL_POLARITY_LOW;
    fsmc_handle.Init.WrapMode = FSMC_WRAP_MODE_DISABLE;
    fsmc_handle.Init.WaitSignalActive = FSMC_WAIT_SIGNAL_ACTIVE_BEFORE_WAIT_STATE;
    fsmc_handle.Init.WriteOperation = FSMC_WRITE_OPERATION_ENABLE;
    fsmc_handle.Init.WaitSignal = FSMC_WAIT_SIGNAL_DISABLE;
    fsmc_handle.Init.ExtendedMode = FSMC_EXTENDED_MODE_DISABLE;
    fsmc_handle.Init.AsynchronousWait = FSMC_ASYNCHRONOUS_WAIT_DISABLE;
    fsmc_handle.Init.NBLSetupTime = 0;
    fsmc_handle.Init.HighFrequencyDivider = FSMC_HFDIV_DEFAULT;

    /* Initialize the FSMC */
    if (HAL_SRAM_Init(&fsmc_handle, &timing, &timing) != HAL_OK)
    {
        /* Initialization error - loop here for debugging */
        while(1);
    }
}

/**
 * @brief Main FSMC LCD initialization function
 * 
 * Performs the following:
 * 1. Enables FSMC peripheral clock
 * 2. Configures GPIO pins for FSMC signals
 * 3. Initializes FSMC Bank1 with appropriate timing
 * 
 * @return HAL_OK on success
 */
HAL_StatusTypeDef FSMC_LCD_Init(void)
{
    /* Enable FSMC clock */
    __HAL_RCC_FSMC_CLK_ENABLE();

    /* Initialize GPIO pins */
    FSMC_GPIO_Init();

    /* Initialize FSMC Bank1 */
    FSMC_Bank1_Init();

    return HAL_OK;
}
