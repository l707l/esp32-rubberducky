// TFT_eSPI User Setup for ESP32-S3 Pocket Board + ST7735 0.96" 80x160
// Save this file as: lib/TFT_eSPI/User_Setup.h (PlatformIO will use this)
// OR use with USER_SETUP_FILE_OVERRIDE build flag

#ifndef USER_SETUP_H
#define USER_SETUP_H

// ─── Driver ───────────────────────────────────────────────────────────────────
#define ST7735_DRIVER
#define ST7735_GREENTAB160x80  // 160x80 BGR, inverted, 26 offset

// ─── Display Size ─────────────────────────────────────────────────────────────
#define TFT_WIDTH   80
#define TFT_HEIGHT  160

// ─── Pins (ESP32-S3 Pocket Board) ──────────────────────────────────────────
#define TFT_CS   10
#define TFT_DC    9
#define TFT_RST   8
#define TFT_MOSI 11
#define TFT_SCLK 12
#define TFT_MISO -1

// ─── Backlight ────────────────────────────────────────────────────────────────
#define TFT_BL    38
#define TFT_BL_ON 1

// ─── SPI ─────────────────────────────────────────────────────────────────────
#define SPI_FREQUENCY   40000000
#define SPI_READ_FREQUENCY 20000000

// ─── Color Mode ──────────────────────────────────────────────────────────────
#define TFT_RGB_ORDER TFT_BGR

// ─── Fonts ───────────────────────────────────────────────────────────────────
#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define LOAD_FONT6
#define LOAD_FONT7
#define LOAD_FONT8
#define SMOOTH_FONT

// ─── Orientation ──────────────────────────────────────────────────────────────
#define TFT_ROTATION 1  // Landscape

// ─── Performance ─────────────────────────────────────────────────────────────
#define SPI_TOUCH_ENABLED 0

#endif // USER_SETUP_H
