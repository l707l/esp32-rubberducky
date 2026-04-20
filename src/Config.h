#ifndef CONFIG_H
#define CONFIG_H

// ─── ESP32-S3 Pocket Board ───────────────────────────────────────────────────
// TFT 0.96" ST7735 80x160, 4 buttons, ESP32-S3

// ─── Buttons ──────────────────────────────────────────────────────────────────
#define BTN_UP_PIN     0
#define BTN_DOWN_PIN   47
#define BTN_OK_PIN     48
#define BTN_BACK_PIN   45

#define BTN_UP_STATE     0
#define BTN_DOWN_STATE   0
#define BTN_OK_STATE     0
#define BTN_BACK_STATE   0

#define BUTTON_DEBOUNCE_MS  150
#define BUTTON_HOLD_MS      800

// ─── Storage ─────────────────────────────────────────────────────────────────
#define USE_SD_CARD  false
#if USE_SD_CARD
#define SD_CS_PIN    21
#define SD_MOSI_PIN  38
#define SD_MISO_PIN  40
#define SD_SCK_PIN   39
#define PAYLOADS_DIR "/sd/payloads"
#else
#define PAYLOADS_DIR "/payloads"
#endif

// ─── LED ─────────────────────────────────────────────────────────────────────
#define LED_PIN  2

// ─── Defaults ────────────────────────────────────────────────────────────────
#define DEFAULT_INJECTION_SPEED  5
#define AUTO_RUN_ENABLED false

#endif // CONFIG_H
