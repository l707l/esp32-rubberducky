#pragma once
#include <cstdint>
#include <cstddef>
#include <vector>
#include <functional>

// ─── DuckyScript Command Types ────────────────────────────────────────────────

enum class DuckyCmd : uint8_t {
    // Keystrokes
    STRING,
    STRINGLN,       // string + enter
    REM,            // comment

    // Modifiers
    CONTROL,
    ALT,
    SHIFT,
    GUI,            // Windows/Meta key
    CTRL,           // alias for CONTROL

    // Special keys
    ENTER,
    TAB,
    ESCAPE,
    ESC,
    BACKSPACE,
    DELETE,
    END,
    HOME,
    INSERT,
    PAGEUP,
    PAGEDOWN,
    UPARROW,
    DOWNARROW,
    LEFTARROW,
    RIGHTARROW,
    CAPSLOCK,
    F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12,

    // Function keys
    PRINTSCREEN,

    // Mouse (not standard DuckyScript but useful)
    MOUSE_MOVE,
    MOUSE_CLICK,
    MOUSE_RELEASE,

    // Flow control
    DELAY,
    DEFAULT_DELAY,  // REPLAY / default delay override
    REPLAY,         // repeat last N commands
    REPEAT,         // repeat last command N times

    // Block
    BLOCK_COMMENT,  // /* ... */

    // End of program
    END_PROGRAM,

    // Unknown
    UNKNOWN,
};

// ─── Parsed Command ──────────────────────────────────────────────────────────

struct DuckyCommand {
    DuckyCmd  cmd;
    char      arg[256];      // string argument if any
    int       repeat;        // for REPEAT / REPLAY
    int       lineNumber;    // source line for error reporting

    DuckyCommand() : cmd(DuckyCmd::UNKNOWN), repeat(1), lineNumber(0) {
        arg[0] = 0;
    }
};

// ─── Parser ──────────────────────────────────────────────────────────────────

class DuckyParser {
public:
    DuckyParser();
    ~DuckyParser();

    // Parse a DuckyScript string/buffer; returns number of commands
    int parse(const char* script, size_t len);

    // Parse from a file (FPayloadStore handles file access)
    int parseFile(const char* filepath, std::vector<char>& buf);

    // Get parsed command
    const DuckyCommand& command(int index) const { return m_commands[index]; }
    int commandCount() const { return (int)m_commands.size(); }
    void clear() { m_commands.clear(); }

    // Get command name string for display (e.g. "STRING", "DELAY")
    const char* cmdName(DuckyCmd cmd) const;
    const char* cmdNameStr(int index) const { return cmdName(command(index).cmd); }

    // Get first command index of type, for scanning
    int findCommand(DuckyCmd cmd, int start = 0) const;

public:
    // Convert a keyword string to DuckyCmd (used by HID executor)
    static DuckyCmd keywordToCmd(const char* word);

private:
    std::vector<DuckyCommand> m_commands;

    void addCommand(DuckyCmd cmd, const char* arg = "", int repeat = 1, int line = 0);
    const char* skipSpaces(const char* p);
    const char* readWord(const char* p, char* out, size_t maxLen);

    // Convert string arg to USB HID key codes
    static bool stringToHidCodes(const char* str, std::vector<uint8_t>& codes);
};

// ─── USB HID Key Codes (USB HID Usage Table) ──────────────────────────────────

// Modifiers (bitfield, goes in keyReport.modifiers)
#define HID_MOD_LCTRL   0x01
#define HID_MOD_LSHIFT  0x02
#define HID_MOD_LALT    0x04
#define HID_MOD_LGUI    0x08
#define HID_MOD_RCTRL   0x10
#define HID_MOD_RSHIFT  0x20
#define HID_MOD_RALT    0x40
#define HID_MOD_RGUI    0x80

// Special keycodes
#define HID_KEY_NONE       0x00
#define HID_KEY_ERR_OVF    0x01
#define HID_KEY_A          0x04
#define HID_KEY_B          0x05
#define HID_KEY_C          0x06
#define HID_KEY_D          0x07
#define HID_KEY_E          0x08
#define HID_KEY_F          0x09
#define HID_KEY_G          0x0A
#define HID_KEY_H          0x0B
#define HID_KEY_I          0x0C
#define HID_KEY_J          0x0D
#define HID_KEY_K          0x0E
#define HID_KEY_L          0x0F
#define HID_KEY_M          0x10
#define HID_KEY_N          0x11
#define HID_KEY_O          0x12
#define HID_KEY_P          0x13
#define HID_KEY_Q          0x14
#define HID_KEY_R          0x15
#define HID_KEY_S          0x16
#define HID_KEY_T          0x17
#define HID_KEY_U          0x18
#define HID_KEY_V          0x19
#define HID_KEY_W          0x1A
#define HID_KEY_X          0x1B
#define HID_KEY_Y          0x1C
#define HID_KEY_Z          0x1D
#define HID_KEY_1          0x1E
#define HID_KEY_2          0x1F
#define HID_KEY_3          0x20
#define HID_KEY_4          0x21
#define HID_KEY_5          0x22
#define HID_KEY_6          0x23
#define HID_KEY_7          0x24
#define HID_KEY_8          0x25
#define HID_KEY_9          0x26
#define HID_KEY_0          0x27
#define HID_KEY_ENTER      0x28
#define HID_KEY_ESC        0x29
#define HID_KEY_BACKSPACE  0x2A
#define HID_KEY_TAB        0x2B
#define HID_KEY_SPACE      0x2C
#define HID_KEY_MINUS      0x2D
#define HID_KEY_EQUAL      0x2E
#define HID_KEY_BRACKET_L  0x2F
#define HID_KEY_BRACKET_R  0x30
#define HID_KEY_BACKSLASH  0x31
#define HID_KEY_SEMICOLON  0x32
#define HID_KEY_QUOTE      0x33
#define HID_KEY_GRAVE      0x34
#define HID_KEY_COMMA      0x35
#define HID_KEY_PERIOD     0x36
#define HID_KEY_SLASH      0x37
#define HID_KEY_CAPS       0x39
#define HID_KEY_F1         0x3A
#define HID_KEY_F2         0x3B
#define HID_KEY_F3         0x3C
#define HID_KEY_F4         0x3D
#define HID_KEY_F5         0x3E
#define HID_KEY_F6         0x3F
#define HID_KEY_F7         0x40
#define HID_KEY_F8         0x41
#define HID_KEY_F9         0x42
#define HID_KEY_F10        0x43
#define HID_KEY_F11        0x44
#define HID_KEY_F12        0x45
#define HID_KEY_PRINT      0x46
#define HID_KEY_SCROLL     0x47
#define HID_KEY_PAUSE      0x48
#define HID_KEY_INSERT     0x49
#define HID_KEY_HOME       0x4A
#define HID_KEY_PAGEUP     0x4B
#define HID_KEY_DELETE     0x4C
#define HID_KEY_END        0x4D
#define HID_KEY_PAGEDOWN   0x4E
#define HID_KEY_RIGHT      0x4F
#define HID_KEY_LEFT       0x50
#define HID_KEY_DOWN       0x51
#define HID_KEY_UP         0x52
#define HID_KEY_NUM        0x53
