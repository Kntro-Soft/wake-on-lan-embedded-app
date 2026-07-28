/*
 * wol_core — PURE logic of the Wake-on-LAN firmware, with no Arduino/WiFi
 * dependencies. Living in isolation here, it can be compiled and tested on the
 * host (the `native` environment, Unity) without an ESP32 or any hardware.
 *
 * It holds the decisions that do NOT touch peripherals:
 *   - parsing/validation of the target PC's MAC,
 *   - parsing of the IP (PC_IP) into octets,
 *   - mapping of Telegram text (/on, /status, ...) to a command,
 *   - online/offline decision from the ping result.
 *
 * The firmware (src/) CONSUMES these functions, so the tests validate the very
 * same logic that runs on the board (a single source of truth).
 */
#pragma once

#include <cstddef>
#include <cstdint>

namespace wol_core {

// ─────────────────────────── Telegram commands ──────────────────────────────
// Translation of the received text into a high-level intent. The communication
// layer then maps each intent to its framework Command(id).
enum class CommandKind {
    None,    // unrecognized text
    Wake,    // /on, /wake
    Status,  // /status
    Help,    // /start, /help
    SetIp,   // /setip <ipv4>   (carries an argument)
    Config,  // /config
    Uptime,  // /uptime
    Reboot,  // /reboot
};

// Maximum length of a command argument, including the terminator. An IPv4
// address needs 16 and a MAC 18, so this leaves room without heap allocation.
constexpr std::size_t MaxCommandArgSize = 32;

// A command plus its optional argument.
//
// `arg` is a copy, not a pointer into the input: the caller can keep it after
// the original text is gone. It is empty for commands that take no argument,
// and also when the argument was too long to fit (which no valid IPv4 or MAC
// ever is, so downstream validation rejects it with a clear message).
struct ParsedCommand {
    CommandKind kind;
    char arg[MaxCommandArgSize];
};

// Splits the text into command and argument. Surrounding blanks around the
// argument are trimmed, so "/setip  192.168.1.50 " parses cleanly.
ParsedCommand parseCommand(const char* text);

// Convenience wrapper for callers that do not care about the argument.
CommandKind commandForText(const char* text);

// ─────────────────────────────── Host status ────────────────────────────────
enum class HostStatus {
    Online,   // the PC answers the ping
    Offline,  // no answer (powered off or still booting)
};

// Translates the ping boolean into the matching status.
HostStatus hostStatusFromPing(bool alive);

// ────────────────────────────── MAC parsing ─────────────────────────────────
// Parses "AA:BB:CC:DD:EE:FF" (separator ':' or '-') into 6 bytes.
// Strict: exactly 6 groups of 2 hex digits, with no leftovers.
// Returns true and fills `out` only if the format is valid.
bool parseMac(const char* text, uint8_t out[6]);

// Same as parseMac but without materializing the bytes (format check only).
bool isValidMac(const char* text);

// ───────────────────────────── IPv4 parsing ─────────────────────────────────
// Parses "192.168.1.50" into 4 octets (each 0-255, 1-3 digits).
// Returns true and fills `out` only if the format is valid.
bool parseIpv4(const char* text, uint8_t out[4]);

// Same as parseIpv4 but format check only.
bool isValidIpv4(const char* text);

// ────────────────────────── Diagnostics formatting ──────────────────────────
// Breaks a total uptime (in whole seconds, e.g. millis()/1000) into days, hours
// and minutes for display. Seconds are dropped: /uptime is a coarse health
// check, not a stopwatch.
struct Uptime {
    uint32_t days;
    uint8_t hours;
    uint8_t minutes;
};
Uptime computeUptime(uint32_t totalSeconds);

// Human-readable reason for the last reset/reboot.
//
// `rawReason` takes the numeric value of ESP-IDF's esp_reset_reason_t. wol_core
// stays framework-agnostic (no esp-idf headers, so it builds on the `native`
// host target), so the enum is not included here; instead this mirrors its
// values positionally (0=UNKNOWN .. 10=SDIO per IDF's esp_system.h), which is
// stable ABI across IDF versions. Unknown/out-of-range values fall back to
// "Unknown".
const char* resetReasonText(int rawReason);

}  // namespace wol_core
