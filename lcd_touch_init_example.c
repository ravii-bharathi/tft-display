/**
 * @file lcd_touch_init_example.c
 * @brief Example initialization and testing code for TFT LCD + Touch on STM32F407VET
 * 
 * This file demonstrates how to properly initialize the FSMC LCD interface
 * and the XPT2046 touch controller for the ILI9341 display.
 * 
 * Use this as a reference in your main() or MX_Init function.
 */

#include "fsmc_lcd_test.h"
#include "fsmc_lcd_init.h"
#include "touch_xpt2046.h"

/**
 * @brief Complete initialization sequence for LCD and Touch
 * 
 * Order matters! Call functions in this order:
 * 1. FSMC_LCD_Init()     - Initializes FSMC and GPIO for LCD interface
 * 2. LCD_ReadID()        - Test that LCD responds (smoke test)
 * 3. Touch_Init()        - Initializes GPIO for touch pins
 * 4. Touch_CalibrationInit() - Set up basic touch calibration
 * 
 * @return 0 on success, -1 on failure
 */
int LCD_Touch_Init(void)
{
    uint32_t lcd_id;

    /* Step 1: Initialize FSMC for LCD interface
     * This configures GPIO pins and FSMC timing for 8-bit parallel access */
    if (FSMC_LCD_Init() != HAL_OK)
    {
        /* FSMC initialization failed - check GPIO/FSMC configuration */
        return -1;
    }

    /* Step 2: Test LCD communication (smoke test)
     * Run LCD_ReadID() first to verify the bus is properly connected
     * Expected return values:
     *   - 0x9341: ILI9341 controller (most common)
     *   - 0x9325: ILI9325 controller
     *   - 0x00 or 0xFF: Communication failure - check wiring
     * 
     * Debug tip: If you get 0x00/0xFF, the problem is likely:
     *   - Address line RS (A16) not properly wired
     *   - FSMC timing parameters too aggressive
     *   - Data bus lines not connected */
    lcd_id = LCD_ReadID();
    if (lcd_id == 0x00 || lcd_id == 0xFF)
    {
        /* LCD not responding - communication failure */
        /* TODO: Check FSMC GPIO wiring and timing parameters */
        return -1;
    }

    /* Step 3: Initialize touch screen GPIO
     * Configures PA3-PA7 as GPIO for SPI bit-banging interface */
    Touch_Init();

    /* Step 4: Initialize touch calibration with default identity mapping
     * This provides basic screen coordinate mapping from raw ADC values
     * For better accuracy, implement a 3-5 point calibration routine */
    TouchCalibration touch_cal;
    Touch_CalibrationInit(&touch_cal);

    /* Initialization complete */
    return 0;
}

/**
 * @brief Test LCD display by filling with colors
 * 
 * This function demonstrates writing to the LCD framebuffer.
 * It fills the screen with red, green, and blue for 500ms each.
 * 
 * This is a good smoke test to verify:
 * - FSMC data bus is working (all bits toggle)
 * - LCD controller responds to init commands
 * - Pixel format and window commands are correct
 */
void Test_LCD_Display(void)
{
    /* LCD_FillTest() is defined in fsmc_lcd_test.c
     * It initializes the ILI9341 and fills the screen with 3 colors */
    LCD_FillTest();
}

/**
 * @brief Test touch screen by polling raw coordinates
 * 
 * This demonstrates how to read raw touch coordinates.
 * Useful for:
 * 1. Verifying the touch hardware is working
 * 2. Collecting calibration points
 * 3. Debugging coordinate mapping
 * 
 * Expected behavior:
 * - raw_x and raw_y should be 0-4095
 * - Values should change smoothly when moving finger across screen
 * - All corners should be reachable (check min/max values during testing)
 */
void Test_Touch_Raw(void)
{
    TouchPoint tp;

    /* Poll touch indefinitely - press Ctrl+C in debugger to stop */
    while (1)
    {
        if (Touch_IsPressed())
        {
            /* Screen is being touched - read coordinates */
            tp = Touch_Read();

            /* Print raw values for debugging:
             * X and Y should both be in range 0-4095
             * If you only get values in a small range (e.g., 100-200),
             * the display is likely rotated - adjust scaling factors */
            printf("Touch Raw: X=%u Y=%u\r\n", tp.raw_x, tp.raw_y);

            HAL_Delay(50);  /* Debounce delay between reads */
        }
    }
}

/**
 * @brief Test touch screen with calibration applied
 * 
 * This reads touch coordinates and applies calibration to map
 * raw ADC values (0-4095) to screen coordinates (0-239 for X, 0-319 for Y).
 * 
 * Basic calibration assumes:
 * - Raw X range 0-4095 maps to screen 0-239
 * - Raw Y range 0-4095 maps to screen 0-319
 * - No rotation or inversion
 * 
 * For better accuracy:
 * 1. Collect raw coordinates at known screen positions (corners + center)
 * 2. Solve for linear transformation: screen_pos = raw_pos * scale + offset
 * 3. Update TouchCalibration structure with computed values
 */
void Test_Touch_Calibrated(void)
{
    TouchPoint tp;
    TouchCalibration cal;

    /* Initialize calibration with default identity mapping */
    Touch_CalibrationInit(&cal);

    /* TODO: For production, implement proper calibration:
     *   1. Display calibration points on screen (corners, center)
     *   2. Read raw coordinates when user taps each point
     *   3. Solve for scale and offset factors
     *   4. Update cal structure with computed values
     *   5. Save calibration to persistent storage (EEPROM/Flash) */

    while (1)
    {
        /* Read calibrated touch coordinates */
        tp = Touch_ReadCalibrated(&cal);

        if (tp.pressed)
        {
            /* Raw ADC coordinates have been scaled to screen coordinates (0-239 x 0-319) */
            printf("Touch Screen: X=%u Y=%u\r\n", tp.raw_x, tp.raw_y);

            HAL_Delay(50);
        }
    }
}

/**
 * @brief Complete integration test
 * 
 * This test sequence verifies everything is working:
 * 1. Display test pattern (verify FSMC and LCD controller)
 * 2. Touch read test (verify touch interface)
 * 3. Interactive test (tap and see coordinates)
 */
void Test_LCD_Touch_Complete(void)
{
    uint32_t lcd_id;
    TouchPoint tp;
    TouchCalibration cal;

    printf("=== LCD & Touch Test Sequence ===\r\n");

    /* Read and display LCD ID */
    lcd_id = LCD_ReadID();
    printf("LCD ID: 0x%04lX\r\n", lcd_id);

    if (lcd_id == 0x9341)
        printf("  -> ILI9341 controller detected\r\n");
    else if (lcd_id == 0x9325)
        printf("  -> ILI9325 controller detected\r\n");
    else if (lcd_id == 0x00 || lcd_id == 0xFF)
        printf("  -> ERROR: LCD not responding!\r\n");
    else
        printf("  -> Unknown controller: update init sequence\r\n");

    printf("\r\nDisplaying test pattern (R/G/B)...\r\n");
    LCD_FillTest();  /* Display red/green/blue for 500ms each */

    printf("\r\nTouch test - tap the screen 5 times:\r\n");
    Touch_CalibrationInit(&cal);

    for (int i = 0; i < 5; i++)
    {
        while (!Touch_IsPressed())
        {
            /* Wait for screen touch */
            HAL_Delay(10);
        }

        /* Read raw coordinates */
        tp = Touch_Read();
        printf("Touch %d: Raw X=%u Y=%u\r\n", i+1, tp.raw_x, tp.raw_y);

        /* Wait for finger release */
        while (Touch_IsPressed())
        {
            HAL_Delay(10);
        }

        HAL_Delay(500);  /* Debounce between taps */
    }

    printf("\r\n=== Tests Complete ===\r\n");
}

/* ============================================================================
 * RECOMMENDED USAGE IN main.c:
 * ============================================================================
 *
 * In your main() or MX_Init():
 *
 *   // Initialize LCD and Touch
 *   if (LCD_Touch_Init() != 0) {
 *       // Initialization failed - add error handling
 *       while(1);
 *   }
 *
 *   // Run basic display test
 *   Test_LCD_Display();
 *
 *   // Now you can use LCD and Touch in your application:
 *   // - LCD_WriteData8(color_byte) to write pixels
 *   // - Touch_ReadCalibrated(&cal) to get screen coordinates
 *
 * ============================================================================
 */
