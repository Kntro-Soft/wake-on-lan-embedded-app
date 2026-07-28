#include "wol_core.h"

#include <cstring>

namespace wol_core {
namespace {

// Value of a hexadecimal digit, or -1 if it is not one.
int hexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

bool isMacSeparator(char c) { return c == ':' || c == '-'; }

bool isBlank(char c) { return c == ' ' || c == '\t'; }

// Compares the [start, start+len) slice against a NUL-terminated literal.
bool tokenEquals(const char* start, std::size_t len, const char* literal) {
    return std::strlen(literal) == len && std::strncmp(start, literal, len) == 0;
}

CommandKind kindForToken(const char* token, std::size_t len) {
    if (tokenEquals(token, len, "/on") || tokenEquals(token, len, "/wake"))
        return CommandKind::Wake;
    if (tokenEquals(token, len, "/status"))
        return CommandKind::Status;
    if (tokenEquals(token, len, "/start") || tokenEquals(token, len, "/help"))
        return CommandKind::Help;
    if (tokenEquals(token, len, "/setip"))
        return CommandKind::SetIp;
    if (tokenEquals(token, len, "/config"))
        return CommandKind::Config;
    if (tokenEquals(token, len, "/uptime"))
        return CommandKind::Uptime;
    if (tokenEquals(token, len, "/reboot"))
        return CommandKind::Reboot;
    return CommandKind::None;
}

}  // namespace

ParsedCommand parseCommand(const char* text) {
    ParsedCommand parsed = {CommandKind::None, {0}};
    if (text == nullptr) return parsed;

    // The command token runs until the first blank (or the end of the text).
    const char* tokenEnd = text;
    while (*tokenEnd != '\0' && !isBlank(*tokenEnd)) ++tokenEnd;

    parsed.kind = kindForToken(text, static_cast<std::size_t>(tokenEnd - text));
    if (parsed.kind == CommandKind::None) return parsed;

    // Skip the blanks separating the command from its argument.
    const char* argStart = tokenEnd;
    while (isBlank(*argStart)) ++argStart;

    // Trim trailing blanks so a stray space does not invalidate the value.
    const char* argEnd = argStart + std::strlen(argStart);
    while (argEnd > argStart && isBlank(*(argEnd - 1))) --argEnd;

    const std::size_t argLen = static_cast<std::size_t>(argEnd - argStart);
    if (argLen > 0 && argLen < MaxCommandArgSize) {
        std::memcpy(parsed.arg, argStart, argLen);
        parsed.arg[argLen] = '\0';
    }
    return parsed;
}

CommandKind commandForText(const char* text) {
    return parseCommand(text).kind;
}

HostStatus hostStatusFromPing(bool alive) {
    return alive ? HostStatus::Online : HostStatus::Offline;
}

bool parseMac(const char* text, uint8_t out[6]) {
    if (text == nullptr) return false;

    const char* p = text;
    for (int i = 0; i < 6; ++i) {
        const int hi = hexValue(p[0]);
        if (hi < 0) return false;
        const int lo = hexValue(p[1]);
        if (lo < 0) return false;

        out[i] = static_cast<uint8_t>((hi << 4) | lo);
        p += 2;

        if (i < 5) {
            if (!isMacSeparator(*p)) return false;  // missing separator
            ++p;
        }
    }
    return *p == '\0';  // nothing may follow the 6th group
}

bool isValidMac(const char* text) {
    uint8_t scratch[6];
    return parseMac(text, scratch);
}

bool parseIpv4(const char* text, uint8_t out[4]) {
    if (text == nullptr) return false;

    const char* p = text;
    for (int i = 0; i < 4; ++i) {
        if (*p < '0' || *p > '9') return false;  // every octet needs >=1 digit

        int value = 0;
        int digits = 0;
        while (*p >= '0' && *p <= '9') {
            value = value * 10 + (*p - '0');
            ++digits;
            if (digits > 3 || value > 255) return false;
            ++p;
        }
        out[i] = static_cast<uint8_t>(value);

        if (i < 3) {
            if (*p != '.') return false;  // missing dot separator
            ++p;
        }
    }
    return *p == '\0';  // nothing may follow the 4th octet
}

bool isValidIpv4(const char* text) {
    uint8_t scratch[4];
    return parseIpv4(text, scratch);
}

Uptime computeUptime(uint32_t totalSeconds) {
    Uptime result;
    result.days    = totalSeconds / 86400;
    result.hours   = static_cast<uint8_t>((totalSeconds % 86400) / 3600);
    result.minutes = static_cast<uint8_t>((totalSeconds % 3600) / 60);
    return result;
}

const char* resetReasonText(int rawReason) {
    // Positional mirror of ESP-IDF's esp_reset_reason_t (esp_system.h).
    static const char* const reasons[] = {
        "Unknown",                     // ESP_RST_UNKNOWN
        "Power-on",                    // ESP_RST_POWERON
        "External pin",                // ESP_RST_EXT
        "Software restart",            // ESP_RST_SW
        "Exception/panic",             // ESP_RST_PANIC
        "Interrupt watchdog",          // ESP_RST_INT_WDT
        "Task watchdog",               // ESP_RST_TASK_WDT
        "Other watchdog",              // ESP_RST_WDT
        "Deep sleep wake",             // ESP_RST_DEEPSLEEP
        "Brownout (power dip)",        // ESP_RST_BROWNOUT
        "SDIO",                        // ESP_RST_SDIO
    };
    constexpr int reasonCount = sizeof(reasons) / sizeof(reasons[0]);
    if (rawReason < 0 || rawReason >= reasonCount) return "Unknown";
    return reasons[rawReason];
}

}  // namespace wol_core
