#include "ButtonManager.h"
#include "Config.h"
#include <Arduino.h>

ButtonManager::ButtonManager()
    : m_pinUp(BTN_UP_PIN), m_pinDown(BTN_DOWN_PIN)
    , m_pinOK(BTN_OK_PIN), m_pinBack(BTN_BACK_PIN)
    , m_lastUp(0), m_lastDown(0), m_lastOK(0), m_lastBack(0)
    , m_holdStartUp(0), m_holdStartDown(0), m_holdStartOK(0), m_holdStartBack(0)
    , m_lastRead(Button::None), m_lastActivity(0)
{}

void ButtonManager::init() {
    pinMode(m_pinUp, INPUT_PULLUP);
    pinMode(m_pinDown, INPUT_PULLUP);
    pinMode(m_pinOK, INPUT_PULLUP);
    pinMode(m_pinBack, INPUT_PULLUP);
}

Button ButtonManager::read() {
    update();
    Button btn = m_lastRead;
    m_lastRead = Button::None;
    return btn;
}

bool ButtonManager::isHeld(Button btn) {
    switch (btn) {
        case Button::Up:    return digitalRead(m_pinUp) == BTN_UP_STATE;
        case Button::Down:  return digitalRead(m_pinDown) == BTN_DOWN_STATE;
        case Button::OK:    return digitalRead(m_pinOK) == BTN_OK_STATE;
        case Button::Back:  return digitalRead(m_pinBack) == BTN_BACK_STATE;
        default: return false;
    }
}

int ButtonManager::rawValue(Button btn) const {
    switch (btn) {
        case Button::Up:    return digitalRead(m_pinUp);
        case Button::Down:  return digitalRead(m_pinDown);
        case Button::OK:    return digitalRead(m_pinOK);
        case Button::Back:  return digitalRead(m_pinBack);
        default: return -1;
    }
}

void ButtonManager::update() {
    uint32_t now = millis();

    if (m_lastRead != Button::None) return;  // debounce: one button per read

    bool up    = digitalRead(m_pinUp)    == BTN_UP_STATE;
    bool down  = digitalRead(m_pinDown)  == BTN_DOWN_STATE;
    bool ok    = digitalRead(m_pinOK)    == BTN_OK_STATE;
    bool back  = digitalRead(m_pinBack)  == BTN_BACK_STATE;

    if (up && (now - m_lastUp > BUTTON_DEBOUNCE_MS)) {
        m_lastRead = Button::Up;
        m_lastUp = now;
        m_lastActivity = now;
    } else if (down && (now - m_lastDown > BUTTON_DEBOUNCE_MS)) {
        m_lastRead = Button::Down;
        m_lastDown = now;
        m_lastActivity = now;
    } else if (ok && (now - m_lastOK > BUTTON_DEBOUNCE_MS)) {
        m_lastRead = Button::OK;
        m_lastOK = now;
        m_lastActivity = now;
    } else if (back && (now - m_lastBack > BUTTON_DEBOUNCE_MS)) {
        m_lastRead = Button::Back;
        m_lastBack = now;
        m_lastActivity = now;
    }
}
