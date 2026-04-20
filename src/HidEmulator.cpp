#include "HidEmulator.h"
#include <USBHIDKeyboard.h>
#include <Arduino.h>

// Singleton keyboard instance
static USBHIDKeyboard Keyboard;

// ─── HidEmulator ─────────────────────────────────────────────────────────────

HidEmulator::HidEmulator() : m_injectSpeed(5) {}

bool HidEmulator::begin() {
    Keyboard.begin();
    delay(500);
    return true;
}

bool HidEmulator::isConnected() const {
    return true;  // USB initialized if begin() succeeded
}

bool HidEmulator::sendEnter() {
    Keyboard.write(KEY_RETURN);
    delay(m_injectSpeed);
    return true;
}

bool HidEmulator::sendTab() {
    Keyboard.write(KEY_TAB);
    delay(m_injectSpeed);
    return true;
}

bool HidEmulator::sendBackspace() {
    Keyboard.write(KEY_BACKSPACE);
    delay(m_injectSpeed);
    return true;
}

bool HidEmulator::sendEscape() {
    Keyboard.write(KEY_ESC);
    delay(m_injectSpeed);
    return true;
}

bool HidEmulator::sendCombo(uint8_t mod, uint8_t key, int delayMs) {
    if (mod & 0x01) Keyboard.press(KEY_LEFT_CTRL);
    if (mod & 0x02) Keyboard.press(KEY_LEFT_SHIFT);
    if (mod & 0x04) Keyboard.press(KEY_LEFT_ALT);
    if (mod & 0x08) Keyboard.press(KEY_LEFT_GUI);
    if (mod & 0x10) Keyboard.press(KEY_RIGHT_CTRL);
    if (mod & 0x20) Keyboard.press(KEY_RIGHT_SHIFT);
    if (mod & 0x40) Keyboard.press(KEY_RIGHT_ALT);
    if (mod & 0x80) Keyboard.press(KEY_RIGHT_GUI);

    Keyboard.press(key);
    delay(delayMs);
    Keyboard.release(key);

    if (mod & 0x01) Keyboard.release(KEY_LEFT_CTRL);
    if (mod & 0x02) Keyboard.release(KEY_LEFT_SHIFT);
    if (mod & 0x04) Keyboard.release(KEY_LEFT_ALT);
    if (mod & 0x08) Keyboard.release(KEY_LEFT_GUI);
    if (mod & 0x10) Keyboard.release(KEY_RIGHT_CTRL);
    if (mod & 0x20) Keyboard.release(KEY_RIGHT_SHIFT);
    if (mod & 0x40) Keyboard.release(KEY_RIGHT_ALT);
    if (mod & 0x80) Keyboard.release(KEY_RIGHT_GUI);

    delay(delayMs);
    return true;
}

bool HidEmulator::sendKey(uint8_t /*modifiers*/, uint8_t key) {
    Keyboard.press(key);
    delay(m_injectSpeed);
    Keyboard.release(key);
    delay(m_injectSpeed);
    return true;
}

bool HidEmulator::sendString(const char* str, int delayMs) {
    for (int i = 0; str[i]; i++) {
        uint8_t c = (uint8_t)str[i];
        if (c == '\n') {
            sendEnter();
            continue;
        }
        if (c == '\t') {
            sendTab();
            continue;
        }
        Keyboard.write(c);
        delay(delayMs);
    }
    return true;
}

void HidEmulator::delayMs(uint32_t ms) {
    delay(ms);
}

void HidEmulator::releaseAll() {
    Keyboard.releaseAll();
}