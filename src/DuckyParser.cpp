#include "DuckyParser.h"
#include <cstring>
#include <cctype>
#include <cstdlib>

// ─── Lookup Tables ───────────────────────────────────────────────────────────

static const struct { const char* name; DuckyCmd cmd; } CMD_MAP[] = {
    { "STRING",       DuckyCmd::STRING },
    { "STRINGLN",     DuckyCmd::STRINGLN },
    { "REM",          DuckyCmd::REM },
    { "CTRL",         DuckyCmd::CONTROL },
    { "CONTROL",      DuckyCmd::CONTROL },
    { "ALT",          DuckyCmd::ALT },
    { "SHIFT",        DuckyCmd::SHIFT },
    { "GUI",          DuckyCmd::GUI },
    { "WINDOWS",      DuckyCmd::GUI },
    { "META",         DuckyCmd::GUI },
    { "ENTER",        DuckyCmd::ENTER },
    { "TAB",          DuckyCmd::TAB },
    { "ESCAPE",       DuckyCmd::ESCAPE },
    { "ESC",          DuckyCmd::ESCAPE },
    { "BACKSPACE",    DuckyCmd::BACKSPACE },
    { "DELETE",       DuckyCmd::DELETE },
    { "DEL",          DuckyCmd::DELETE },
    { "END",          DuckyCmd::END },
    { "HOME",         DuckyCmd::HOME },
    { "INSERT",       DuckyCmd::INSERT },
    { "PAGEUP",       DuckyCmd::PAGEUP },
    { "PAGEDOWN",     DuckyCmd::PAGEDOWN },
    { "UP",           DuckyCmd::UPARROW },
    { "UPARROW",      DuckyCmd::UPARROW },
    { "DOWN",         DuckyCmd::DOWNARROW },
    { "DOWNARROW",    DuckyCmd::DOWNARROW },
    { "LEFT",         DuckyCmd::LEFTARROW },
    { "LEFTARROW",    DuckyCmd::LEFTARROW },
    { "RIGHT",        DuckyCmd::RIGHTARROW },
    { "RIGHTARROW",   DuckyCmd::RIGHTARROW },
    { "CAPSLOCK",     DuckyCmd::CAPSLOCK },
    { "CAPSLCK",      DuckyCmd::CAPSLOCK },
    { "F1",           DuckyCmd::F1 },
    { "F2",           DuckyCmd::F2 },
    { "F3",           DuckyCmd::F3 },
    { "F4",           DuckyCmd::F4 },
    { "F5",           DuckyCmd::F5 },
    { "F6",           DuckyCmd::F6 },
    { "F7",           DuckyCmd::F7 },
    { "F8",           DuckyCmd::F8 },
    { "F9",           DuckyCmd::F9 },
    { "F10",          DuckyCmd::F10 },
    { "F11",          DuckyCmd::F11 },
    { "F12",          DuckyCmd::F12 },
    { "PRINTSCREEN",  DuckyCmd::PRINTSCREEN },
    { "PRINT",        DuckyCmd::PRINTSCREEN },
    { "SYSREQ",       DuckyCmd::PRINTSCREEN },
    { "DELAY",        DuckyCmd::DELAY },
    { "DEFAULT_DELAY",DuckyCmd::DEFAULT_DELAY },
    { "DEFDELAY",     DuckyCmd::DEFAULT_DELAY },
    { "REPLAY",       DuckyCmd::REPLAY },
    { "REPEAT",       DuckyCmd::REPEAT },
    { "MOUSE",        DuckyCmd::MOUSE_MOVE },
    { "MOUSE_CLICK",  DuckyCmd::MOUSE_CLICK },
    { "MOUSE_RELEASE",DuckyCmd::MOUSE_RELEASE },
    { "END",          DuckyCmd::END_PROGRAM },
};

static const int CMD_MAP_COUNT = sizeof(CMD_MAP) / sizeof(CMD_MAP[0]);

// ─── Constructor ─────────────────────────────────────────────────────────────

DuckyParser::DuckyParser() {}

DuckyParser::~DuckyParser() {}

// ─── Parse ───────────────────────────────────────────────────────────────────

int DuckyParser::parse(const char* script, size_t len) {
    m_commands.clear();

    int lineNum = 0;
    int defaultDelay = 0;
    const char* blockCommentStart = nullptr;

    const char* p = script;
    const char* end = script + len;

    while (p < end) {
        // Skip leading spaces
        p = skipSpaces(p);
        if (p >= end) break;

        // Line start
        lineNum++;
        char line[512];
        size_t lineLen = 0;

        // Read until newline
        const char* lineEnd = p;
        while (lineEnd < end && *lineEnd != '\n' && *lineEnd != '\r') {
            lineEnd++;
        }
        lineLen = lineEnd - p;
        if (lineLen >= sizeof(line)) lineLen = sizeof(line) - 1;

        memcpy(line, p, lineLen);
        line[lineLen] = 0;

        // Handle block comments
        if (blockCommentStart) {
            const char* bcEnd = strstr(p, "*/");
            if (!bcEnd || bcEnd >= lineEnd) {
                p = lineEnd;
                if (p < end && (*p == '\n' || *p == '\r')) p++;
                continue;
            } else {
                blockCommentStart = nullptr;
                p = bcEnd + 2;
                p = skipSpaces(p);
                if (p >= end) break;
            }
        }

        // Detect /* block comment
        if (strncmp(p, "/*", 2) == 0) {
            blockCommentStart = p;
            const char* bcEnd = strstr(p + 2, "*/");
            if (bcEnd) {
                blockCommentStart = nullptr;
                p = bcEnd + 2;
            } else {
                p = lineEnd;
                if (p < end && (*p == '\n' || *p == '\r')) p++;
                continue;
            }
        }

        // Skip empty lines
        if (line[0] == 0 || line[0] == '\n' || line[0] == '\r') {
            p = lineEnd;
            if (p < end && (*p == '\n' || *p == '\r')) p++;
            continue;
        }

        // Remove inline comments (//)
        char* comment = strstr(line, "//");
        if (comment) *comment = 0;

        // Parse first word
        char word[64];
        const char* rp = readWord(p, word, sizeof(word));

        if (word[0] == 0) {
            p = lineEnd;
            if (p < end && (*p == '\n' || *p == '\r')) p++;
            continue;
        }

        // Uppercase the word for comparison
        for (char* wp = word; *wp; wp++) *wp = toupper(*wp);

        // Default delay
        if (strcmp(word, "DEFAULT_DELAY") == 0 || strcmp(word, "DEFDELAY") == 0) {
            char valStr[16];
            readWord(rp, valStr, sizeof(valStr));
            defaultDelay = atoi(valStr);
            p = lineEnd;
            if (p < end && (*p == '\n' || *p == '\r')) p++;
            continue;
        }

        // REPLAY
        if (strcmp(word, "REPLAY") == 0) {
            char valStr[16];
            readWord(rp, valStr, sizeof(valStr));
            int count = atoi(valStr);
            addCommand(DuckyCmd::REPLAY, "", count, lineNum);
            p = lineEnd;
            if (p < end && (*p == '\n' || *p == '\r')) p++;
            continue;
        }

        // REPEAT
        if (strcmp(word, "REPEAT") == 0 || strcmp(word, "REPEAT_UNTIL_KEY_RELEASE") == 0) {
            char valStr[16];
            readWord(rp, valStr, sizeof(valStr));
            int count = atoi(valStr);
            addCommand(DuckyCmd::REPEAT, "", count, lineNum);
            p = lineEnd;
            if (p < end && (*p == '\n' || *p == '\r')) p++;
            continue;
        }

        // DELAY
        if (strcmp(word, "DELAY") == 0) {
            char valStr[16];
            readWord(rp, valStr, sizeof(valStr));
            int delayMs = atoi(valStr);
            if (delayMs <= 0) delayMs = defaultDelay;
            snprintf(line, sizeof(line), "%d", delayMs);
            addCommand(DuckyCmd::DELAY, line, 1, lineNum);
            p = lineEnd;
            if (p < end && (*p == '\n' || *p == '\r')) p++;
            continue;
        }

        // STRINGLN = STRING + ENTER
        if (strcmp(word, "STRINGLN") == 0) {
            // Everything after STRINGLN is the string
            const char* sp = rp;
            while (*sp == ' ') sp++;
            // Remove trailing newline
            size_t slen = strlen(sp);
            while (slen > 0 && (sp[slen-1] == '\n' || sp[slen-1] == '\r')) slen--;
            char strArg[256];
            strncpy(strArg, sp, slen < 255 ? slen : 255);
            strArg[slen < 255 ? slen : 255] = 0;
            addCommand(DuckyCmd::STRING, strArg, 1, lineNum);
            addCommand(DuckyCmd::ENTER, "", 1, lineNum);
            p = lineEnd;
            if (p < end && (*p == '\n' || *p == '\r')) p++;
            continue;
        }

        // STRING
        if (strcmp(word, "STRING") == 0) {
            const char* sp = rp;
            while (*sp == ' ') sp++;
            size_t slen = strlen(sp);
            while (slen > 0 && (sp[slen-1] == '\n' || sp[slen-1] == '\r')) slen--;
            char strArg[256];
            strncpy(strArg, sp, slen < 255 ? slen : 255);
            strArg[slen < 255 ? slen : 255] = 0;
            addCommand(DuckyCmd::STRING, strArg, 1, lineNum);
            p = lineEnd;
            if (p < end && (*p == '\n' || *p == '\r')) p++;
            continue;
        }

        // REM (comment)
        if (strcmp(word, "REM") == 0) {
            const char* sp = rp;
            while (*sp == ' ') sp++;
            size_t slen = strlen(sp);
            while (slen > 0 && (sp[slen-1] == '\n' || sp[slen-1] == '\r')) slen--;
            char remArg[256];
            strncpy(remArg, sp, slen < 255 ? slen : 255);
            remArg[slen < 255 ? slen : 255] = 0;
            addCommand(DuckyCmd::REM, remArg, 1, lineNum);
            p = lineEnd;
            if (p < end && (*p == '\n' || *p == '\r')) p++;
            continue;
        }

        // Modifier + key combos: CTRL, ALT, SHIFT, GUI
        if (strcmp(word, "CTRL") == 0 || strcmp(word, "CONTROL") == 0 ||
            strcmp(word, "ALT") == 0 || strcmp(word, "SHIFT") == 0 ||
            strcmp(word, "GUI") == 0 || strcmp(word, "WINDOWS") == 0 ||
            strcmp(word, "META") == 0) {

            DuckyCmd modCmd = keywordToCmd(word);
            // Read the key after modifier
            char keyWord[64];
            readWord(rp, keyWord, sizeof(keyWord));
            for (char* wp = keyWord; *wp; wp++) *wp = toupper(*wp);

            if (keyWord[0]) {
                // Store modifier + key in arg
                char comboArg[256];
                snprintf(comboArg, sizeof(comboArg), "%s %s", word, keyWord);
                addCommand(modCmd, comboArg, 1, lineNum);
            } else {
                // Just modifier held
                addCommand(modCmd, "", 1, lineNum);
            }
            p = lineEnd;
            if (p < end && (*p == '\n' || *p == '\r')) p++;
            continue;
        }

        // Special keys / function keys / navigation
        DuckyCmd sc = keywordToCmd(word);
        if (sc != DuckyCmd::UNKNOWN) {
            addCommand(sc, "", 1, lineNum);
            p = lineEnd;
            if (p < end && (*p == '\n' || *p == '\r')) p++;
            continue;
        }

        // Unknown command — skip
        p = lineEnd;
        if (p < end && (*p == '\n' || *p == '\r')) p++;
    }

    return (int)m_commands.size();
}

// ─── Helpers ─────────────────────────────────────────────────────────────────

void DuckyParser::addCommand(DuckyCmd cmd, const char* arg, int repeat, int line) {
    if (m_commands.size() >= 4096) return;  // safety limit
    DuckyCommand c;
    c.cmd = cmd;
    if (arg) strncpy(c.arg, arg, sizeof(c.arg) - 1);
    c.repeat = repeat;
    c.lineNumber = line;
    m_commands.push_back(c);
}

const char* DuckyParser::skipSpaces(const char* p) {
    while (*p && (*p == ' ' || *p == '\t')) p++;
    return p;
}

const char* DuckyParser::readWord(const char* p, char* out, size_t maxLen) {
    p = skipSpaces(p);
    size_t i = 0;
    while (*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r' && i + 1 < maxLen) {
        out[i++] = *p++;
    }
    out[i] = 0;
    return p;
}

DuckyCmd DuckyParser::keywordToCmd(const char* word) {
    char upper[64];
    size_t i = 0;
    while (word[i] && i < sizeof(upper) - 1) {
        upper[i] = toupper(word[i]);
        i++;
    }
    upper[i] = 0;

    for (int i = 0; i < CMD_MAP_COUNT; i++) {
        if (strcmp(upper, CMD_MAP[i].name) == 0) {
            return CMD_MAP[i].cmd;
        }
    }
    return DuckyCmd::UNKNOWN;
}

int DuckyParser::findCommand(DuckyCmd cmd, int start) const {
    for (int i = start; i < (int)m_commands.size(); i++) {
        if (m_commands[i].cmd == cmd) return i;
    }
    return -1;
}

// ─── Command name lookup ──────────────────────────────────────────────────────

static const char* s_cmdNames[] = {
    "STRING", "STRINGLN", "REM", "CONTROL", "ALT", "SHIFT", "GUI", "CTRL",
    "ENTER", "TAB", "ESCAPE", "ESC", "BACKSPACE", "DELETE", "END", "HOME",
    "INSERT", "PAGEUP", "PAGEDOWN", "UP", "DOWN", "LEFT", "RIGHT", "CAPSLOCK",
    "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12",
    "PRINT", "MOUSE_MOVE", "MOUSE_CLICK", "MOUSE_RELEASE",
    "DELAY", "REPLAY", "REPEAT", "UNKNOWN"
};

const char* DuckyParser::cmdName(DuckyCmd cmd) const {
    uint8_t idx = static_cast<uint8_t>(cmd);
    if (idx < sizeof(s_cmdNames)/sizeof(s_cmdNames[0])) return s_cmdNames[idx];
    return "UNKNOWN";
}
