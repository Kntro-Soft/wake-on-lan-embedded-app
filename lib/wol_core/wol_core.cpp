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

}  // namespace

CommandKind commandForText(const char* text) {
    if (text == nullptr) return CommandKind::None;
    if (std::strcmp(text, "/on") == 0 || std::strcmp(text, "/wake") == 0)
        return CommandKind::Wake;
    if (std::strcmp(text, "/status") == 0)
        return CommandKind::Status;
    if (std::strcmp(text, "/start") == 0 || std::strcmp(text, "/help") == 0)
        return CommandKind::Help;
    return CommandKind::None;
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

}  // namespace wol_core
