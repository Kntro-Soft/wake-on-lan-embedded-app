#include "WakeOnLanActuator.h"

#include <Arduino.h>
#include <wol_core.h>  // MAC validation (pure logic, testable on the host)

// Materializes the command from its ID (framework pattern).
const Command WakeOnLanActuator::WAKE_COMMAND = Command(WakeOnLanActuator::WAKE_COMMAND_ID);

WakeOnLanActuator::WakeOnLanActuator(const char* targetMac, CommandHandler* commandHandler)
    : Actuator(-1, commandHandler),  // virtual pin: this actuator uses no GPIO
      mac(targetMac),
      wol(udp) {}

void WakeOnLanActuator::begin() {
    wol.setRepeat(3, 100);  // sends the packet 3 times (100 ms apart) for reliability
    // Early warning if the MAC is malformed: the WoL library does not report it,
    // so the magic packet would silently go out to a garbage address.
    if (!wol_core::isValidMac(mac)) {
        Serial.printf("[WoL] WARNING: PC_MAC '%s' is not a valid format "
                      "(expected AA:BB:CC:DD:EE:FF).\n", mac);
    }
}

void WakeOnLanActuator::handle(Command command) {
    if (command == WAKE_COMMAND) {
        wol.sendMagicPacket(mac);  // broadcast 255.255.255.255, port WOL_PORT
    }
}
