#include <Arduino.h>
#include "Config.h"
#include "DuckyParser.h"
#include "HidEmulator.h"
#include "PayloadStore.h"
#include "DisplayUI.h"
#include "ButtonManager.h"
#include <USBHIDKeyboard.h>

// ─── USBHIDKeyboard consumer page keycodes ─────────────────────────────────────
// These match the USBHIDKeyboard library's keycode definitions

#define CK_ENTER    0xB0  // Consumer Return
#define CK_ESC      0xB1  // Consumer Escape
#define CK_BACKSP   0xB2  // Consumer Backspace
#define CK_TAB      0xB3  // Consumer Tab
#define CK_F1       0xC2
#define CK_F2       0xC3
#define CK_F3       0xC4
#define CK_F4       0xC5
#define CK_F5       0xC6
#define CK_F6       0xC7
#define CK_F7       0xC8
#define CK_F8       0xC9
#define CK_F9       0xCA
#define CK_F10      0xCB
#define CK_F11      0xCC
#define CK_F12      0xCD
#define CK_UP       0xDA  // Consumer Volume Up (also arrow up)
#define CK_DOWN     0xD9  // Consumer Volume Down (also arrow down)
#define CK_LEFT     0xD8  // Consumer Back (also arrow left)
#define CK_RIGHT    0xD7  // Consumer Forward (also arrow right)
#define CK_INSERT   0xD1
#define CK_DELETE   0xD4
#define CK_PAGEUP   0xD3
#define CK_PAGEDOWN 0xD6
#define CK_HOME     0xD2
#define CK_END      0xD5
#define CK_CAPSLOCK 0xC1
#define CK_PRINTSCR 0xF0

// Modifier constants for sendCombo
#define MOD_LCTRL   0x01
#define MOD_LSHIFT  0x02
#define MOD_LALT    0x04
#define MOD_LGUI    0x08

// ─── State Machine ────────────────────────────────────────────────────────────

enum class State {
    Splash,
    Menu,
    Running,
    Settings,
    Finished
};

// ─── Globals ──────────────────────────────────────────────────────────────────
DisplayUI    ui;
PayloadStore store;
ButtonManager buttons;
DuckyParser  parser;
HidEmulator  hid;

static State state = State::Splash;

// Menu state
static PayloadEntry g_entries[32];
static int g_count = 0;
static int g_selected = 0;

// Running state
static bool g_running = false;
static int g_cmdIndex = 0;
static int g_totalCmds = 0;

// Settings
static int g_injectSpeed = 5;
static bool g_autoRun = false;
static int g_settingsIdx = 0;

// ─── Forward declarations ──────────────────────────────────────────────────────
State handleMenu(Button btn);
State handleSettings(Button btn);
void runPayload(const PayloadEntry& entry);
void executeCommand(const DuckyCommand& cmd);
uint8_t parseKeyFromString(const char* str);
void refreshPayloadList();

// ─── Arduino Setup ───────────────────────────────────────────────────────────

void setup() {
    Serial.begin(115200);
    delay(500);

    buttons.init();
    ui.init();
    store.begin();
    hid.begin();

    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);

    ui.drawSplash("v1.0.0");
    delay(1500);

    refreshPayloadList();
    state = State::Menu;
    ui.drawMenu(g_entries, g_count, g_selected);
}

void loop() {
    Button btn = buttons.read();

    switch (state) {
        case State::Splash:
            state = State::Menu;
            refreshPayloadList();
            break;

        case State::Menu:
            state = handleMenu(btn);
            break;

        case State::Running:
            if (btn == Button::Back || btn == Button::OK) {
                g_running = false;
                hid.releaseAll();
                ui.drawMessage("CANCELADO", "Ejecucion detenida", 1500);
                digitalWrite(LED_PIN, LOW);
                state = State::Menu;
                refreshPayloadList();
            }
            break;

        case State::Settings:
            state = handleSettings(btn);
            break;

        case State::Finished:
            ui.drawMessage("LISTO!", "Payload completado", 2000);
            state = State::Menu;
            refreshPayloadList();
            break;
    }

    delay(20);
}

// ─── Menu ─────────────────────────────────────────────────────────────────────

State handleMenu(Button btn) {
    switch (btn) {
        case Button::Up:
            g_selected = (g_selected - 1 + max(1, g_count)) % max(1, g_count);
            ui.drawMenu(g_entries, g_count, g_selected);
            break;
        case Button::Down:
            g_selected = (g_selected + 1) % max(1, g_count);
            ui.drawMenu(g_entries, g_count, g_selected);
            break;
        case Button::OK:
            if (g_count > 0) {
                runPayload(g_entries[g_selected]);
                return State::Running;
            }
            break;
        case Button::Back:
            return State::Settings;
        default:
            break;
    }
    return State::Menu;
}

State handleSettings(Button btn) {
    switch (btn) {
        case Button::Up:
            g_settingsIdx = (g_settingsIdx + 2) % 3;
            ui.drawSettings(g_injectSpeed, g_autoRun, g_settingsIdx);
            break;
        case Button::Down:
            g_settingsIdx = (g_settingsIdx + 1) % 3;
            ui.drawSettings(g_injectSpeed, g_autoRun, g_settingsIdx);
            break;
        case Button::OK:
            if (g_settingsIdx == 0) {
                g_injectSpeed = (g_injectSpeed >= 20) ? 1 : g_injectSpeed + 3;
                hid.setInjectSpeed(g_injectSpeed);
            } else if (g_settingsIdx == 1) {
                g_autoRun = !g_autoRun;
            } else if (g_settingsIdx == 2) {
                ui.drawMenu(g_entries, g_count, g_selected);
                return State::Menu;
            }
            ui.drawSettings(g_injectSpeed, g_autoRun, g_settingsIdx);
            break;
        case Button::Back:
            ui.drawMenu(g_entries, g_count, g_selected);
            return State::Menu;
        default:
            break;
    }
    return State::Settings;
}

// ─── Payload Runner ──────────────────────────────────────────────────────────

void runPayload(const PayloadEntry& entry) {
    size_t scriptSize = 0;
    char* script = store.loadPayload(entry.filepath, &scriptSize);
    if (!script) {
        ui.drawMessage("ERROR", "No se pudo cargar", 2000);
        return;
    }

    parser.clear();
    int cmdCount = parser.parse(script, scriptSize);
    free(script);

    if (cmdCount == 0) {
        ui.drawMessage("ERROR", "Script invalido", 2000);
        return;
    }

    g_totalCmds = cmdCount;
    g_cmdIndex = 0;
    g_running = true;
    digitalWrite(LED_PIN, HIGH);

    ui.drawRunning(entry.name, 0, cmdCount, "Iniciando...", 0);
    delay(500);

    int prevRepeatCount = 0;
    const DuckyCommand* prevCmd = nullptr;

    for (int i = 0; i < cmdCount && g_running; i++) {
        const DuckyCommand& cmd = parser.command(i);

        g_cmdIndex = i;

        if (i % 8 == 0 || i == cmdCount - 1) {
            ui.drawRunning(entry.name, i + 1, cmdCount,
                            parser.cmdName(cmd.cmd), i + 1);
        }

        executeCommand(cmd);

        // Handle REPEAT
        if (cmd.cmd == DuckyCmd::REPEAT && prevCmd && prevRepeatCount > 0) {
            for (int r = 0; r < cmd.repeat - 1 && g_running; r++) {
                g_cmdIndex++;
                executeCommand(*prevCmd);
            }
        }

        prevCmd = &cmd;
        if (cmd.cmd != DuckyCmd::REM) {
            prevRepeatCount++;
        }

        delay(g_injectSpeed);
    }

    hid.releaseAll();
    g_running = false;
    digitalWrite(LED_PIN, LOW);

    if (!g_running && g_cmdIndex < cmdCount) {
        ui.drawMessage("CANCELADO", "Detenido por usuario", 1500);
    } else {
        ui.drawMessage("LISTO!", "Payload completado", 2000);
    }

    state = State::Finished;
}

// ─── Command Executor ────────────────────────────────────────────────────────

void executeCommand(const DuckyCommand& cmd) {
    if (!g_running) return;

    switch (cmd.cmd) {
        case DuckyCmd::DELAY: {
            int ms = atoi(cmd.arg);
            if (ms > 0 && ms < 60000) delay(ms);
            break;
        }

        case DuckyCmd::STRING:
            hid.sendString(cmd.arg, g_injectSpeed);
            break;

        case DuckyCmd::STRINGLN:
            hid.sendString(cmd.arg, g_injectSpeed);
            hid.sendEnter();
            break;

        case DuckyCmd::ENTER:
            hid.sendEnter();
            break;

        case DuckyCmd::TAB:
            hid.sendTab();
            break;

        case DuckyCmd::BACKSPACE:
            hid.sendBackspace();
            break;

        case DuckyCmd::ESCAPE:
        case DuckyCmd::ESC:
            hid.sendEscape();
            break;

        case DuckyCmd::UPARROW:
            hid.sendKey(0, CK_UP);
            break;

        case DuckyCmd::DOWNARROW:
            hid.sendKey(0, CK_DOWN);
            break;

        case DuckyCmd::LEFTARROW:
            hid.sendKey(0, CK_LEFT);
            break;

        case DuckyCmd::RIGHTARROW:
            hid.sendKey(0, CK_RIGHT);
            break;

        case DuckyCmd::CAPSLOCK:
            hid.sendKey(0, CK_CAPSLOCK);
            break;

        case DuckyCmd::DELETE:
            hid.sendKey(0, CK_DELETE);
            break;

        case DuckyCmd::HOME:
            hid.sendKey(0, CK_HOME);
            break;

        case DuckyCmd::END:
            hid.sendKey(0, CK_END);
            break;

        case DuckyCmd::PAGEUP:
            hid.sendKey(0, CK_PAGEUP);
            break;

        case DuckyCmd::PAGEDOWN:
            hid.sendKey(0, CK_PAGEDOWN);
            break;

        case DuckyCmd::PRINTSCREEN:
            hid.sendKey(0, CK_PRINTSCR);
            break;

        case DuckyCmd::F1: case DuckyCmd::F2: case DuckyCmd::F3: case DuckyCmd::F4:
        case DuckyCmd::F5: case DuckyCmd::F6: case DuckyCmd::F7: case DuckyCmd::F8:
        case DuckyCmd::F9: case DuckyCmd::F10: case DuckyCmd::F11: case DuckyCmd::F12: {
            static const uint8_t fkeys[] = {
                CK_F1, CK_F2, CK_F3, CK_F4, CK_F5, CK_F6,
                CK_F7, CK_F8, CK_F9, CK_F10, CK_F11, CK_F12
            };
            int idx = static_cast<int>(cmd.cmd) - static_cast<int>(DuckyCmd::F1);
            if (idx >= 0 && idx < 12) {
                hid.sendKey(0, fkeys[idx]);
            }
            break;
        }

        case DuckyCmd::CONTROL:
        case DuckyCmd::CTRL: {
            char word[32] = {0}, rest[128] = {0};
            if (sscanf(cmd.arg, "%31s %127[^\n]", word, rest) >= 2) {
                uint8_t kc = parseKeyFromString(rest);
                if (kc != 0) {
                    hid.sendCombo(MOD_LCTRL, kc, g_injectSpeed);
                }
            }
            break;
        }

        case DuckyCmd::ALT: {
            char word[32] = {0}, rest[128] = {0};
            if (sscanf(cmd.arg, "%31s %127[^\n]", word, rest) >= 2) {
                uint8_t kc = parseKeyFromString(rest);
                if (kc != 0) {
                    hid.sendCombo(MOD_LALT, kc, g_injectSpeed);
                }
            }
            break;
        }

        case DuckyCmd::SHIFT: {
            char word[32] = {0}, rest[128] = {0};
            if (sscanf(cmd.arg, "%31s %127[^\n]", word, rest) >= 2) {
                uint8_t kc = parseKeyFromString(rest);
                if (kc != 0) {
                    hid.sendCombo(MOD_LSHIFT, kc, g_injectSpeed);
                }
            }
            break;
        }

        case DuckyCmd::GUI: {
            char word[32] = {0}, rest[128] = {0};
            if (sscanf(cmd.arg, "%31s %127[^\n]", word, rest) >= 1) {
                const char* k = rest;
                while (*k == ' ') k++;
                uint8_t kc = parseKeyFromString(k);
                if (kc != 0) {
                    hid.sendCombo(MOD_LGUI, kc, g_injectSpeed);
                }
            }
            break;
        }

        case DuckyCmd::REM:
            break;

        case DuckyCmd::REPLAY:
            break;

        case DuckyCmd::REPEAT:
            break;

        default:
            break;
    }
}

// ─── Parse key string to USBHIDKeyboard consumer keycode ─────────────────────

uint8_t parseKeyFromString(const char* str) {
    if (!str || !*str) return 0;
    while (*str == ' ') str++;

    if (strcmp(str, "ENTER") == 0 || strcmp(str, "RETURN") == 0) return CK_ENTER;
    if (strcmp(str, "TAB") == 0) return CK_TAB;
    if (strcmp(str, "ESCAPE") == 0 || strcmp(str, "ESC") == 0) return CK_ESC;
    if (strcmp(str, "BACKSPACE") == 0 || strcmp(str, "BACKSP") == 0) return CK_BACKSP;
    if (strcmp(str, "DELETE") == 0 || strcmp(str, "DEL") == 0) return CK_DELETE;
    if (strcmp(str, "UP") == 0 || strcmp(str, "UPARROW") == 0) return CK_UP;
    if (strcmp(str, "DOWN") == 0 || strcmp(str, "DOWNARROW") == 0) return CK_DOWN;
    if (strcmp(str, "LEFT") == 0 || strcmp(str, "LEFTARROW") == 0) return CK_LEFT;
    if (strcmp(str, "RIGHT") == 0 || strcmp(str, "RIGHTARROW") == 0) return CK_RIGHT;
    if (strcmp(str, "HOME") == 0) return CK_HOME;
    if (strcmp(str, "END") == 0) return CK_END;
    if (strcmp(str, "PAGEUP") == 0) return CK_PAGEUP;
    if (strcmp(str, "PAGEDOWN") == 0) return CK_PAGEDOWN;
    if (strcmp(str, "INSERT") == 0) return CK_INSERT;
    if (strcmp(str, "CAPSLOCK") == 0 || strcmp(str, "CAPS") == 0) return CK_CAPSLOCK;
    if (strcmp(str, "PRINTSCREEN") == 0 || strcmp(str, "PRINT") == 0) return CK_PRINTSCR;
    if (str[0] == 'F' && isdigit(str[1])) {
        int f = atoi(str + 1);
        if (f >= 1 && f <= 12) {
            static const uint8_t fkeys[] = {CK_F1,CK_F2,CK_F3,CK_F4,CK_F5,CK_F6,CK_F7,CK_F8,CK_F9,CK_F10,CK_F11,CK_F12};
            return fkeys[f-1];
        }
    }
    // Single ASCII character
    if (strlen(str) == 1) {
        uint8_t c = (uint8_t)str[0];
        if (c >= 'a' && c <= 'z') return 0x04 + (c - 'a');
        if (c >= 'A' && c <= 'Z') return 0x04 + (c - 'A');
        if (c >= '1' && c <= '9') return 0x1E + (c - '1');
        if (c == '0') return 0x27;
        if (c == ' ') return 0x2C;
    }
    return 0;
}

// ─── Helpers ─────────────────────────────────────────────────────────────────

void refreshPayloadList() {
    g_count = store.list(g_entries, 32);
    if (g_selected >= g_count) {
        g_selected = max(0, max(0, g_count - 1));
    }
}
