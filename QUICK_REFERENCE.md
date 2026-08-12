# Quick Reference - TFT LCD + Touch Integration
## STM32F407VET FSMC Interface

---

## 🚀 Quick Start (3 Steps)

### Step 1: Add to main.c
```c
#include "fsmc_lcd_test.h"
#include "fsmc_lcd_init.h"
#include "touch_xpt2046.h"

int main(void)
{
    // Initialize LCD interface
    FSMC_LCD_Init();
    
    // Test LCD communication
    if (LCD_ReadID() != 0x9341) {
        Error_Handler();  // LCD not responding
    }
    
    // Initialize touch
    Touch_Init();
    
    // Ready to use!
    while(1) {
        // Your application code
    }
}
```

### Step 2: Use in Application
```c
// Display test
LCD_FillTest();

// Check if screen is touched
if (Touch_IsPressed()) {
    TouchPoint tp = Touch_Read();
    printf("Raw: X=%u Y=%u\r\n", tp.raw_x, tp.raw_y);
}

// Use calibrated coordinates
TouchCalibration cal;
Touch_CalibrationInit(&cal);
TouchPoint screen = Touch_ReadCalibrated(&cal);
printf("Screen: X=%u Y=%u\r\n", screen.raw_x, screen.raw_y);
```

### Step 3: Verify Pins Match Your Board
Edit defines in:
- `touch_xpt2046.h` - PA3, PA4, PA5, PA6, PA7
- `fsmc_lcd_init.c` - Ports D, F, G for FSMC signals

---

## 📍 Pin Assignments

### FSMC LCD (Port D, F, G)
```
Port D:  D0-D7 = Data lines (8-bit)
         D11   = NOE (output enable)
         D12   = NWE (write enable)  
         D13   = NE1 (chip select)

Port F:  A0-A5 = Address lines

Port G:  A10-A15 = Address lines
         A16     = RS (command/data select)
```

### Touch Controller (Port A)
```
PA3 = T_IRQ  (input)  - active-low during touch
PA4 = T_CS   (output) - chip select
PA5 = T_CLK  (output) - clock
PA6 = T_DIN  (output) - data to touch chip
PA7 = T_DO   (input)  - data from touch chip
```

---

## 🧪 Testing Checklist

- [ ] **LCD ID Test**
  ```c
  uint32_t id = LCD_ReadID();
  // Expected: 0x9341 for ILI9341
  ```

- [ ] **LCD Display Test**
  ```c
  LCD_FillTest();  // Red/Green/Blue pattern
  ```

- [ ] **Touch Detection Test**
  ```c
  if (Touch_IsPressed()) printf("Touched!\r\n");
  ```

- [ ] **Touch Coordinate Test**
  ```c
  TouchPoint tp = Touch_Read();
  printf("X=%u Y=%u\r\n", tp.raw_x, tp.raw_y);
  ```

- [ ] **Calibrated Touch Test**
  ```c
  TouchCalibration cal;
  Touch_CalibrationInit(&cal);
  TouchPoint screen = Touch_ReadCalibrated(&cal);
  ```

---

## 🔧 Troubleshooting

| Problem | Solution |
|---------|----------|
| LCD returns 0x00 or 0xFF | Check A16 (RS) connection - most common issue |
| Screen shows garbage | Increase FSMC timing in fsmc_lcd_init.c |
| Touch always 0x000 | Check PA4,PA5,PA6,PA7 connections |
| Touch not detected | Check PA3 (IRQ) connection |
| Coordinates wrong | Adjust scale_x/scale_y in Touch_CalibrationInit() |

---

## 📚 Documentation Files

| File | Contents |
|------|----------|
| `VERIFICATION_REPORT.md` | Original analysis of startup code |
| `IMPLEMENTATION_GUIDE.md` | Complete integration & troubleshooting guide |
| `CHANGES_SUMMARY.md` | Detailed implementation summary |
| `lcd_touch_init_example.c` | Usage examples with 5+ test functions |

---

## 🎯 File Listing

### Core Implementation
- ✅ `fsmc_lcd_init.h/c` - FSMC initialization (NEW)
- ✅ `fsmc_lcd_test.h/c` - LCD control (ENHANCED)
- ✅ `touch_xpt2046.h/c` - Touch interface (ENHANCED)

### Documentation
- ✅ `VERIFICATION_REPORT.md` - Analysis report
- ✅ `IMPLEMENTATION_GUIDE.md` - Integration guide
- ✅ `CHANGES_SUMMARY.md` - Change summary
- ✅ `QUICK_REFERENCE.md` - This file

### Examples
- ✅ `lcd_touch_init_example.c` - Usage examples

---

## 💡 Key Functions

### LCD Interface
```c
HAL_StatusTypeDef FSMC_LCD_Init(void)
    // Initialize FSMC and GPIO for LCD

uint32_t LCD_ReadID(void)
    // Read LCD controller ID (smoke test)

void LCD_WriteCmd(uint8_t cmd)
    // Write command byte

void LCD_WriteData8(uint8_t data)
    // Write data byte

void LCD_FillTest(void)
    // Fill screen with red/green/blue pattern

void LCD_HardReset(void)  // Optional, if enabled
    // Hardware reset of LCD (if RST pin wired)
```

### Touch Interface
```c
void Touch_Init(void)
    // Initialize touch GPIO pins

uint8_t Touch_IsPressed(void)
    // Check if screen is touched (cheap polling)

TouchPoint Touch_Read(void)
    // Read raw XY coordinates (0-4095)

void Touch_CalibrationInit(TouchCalibration *cal)
    // Initialize calibration with default mapping

TouchPoint Touch_ReadCalibrated(const TouchCalibration *cal)
    // Read with calibration applied (screen coordinates 0-239 x 0-319)
```

---

## ⚙️ Configuration

### Enable Hardware RST (Optional)
In `fsmc_lcd_test.h`:
```c
#define LCD_HAS_HARDWARE_RST 1
#define LCD_RST_Port   GPIOB  // Edit to your port
#define LCD_RST_Pin    GPIO_PIN_0  // Edit to your pin
```

### Adjust Touch Calibration
In `touch_xpt2046.c`, function `Touch_CalibrationInit()`:
```c
cal->scale_x = 240.0f / 4095.0f;   // Adjust X scale
cal->scale_y = 320.0f / 4095.0f;   // Adjust Y scale
cal->swapXY = 0;                    // Set to 1 if X/Y swapped
cal->invertX = 0;                   // Set to 1 to invert X
cal->invertY = 0;                   // Set to 1 to invert Y
```

### Adjust FSMC Timing
In `fsmc_lcd_init.c`, function `FSMC_Bank1_Init()`:
```c
timing.AddressSetupTime = 1;    // Increase if communication fails
timing.DataSetupTime = 2;       // (same)
timing.DataHoldTime = 2;        // (same)
```

---

## 📊 Architecture Overview

```
STM32F407VET
├── FSMC Peripheral (84 MHz)
│   ├── Bank1 NE1 (0x60000000)
│   ├── GPIO Port D (D0-D7, NOE, NWE, NE1)
│   ├── GPIO Port F (A0-A5)
│   └── GPIO Port G (A10-A15, A16/RS)
│
└── GPIO Interface
    ├── Port A PA3-PA7 (Touch SPI)
    └── Port B (Optional LCD RST)

ILI9341 LCD Module ← 8-bit FSMC Bus
├── D0-D7 (data)
├── A16 (RS select)
├── NOE (read enable)
├── NWE (write enable)
└── NE1 (chip select)

XPT2046 Touch Module ← GPIO SPI
├── PA3 (IRQ)
├── PA4 (CS)
├── PA5 (CLK)
├── PA6 (DIN)
└── PA7 (DO)
```

---

## ✅ Verification Checklist

Before deployment, verify:
- [ ] All pin connections physically verified
- [ ] Pin assignments in code match board schematic
- [ ] FSMC_LCD_Init() called during startup
- [ ] Touch_Init() called during startup
- [ ] LCD_ReadID() returns 0x9341
- [ ] LCD_FillTest() displays colors correctly
- [ ] Touch_IsPressed() detects screen presses
- [ ] Touch_Read() returns 0-4095 for X and Y
- [ ] Touch_ReadCalibrated() maps to screen coordinates
- [ ] All four screen corners are reachable by touch

---

## 🎓 Learning Resources

Each source file includes:
- Detailed comments explaining hardware interface
- Timing considerations and calculations
- Configuration options
- Integration examples

Recommended reading order:
1. This Quick Reference (you are here)
2. `IMPLEMENTATION_GUIDE.md` - For detailed integration steps
3. `lcd_touch_init_example.c` - For usage patterns
4. Source files - For implementation details

---

**Status:** ✅ All recommendations implemented and ready for integration!

For detailed troubleshooting, refer to IMPLEMENTATION_GUIDE.md

