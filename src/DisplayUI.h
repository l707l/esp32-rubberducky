#pragma once
#include <TFT_eSPI.h>
#include "PayloadStore.h"

enum class Screen {
    Splash,
    Menu,
    PayloadInfo,
    Running,
    Settings,
    Connected
};

// ─── Display UI ───────────────────────────────────────────────────────────────

class DisplayUI {
public:
    DisplayUI();

    // Initialize TFT
    bool init();

    // Go to a screen
    void showScreen(Screen s);

    // ── Screens ──

    // Splash: boot logo
    void drawSplash(const char* version);

    // Menu: list payloads, selection highlighted
    void drawMenu(PayloadEntry entries[], int count, int selected);

    // Payload info: show name, size, first few lines
    void drawPayloadInfo(const PayloadEntry& entry, const char* preview, int previewLines);

    // Running: progress bar + current command being injected
    void drawRunning(const char* payloadName, int progress, int total,
                     const char* currentCmd, int cmdIndex);

    // Settings: injection speed, auto-run toggle
    void drawSettings(int injectSpeed, bool autoRun, int selected);

    // Connected indicator
    void drawConnected(bool usbConnected);

    // Show message overlay (temporary)
    void drawMessage(const char* title, const char* msg, uint32_t durationMs);

    // Progress helper
    void drawProgressBar(int x, int y, int w, int h, float pct, uint16_t color);

    // Cleanup / power save
    void sleep();
    void wake();

    TFT_eSPI& tft() { return m_tft; }

private:
    TFT_eSPI m_tft;
    bool m_init;
    Screen m_currentScreen;
    uint32_t m_brightness;

    void drawHeader(const char* title);
    void drawFooter(const char* left, const char* right);
    uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b);

    // Icons (pixel art-style helpers)
    void drawIconUSB(int x, int y, bool connected);
    void drawIconCard(int x, int y);
    void drawIconPlay(int x, int y);
};
