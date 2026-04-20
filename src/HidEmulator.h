#pragma once
#include <cstdint>

class HidEmulator {
public:
    HidEmulator();

    // Initialize USB HID keyboard device
    bool begin();

    // Send raw key (with modifier bits in high byte)
    bool sendKey(uint8_t modifiers, uint8_t key);

    // Send string (character by character)
    bool sendString(const char* str, int delayMs = 5);

    // Send special keys
    bool sendEnter();
    bool sendTab();
    bool sendBackspace();
    bool sendEscape();

    // Combo: modifier + key (press both, release)
    bool sendCombo(uint8_t mod, uint8_t key, int delayMs = 10);

    // Delay helper
    void delayMs(uint32_t ms);
    void releaseAll();

    // USB connected state
    bool isConnected() const;

    // Injection speed
    void setInjectSpeed(int ms) { m_injectSpeed = ms; }

private:
    int m_injectSpeed;

    // Convert ASCII char to USBHIDKeyboard keycode
    uint8_t asciiToKey(uint8_t c);
    // Send string via USBHIDKeyboard (uses Keyboard.write which handles ASCII mapping)
    void keyboardWrite(uint8_t c);
};