/*
 * build_config.h — configuration injected at compile time.
 *
 * The values arrive as -D macros from platformio.ini (build_flags), which in
 * turn reads them from environment variables (.env). Here they are only
 * validated and re-exposed in typed form under the Config namespace.
 *
 * NEVER write real credentials in this file.
 */
#pragma once

#include <IPAddress.h>
#include <cstdint>
#include <wol_core.h>  // PC_IP parsing (pure logic, testable on the host)

// ------------------------- Compile-time validation -------------------------
#if !defined(WIFI_SSID) || !defined(WIFI_PASSWORD)
  #error "Missing WIFI_SSID / WIFI_PASSWORD. Copy .env.example to .env and build with scripts/build.ps1 (or build.sh)."
#endif
#if !defined(TELEGRAM_BOT_TOKEN) || !defined(TELEGRAM_CHAT_ID)
  #error "Missing TELEGRAM_BOT_TOKEN / TELEGRAM_CHAT_ID. Check your .env."
#endif
#if !defined(PC_MAC) || !defined(PC_IP)
  #error "Missing PC_MAC / PC_IP. Check your .env."
#endif

// A flag that is defined but empty ("") passes the #if, yet sizeof == 1: caught here.
static_assert(sizeof(WIFI_SSID) > 1,          "WIFI_SSID is empty: fill in your .env");
static_assert(sizeof(TELEGRAM_BOT_TOKEN) > 1, "TELEGRAM_BOT_TOKEN is empty: fill in your .env");
static_assert(sizeof(PC_MAC) > 1,             "PC_MAC is empty: fill in your .env");

// Magic packet port (9 is the standard). Can be overridden by a build flag.
#ifndef WOL_PORT
  #define WOL_PORT 9
#endif

// -------------------------------- Typed API --------------------------------
namespace Config {
    constexpr const char* WifiSsid         = WIFI_SSID;
    constexpr const char* WifiPassword     = WIFI_PASSWORD;
    constexpr const char* TelegramBotToken = TELEGRAM_BOT_TOKEN;
    constexpr const char* TelegramChatId   = TELEGRAM_CHAT_ID;
    constexpr const char* PcMac            = PC_MAC;

    // Target PC's IP (for /status). Parses the PC_IP string into an IPAddress,
    // reusing the pure wol_core parser (the same logic we test).
    inline IPAddress pcIp() {
        uint8_t octets[4];
        if (wol_core::parseIpv4(PC_IP, octets)) {
            return IPAddress(octets[0], octets[1], octets[2], octets[3]);
        }
        return IPAddress();  // 0.0.0.0 if PC_IP has an invalid format
    }
}
