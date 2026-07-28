#include "ConfigStore.h"

void ConfigStore::begin() {
    prefs.begin(Namespace, false);  // read/write
}

IPAddress ConfigStore::pcIp(IPAddress fallback) {
    // 0 doubles as "nothing stored": it is not a usable target address anyway.
    const uint32_t raw = prefs.getUInt(KeyPcIp, 0);
    if (raw == 0) return fallback;
    return IPAddress(raw);
}

void ConfigStore::setPcIp(IPAddress ip) {
    prefs.putUInt(KeyPcIp, static_cast<uint32_t>(ip));
}

void ConfigStore::clear() {
    prefs.clear();
}
