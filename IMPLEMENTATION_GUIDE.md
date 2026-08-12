# TFT Display Implementation Guide
## STM32F407VET - FSMC LCD Interface with XPT2046 Touch

---

## 📋 Files Overview

### New/Enhanced Files Created:

| File | Purpose | Status |
|------|---------|--------|
| `fsmc_lcd_init.h` | FSMC and GPIO initialization declarations | ✅ New |
| `fsmc_lcd_init.c` | FSMC and GPIO initialization implementation | ✅ New |
| `fsmc_lcd_test.h` | Enhanced with hardware RST support | ✅ Updated |
| `fsmc_lcd_test.c` | Enhanced with hardware RST and init | ✅ Updated |
| `touch_xpt2046.h` | Enhanced with GPIO init and calibration | ✅ Updated |
| `touch_xpt2046.c` | Enhanced with GPIO init and calibration | ✅ Updated |
| `lcd_touch_init_example.c` | Complete usage examples and tests | ✅ New |

---

## 🚀 Implementation Steps

### Step 1: Include Headers in Your Project

Add these includes to your main project files that need LCD/Touch functionality:

```c
#include "fsmc_lcd_test.h"
#include "fsmc_lcd_init.h"
#include "touch_xpt2046.h"
```

### Step 2: Verify GPIO Pin Assignments

**LCD FSMC Interface** (in `fsmc_lcd_init.c`):
- Port D: Data lines D0-D7, Control signals (NOE, NWE, NE1)
- Port F: Address lines A0-A5
- Port G: Address lines A10-A15, A16 (RS command/data select)

**Touch Interface** (in `touch_xpt2046.h`):
```c
#define TP_SCK_Port   GPIOA  // PA5
#define TP_CS_Port    GPIOA  // PA4
#define TP_DIN_Port   GPIOA  // PA6
#define TP_DOUT_Port  GPIOA  // PA7
#define TP_IRQ_Port   GPIOA  // PA3
```

**If your board uses different pins:**
- Edit `touch_xpt2046.h` and update the `#define` statements
- Edit `fsmc_lcd_init.c` GPIO configuration to match your board's layout

### Step 3: Hardware Setup Verification

Before running code, verify all connections:

**LCD FSMC Interface:**
- [ ] All data lines (D0-D7) connected
- [ ] Address line A16 connected to RS (command/data select)
- [ ] NWE (write enable) connected
- [ ] NOE (output enable) connected
- [ ] NE1 (chip select) connected (may not need to be wired if CS is tied low on module)
- [ ] VSS and VDD properly connected
- [ ] Backlight LED+ and LED- connected (with current limiting resistor)

**Touch Interface:**
- [ ] PA3 connected to T_IRQ (interrupt request pin)
- [ ] PA4 connected to T_CS (chip select)
- [ ] PA5 connected to T_CLK (clock)
- [ ] PA6 connected to T_DIN (data input to touch chip)
- [ ] PA7 connected to T_DO (data output from touch chip)

**Optional Hardware Enhancement:**
- [ ] Hardware RST pin: Wire GPIO (e.g., PB0) to LCD's RST pin for more reliable reset
  - If used, uncomment `#define LCD_HAS_HARDWARE_RST 1` in `fsmc_lcd_test.h`
  - Update `LCD_RST_Port` and `LCD_RST_Pin` to match your GPIO

### Step 4: Initialize in main()

Add this initialization code early in your main() or system initialization:

```c
int main(void)
{
    // ... existing HAL/system initialization ...

    // Initialize LCD and Touch interface
    if (FSMC_LCD_Init() != HAL_OK)
    {
        // FSMC initialization failed
        Error_Handler();
    }

    // Initialize touch controller GPIO
    Touch_Init();

    // Verify LCD is responding
    uint32_t lcd_id = LCD_ReadID();
    if (lcd_id == 0x00 || lcd_id == 0xFF)
    {
        // LCD not responding - check wiring
        Error_Handler();
    }

    // ... rest of application code ...
}
```

---

## 🧪 Testing Sequence

Follow this step-by-step testing to isolate and identify any issues:

### Test 1: LCD Communication (Smoke Test)

```c
void Test_LCD_ID(void)
{
    uint32_t id = LCD_ReadID();
    
    // Expected results:
    // 0x9341 = ILI9341 (most common)
    // 0x9325 = ILI9325
    // 0x00 or 0xFF = Communication error
    
    printf("LCD ID: 0x%04lX\r\n", id);
    
    if (id == 0x9341) {
        printf("SUCCESS: ILI9341 detected\r\n");
    } else if (id == 0x00 || id == 0xFF) {
        printf("ERROR: LCD not responding - check FSMC wiring\r\n");
    }
}
```

**What to Check if Test Fails:**
- RS (A16) pin connection - most common issue
- FSMC timing parameters - try increasing delays in `fsmc_lcd_init.c`
- Data bus connections (D0-D7)
- Control signals (NWE, NOE)

### Test 2: LCD Display Test Pattern

```c
void Test_LCD_Display(void)
{
    // Fills screen with red, green, blue in sequence
    LCD_FillTest();
}
```

**Expected Result:** Screen cycles through red → green → blue → red (500ms each)

**If Test Fails:**
- Display stays blank/unchanged: Check init sequence or timing
- Wrong colors displayed: Check color encoding (RGB565) or byte ordering
- Screen partially works: Possible bad connections on data lines

### Test 3: Touch Detection

```c
void Test_Touch_IRQ(void)
{
    printf("Press and hold the screen...\r\n");
    
    for (int i = 0; i < 100; i++)
    {
        if (Touch_IsPressed())
            printf("Touch detected!\r\n");
        
        HAL_Delay(100);
    }
}
```

**Expected Result:** "Touch detected!" appears when screen is pressed

**If Test Fails:**
- No detection: Check PA3 (IRQ) connection
- Always detecting: PA3 pull-up issue or touch chip not responding

### Test 4: Touch Raw Coordinate Read

```c
void Test_Touch_Raw(void)
{
    while (1)
    {
        if (Touch_IsPressed())
        {
            TouchPoint tp = Touch_Read();
            printf("Raw: X=%u Y=%u\r\n", tp.raw_x, tp.raw_y);
            HAL_Delay(50);
        }
    }
}
```

**Expected Result:**
- raw_x and raw_y values in range 0-4095
- Values change smoothly as you move finger around
- All screen corners are reachable

**If Test Fails:**
- Always returns 0x000: SPI communication error - check PA4,PA5,PA6,PA7
- Same value regardless of touch position: SCK or DIN not connected properly
- Values don't reach corners: Calibration needed (expected behavior)

### Test 5: Touch Calibration

```c
void Test_Touch_Calibrated(void)
{
    TouchCalibration cal;
    Touch_CalibrationInit(&cal);
    
    while (1)
    {
        TouchPoint tp = Touch_ReadCalibrated(&cal);
        if (tp.pressed)
        {
            printf("Screen: X=%u Y=%u\r\n", tp.raw_x, tp.raw_y);
            HAL_Delay(50);
        }
    }
}
```

**Expected Result:**
- Tapping top-left corner → X ≈ 0, Y ≈ 0
- Tapping bottom-right corner → X ≈ 239, Y ≈ 319
- Tapping center → X ≈ 120, Y ≈ 160

**If Results Are Off:**
- All coordinates are too high/low: Adjust `scale_x` and `scale_y` in `Touch_CalibrationInit()`
- X and Y are swapped: Set `cal.swapXY = 1`
- Coordinates are inverted: Set `cal.invertX = 1` or `cal.invertY = 1`

---

## 🔧 Troubleshooting Guide

### LCD Shows Nothing (Blank Screen)

1. **Check Power:**
   - Verify VDD and VSS are properly connected
   - Check backlight is powered (LED+ and LED- connections)

2. **Run LCD_ReadID() test:**
   - If returns 0x00 or 0xFF: FSMC communication failure
   - Check A16 (RS) connection - this is the most common issue

3. **Increase FSMC Timing:**
   - Edit `fsmc_lcd_init.c`: increase `AddressSetupTime`, `DataSetupTime`, `DataHoldTime`
   - Boards with long traces or many components need longer timing

4. **Check GPIO Pins:**
   - Verify D0-D7, NOE, NWE connected
   - Use scope to verify FSMC signals are toggling when LCD commands are sent

### Touch Not Responding

1. **Check PA3 (IRQ):**
   - Verify connection from touch module's T_IRQ to PA3
   - Should be low (active) when screen is pressed

2. **Check SPI pins:**
   - PA4 (CS): Should toggle high/low during read
   - PA5 (SCK): Should see clock pulses during read
   - PA6 (DIN): Should toggle with command bits
   - PA7 (DOUT): Should toggle with response bits

3. **Verify Touch_Init() is called:**
   - GPIO configuration happens in `Touch_GPIO_Init()`
   - Must be called before `Touch_Read()`

### Touch Coordinates Are Wrong

1. **Verify Raw Coordinates First:**
   - Run `Test_Touch_Raw()` - ensure values span 0-4095 range
   - Tap all screen corners and note min/max values

2. **Adjust Calibration:**
   - If raw X maxes out at 3000 (instead of 4095):
     - `cal.scale_x = 240.0f / 3000.0f`
   - If coordinates are swapped:
     - Set `cal.swapXY = 1` in `Touch_CalibrationInit()`
   - If inverted:
     - Set `cal.invertX = 1` or `cal.invertY = 1`

3. **Implement Proper Calibration:**
   - Current code provides basic linear mapping
   - For production, collect 3-5 calibration points and solve for accurate transformation

---

## 📊 Pin Assignment Summary

### FSMC LCD Interface (Bank1 NE1)
```
Port D:  D0-D7     (data lines)
         D11       (NOE - output enable)
         D12       (NWE - write enable)
         D13       (NE1 - chip select)
Port F:  A0-A5     (address lines)
Port G:  A10-A15   (address lines)
         A16       (RS - command/data select)
```

### Touch Interface
```
Port A:  PA3       (T_IRQ - interrupt input, active-low)
         PA4       (T_CS - chip select output)
         PA5       (T_SCK - clock output)
         PA6       (T_DIN - data input output)
         PA7       (T_DOUT - data output input)
```

### Optional Hardware RST (if enabled)
```
Default: PB0 (configurable in fsmc_lcd_test.h)
```

---

## ✅ Checklist for Integration

- [ ] All header files included in project
- [ ] Pin assignments verified against board schematic
- [ ] `FSMC_LCD_Init()` called in initialization
- [ ] `Touch_Init()` called in initialization
- [ ] `LCD_ReadID()` smoke test shows 0x9341 or similar
- [ ] `LCD_FillTest()` displays RGB test pattern
- [ ] `Touch_IsPressed()` detects screen presses
- [ ] `Touch_Read()` returns reasonable raw coordinates
- [ ] `Touch_ReadCalibrated()` maps to screen coordinates correctly
- [ ] Error handling added for failed initializations
- [ ] Tested with actual LCD module

---

## 🎯 Next Steps

1. **Integrate into Your Application:**
   - Add LCD write functions for your specific needs (draw lines, text, etc.)
   - Add touch event handlers (button presses, etc.)

2. **Performance Optimization:**
   - Current code uses software SPI for touch - consider hardware SPI for faster reads
   - Implement DMA for LCD writes if needed

3. **Production Hardening:**
   - Implement touch calibration storage (EEPROM/Flash)
   - Add error recovery and watchdog timing
   - Implement display rotation support

4. **Extended Features:**
   - Add orientation detection
   - Implement multi-touch averaging
   - Add display contrast/brightness control

---

## 📚 Reference Files

- `fsmc_lcd_init.c/h` - FSMC and GPIO initialization
- `fsmc_lcd_test.c/h` - LCD read/write commands and tests
- `touch_xpt2046.c/h` - Touch controller interface
- `lcd_touch_init_example.c` - Complete usage examples

All files include detailed comments explaining the hardware interface, timing considerations, and configuration options.

