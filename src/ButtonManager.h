#pragma once
#include <cstdint>

enum class Button {
    None,
    Up,
    Down,
    OK,
    Back,
    UpLong,
    DownLong,
    OKLong,
    BackLong
};

class ButtonManager {
public:
    ButtonManager();

    void init();

    // Read button (returns press, not hold)
    Button read();

    // Check if a button is currently held
    bool isHeld(Button btn);

    // Get raw analog value for debugging
    int rawValue(Button btn) const;

    // Update internal state (call in loop)
    void update();

private:
    int m_pinUp, m_pinDown, m_pinOK, m_pinBack;
    uint32_t m_lastUp, m_lastDown, m_lastOK, m_lastBack;
    uint32_t m_holdStartUp, m_holdStartDown, m_holdStartOK, m_holdStartBack;
    Button m_lastRead;
    uint32_t m_lastActivity;
};
