/*
 * ConfigStore — runtime configuration persisted in the ESP32's NVS flash.
 *
 * Values changed from Telegram (for example with /setip) must survive a reboot,
 * so they are stored here. The compile-time values injected from `.env` act as
 * the defaults: they are used whenever NVS holds nothing yet.
 */
#pragma once

#include <IPAddress.h>
#include <Preferences.h>

class ConfigStore {
public:
    void begin();

    // Stored target IP, or `fallback` (the compile-time PC_IP) when unset.
    IPAddress pcIp(IPAddress fallback);
    void setPcIp(IPAddress ip);

    // Forgets the stored overrides, going back to the compile-time values.
    void clear();

private:
    static constexpr const char* Namespace = "wolcfg";
    static constexpr const char* KeyPcIp   = "pc_ip";

    Preferences prefs;
};
