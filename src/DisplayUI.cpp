#include "DisplayUI.h"
#include "Config.h"
#include <cstring>
#include <cstdio>

// TFT_GREY is not in standard TFT_eSPI - define it
#ifndef TFT_GREY
#define TFT_GREY 0x8410
#endif
#ifndef TFT_DARKGREY
#define TFT_DARKGREY 0x4208
#endif
#ifndef TFT_CYAN
#define TFT_CYAN 0x07FF
#endif
#ifndef TFT_MAGENTA
#define TFT_MAGENTA 0xF81F
#endif
#ifndef TFT_ORANGE
#define TFT_ORANGE 0xFC00
#endif
#ifndef TFT_PINK
#define TFT_PINK 0xF81F
#endif
#ifndef TFT_YELLOW
#define TFT_YELLOW 0xFFE0
#endif
#ifndef TFT_BLACK
#define TFT_BLACK 0x0000
#endif
#ifndef TFT_WHITE
#define TFT_WHITE 0xFFFF
#endif
#ifndef TFT_RED
#define TFT_RED 0xF800
#endif
#ifndef TFT_GREEN
#define TFT_GREEN 0x07E0
#endif
#ifndef TFT_BLUE
#define TFT_BLUE 0x001F
#endif

DisplayUI::DisplayUI() : m_init(false), m_currentScreen(Screen::Splash), m_brightness(200) {}

bool DisplayUI::init() {
    if (m_init) return true;

    m_tft.init();
    m_tft.setRotation(1);  // Landscape for 80x160 display
    m_tft.fillScreen(TFT_BLACK);
    m_tft.setTextSize(1);
    m_brightness = 200;
    m_init = true;
    return true;
}

void DisplayUI::showScreen(Screen s) {
    m_currentScreen = s;
    m_tft.fillScreen(TFT_BLACK);
}

// ─── Color helpers ────────────────────────────────────────────────────────────

uint16_t DisplayUI::rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

// ─── Screens ─────────────────────────────────────────────────────────────────

void DisplayUI::drawSplash(const char* version) {
    showScreen(Screen::Splash);
    m_tft.fillScreen(TFT_BLACK);

    // Title
    m_tft.setTextColor(TFT_GREEN, TFT_BLACK);
    m_tft.setTextDatum(TC_DATUM);
    m_tft.setTextSize(2);
    m_tft.drawString("RUBBERDUCKY", 40, 30);

    m_tft.setTextSize(1);
    m_tft.setTextColor(TFT_CYAN, TFT_BLACK);
    m_tft.drawString("ESP32-S3", 40, 55);

    m_tft.setTextColor(TFT_GREY, TFT_BLACK);
    m_tft.drawString(version, 40, 70);

    // USB icon
    drawIconUSB(30, 85, false);

    m_tft.setTextColor(TFT_WHITE, TFT_BLACK);
    m_tft.setTextDatum(TC_DATUM);
    m_tft.drawString("Listo", 40, 110);

    m_tft.setTextDatum(TL_DATUM);
    m_tft.setTextColor(TFT_DARKGREY, TFT_BLACK);
    m_tft.drawString("[OK] Ejecutar  [^v] Menu", 5, 140);
}

void DisplayUI::drawMenu(PayloadEntry entries[], int count, int selected) {
    showScreen(Screen::Menu);
    m_tft.fillScreen(TFT_BLACK);

    drawHeader("== PAYLOADS ==");

    if (count == 0) {
        m_tft.setTextColor(TFT_RED, TFT_BLACK);
        m_tft.setTextDatum(TC_DATUM);
        m_tft.drawString("Sin payloads!", 40, 50);
        m_tft.setTextColor(TFT_GREY, TFT_BLACK);
        m_tft.drawString("Agrega archivos .txt", 40, 65);
        m_tft.drawString("en /payloads via SPIFFS", 40, 77);
        drawFooter("[OK] Run", "[<-] Info");
        return;
    }

    // Show up to 6 items (80px height, 12px per item + header)
    const int itemH = 14;
    const int startY = 18;
    const int visible = 7;

    int scrollOff = 0;
    if (selected > 2) scrollOff = selected - 2;
    if (scrollOff + visible > count) scrollOff = max(0, count - visible);

    for (int i = 0; i < visible && (i + scrollOff) < count; i++) {
        int idx = i + scrollOff;
        int y = startY + i * itemH;
        bool isSelected = (idx == selected);

        if (isSelected) {
            m_tft.fillRect(1, y - 1, 78, itemH - 1, TFT_GREEN);
            m_tft.setTextColor(TFT_BLACK, TFT_GREEN);
        } else {
            m_tft.setTextColor(TFT_WHITE, TFT_BLACK);
        }

        char line[32];
        snprintf(line, sizeof(line), "%-12s", entries[idx].name);
        if (strlen(entries[idx].name) > 12) {
            line[10] = '.';
            line[11] = '.';
            line[12] = '.';
            line[13] = 0;
        }

        m_tft.setTextDatum(TL_DATUM);
        m_tft.drawString(line, 3, y + 2);

        // Size indicator
        if (isSelected) {
            char sizeStr[16];
            if (entries[idx].size < 1024) {
                snprintf(sizeStr, sizeof(sizeStr), "%d B", entries[idx].size);
            } else {
                snprintf(sizeStr, sizeof(sizeStr), "%d KB", entries[idx].size / 1024);
            }
            m_tft.setTextColor(TFT_DARKGREY, TFT_GREEN);
            m_tft.drawString(sizeStr, 55, y + 2);
            m_tft.setTextColor(TFT_BLACK, TFT_GREEN);
        }
    }

    // Scroll indicator
    if (count > visible) {
        int barX = 76;
        int barH = visible * itemH;
        int thumbH = max(4, barH * visible / count);
        int thumbY = startY + (selected * (barH - thumbH)) / max(1, count - 1);
        m_tft.drawRect(barX, startY, 3, barH, TFT_GREY);
        m_tft.fillRect(barX, thumbY, 3, thumbH, TFT_GREEN);
    }

    drawFooter("[OK] Run", "[<-] Info");
}

void DisplayUI::drawPayloadInfo(const PayloadEntry& entry, const char* preview, int previewLines) {
    showScreen(Screen::PayloadInfo);
    m_tft.fillScreen(TFT_BLACK);

    drawHeader(entry.name);

    // Info
    m_tft.setTextColor(TFT_CYAN, TFT_BLACK);
    m_tft.setTextDatum(TL_DATUM);
    m_tft.setTextSize(1);

    char sizeStr[32];
    if (entry.size < 1024) {
        snprintf(sizeStr, sizeof(sizeStr), "%d bytes", entry.size);
    } else {
        snprintf(sizeStr, sizeof(sizeStr), "%d KB", entry.size / 1024);
    }
    m_tft.drawString(sizeStr, 3, 18);

    // Preview lines
    m_tft.setTextColor(TFT_GREY, TFT_BLACK);
    if (preview && previewLines > 0) {
        int y = 28;
        for (int i = 0; i < previewLines && i < 8; i++) {
            // Truncate long lines
            int maxW = 75;
            char line[80];
            strncpy(line, preview, maxW);
            line[maxW] = 0;
            m_tft.drawString(line, 3, y);
            y += 12;
            // Move preview forward
            const char* next = strchr(preview, '\n');
            if (!next) break;
            preview = next + 1;
        }
    }

    drawFooter("[OK] Run", "[<-] Back");
}

void DisplayUI::drawRunning(const char* payloadName, int progress, int total,
                            const char* currentCmd, int cmdIndex) {
    if (m_currentScreen != Screen::Running) {
        showScreen(Screen::Running);
        m_tft.fillScreen(TFT_BLACK);
        drawHeader("== RUNNING ==");
    }

    // Name
    m_tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    m_tft.setTextDatum(TC_DATUM);
    m_tft.setTextSize(1);
    m_tft.drawString(payloadName, 40, 18);

    // Progress bar
    float pct = (total > 0) ? (float)progress / total * 100.0f : 0.0f;
    drawProgressBar(5, 30, 70, 10, pct, TFT_GREEN);

    // Progress text
    char progStr[24];
    snprintf(progStr, sizeof(progStr), "%d/%d  %d%%", progress, total, (int)pct);
    m_tft.setTextColor(TFT_CYAN, TFT_BLACK);
    m_tft.setTextDatum(TC_DATUM);
    m_tft.drawString(progStr, 40, 43);

    // Current command
    m_tft.setTextColor(TFT_WHITE, TFT_BLACK);
    m_tft.setTextDatum(TL_DATUM);
    if (currentCmd && currentCmd[0]) {
        char cmdDisp[20];
        snprintf(cmdDisp, sizeof(cmdDisp), "> %.15s", currentCmd);
        m_tft.drawString(cmdDisp, 3, 55);
    } else {
        m_tft.drawString("> ...", 3, 55);
    }

    // Command index
    m_tft.setTextColor(TFT_DARKGREY, TFT_BLACK);
    char idxStr[20];
    snprintf(idxStr, sizeof(idxStr), "cmd #%d", cmdIndex);
    m_tft.drawString(idxStr, 3, 68);

    // Animated USB icon (shows sending)
    drawIconUSB(55, 58, true);

    drawFooter("[OK] Cancel", "");
}

void DisplayUI::drawSettings(int injectSpeed, bool autoRun, int selected) {
    showScreen(Screen::Settings);
    m_tft.fillScreen(TFT_BLACK);
    drawHeader("== SETTINGS ==");

    const char* items[4] = {
        "Speed",
        "AutoRun",
        "Back",
        ""
    };
    char vals[4][16];
    snprintf(vals[0], sizeof(vals[0]), "%d ms", injectSpeed);
    snprintf(vals[1], sizeof(vals[1]), autoRun ? "ON" : "OFF");

    int y = 18;
    for (int i = 0; i < 2; i++) {
        if (i == selected) {
            m_tft.fillRect(1, y - 2, 78, 14, TFT_CYAN);
            m_tft.setTextColor(TFT_BLACK, TFT_CYAN);
        } else {
            m_tft.setTextColor(TFT_WHITE, TFT_BLACK);
        }
        m_tft.setTextDatum(TL_DATUM);
        m_tft.drawString(items[i], 3, y);
        if (vals[i][0]) {
            m_tft.setTextDatum(TR_DATUM);
            m_tft.drawString(vals[i], 77, y);
        }
        y += 16;
    }

    // Back button
    if (selected == 2) {
        m_tft.fillRect(25, y + 2, 30, 14, TFT_CYAN);
        m_tft.setTextColor(TFT_BLACK, TFT_CYAN);
    } else {
        m_tft.setTextColor(TFT_GREY, TFT_BLACK);
    }
    m_tft.setTextDatum(TC_DATUM);
    m_tft.drawString("[ Back ]", 40, y + 3);

    drawFooter("[^v] Change", "[OK] Select");
}

void DisplayUI::drawConnected(bool usbConnected) {
    showScreen(Screen::Connected);
    m_tft.fillScreen(TFT_BLACK);
    drawHeader("== USB ==");

    drawIconUSB(30, 50, usbConnected);

    m_tft.setTextColor(usbConnected ? TFT_GREEN : TFT_RED, TFT_BLACK);
    m_tft.setTextDatum(TC_DATUM);
    m_tft.drawString(usbConnected ? "CONECTADO" : "DESCONECTADO", 40, 85);

    m_tft.setTextColor(TFT_GREY, TFT_BLACK);
    m_tft.drawString(usbConnected ? "Listo para inyectar" : "Conecta a PC", 40, 100);

    drawFooter("", "[OK] Menu");
}

void DisplayUI::drawMessage(const char* title, const char* msg, uint32_t durationMs) {
    showScreen(Screen::Splash);
    m_tft.fillScreen(TFT_BLACK);

    m_tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    m_tft.setTextDatum(TC_DATUM);
    m_tft.setTextSize(2);
    m_tft.drawString(title, 40, 40);

    m_tft.setTextSize(1);
    m_tft.setTextColor(TFT_WHITE, TFT_BLACK);
    m_tft.drawString(msg, 40, 75);

    delay(durationMs);
}

void DisplayUI::drawProgressBar(int x, int y, int w, int h, float pct, uint16_t color) {
    m_tft.fillRect(x, y, w, h, TFT_DARKGREY);
    int fillW = (int)(pct * w / 100.0f);
    if (fillW > 0) m_tft.fillRect(x, y, fillW, h, color);
    m_tft.drawRect(x, y, w, h, TFT_WHITE);
}

// ─── Helpers ──────────────────────────────────────────────────────────────────

void DisplayUI::drawHeader(const char* title) {
    m_tft.fillRect(0, 0, 80, 14, rgb565(20, 40, 20));
    m_tft.setTextColor(TFT_GREEN, rgb565(20, 40, 20));
    m_tft.setTextDatum(TC_DATUM);
    m_tft.setTextSize(1);
    m_tft.drawString(title, 40, 2);
}

void DisplayUI::drawFooter(const char* left, const char* right) {
    m_tft.fillRect(0, 150, 80, 10, rgb565(20, 40, 20));
    m_tft.setTextColor(TFT_DARKGREY, rgb565(20, 40, 20));
    m_tft.setTextDatum(TL_DATUM);
    m_tft.setTextSize(1);
    if (left[0]) m_tft.drawString(left, 2, 151);
    if (right[0]) {
        m_tft.setTextDatum(TR_DATUM);
        m_tft.drawString(right, 78, 151);
    }
    m_tft.setTextDatum(TL_DATUM);
}

void DisplayUI::drawIconUSB(int x, int y, bool connected) {
    uint16_t col = connected ? TFT_GREEN : TFT_RED;
    // USB icon (simplified pixel art)
    m_tft.fillRect(x + 2, y, 8, 6, col);     // top bar
    m_tft.fillRect(x, y + 2, 12, 8, col);    // body
    m_tft.fillRect(x + 1, y + 6, 2, 3, col); // left pin
    m_tft.fillRect(x + 9, y + 6, 2, 3, col); // right pin
    m_tft.fillRect(x + 4, y + 10, 4, 3, col); // bottom connector
}

void DisplayUI::sleep() {
    // ST7735 Sleep In command (0x10)
    m_tft.writecommand(0x10);
}

void DisplayUI::wake() {
    // ST7735 Sleep Out command (0x11)
    m_tft.writecommand(0x11);
    delay(150);
    m_tft.fillScreen(TFT_BLACK);
}
