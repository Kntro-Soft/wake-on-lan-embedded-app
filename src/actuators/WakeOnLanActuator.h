/*
 * WakeOnLanActuator — actuator that emits the Wake-on-LAN "magic packet".
 *
 * Follows the Modest IoT Actuator pattern: on receiving WAKE_COMMAND, it sends
 * the magic packet addressed to the target PC's MAC over UDP broadcast.
 */
#pragma once

#include "Actuator.h"
#include <WiFiUdp.h>
#include <WakeOnLan.h>

class WakeOnLanActuator : public Actuator {
public:
    static const int WAKE_COMMAND_ID = 0;
    static const Command WAKE_COMMAND;

    explicit WakeOnLanActuator(const char* targetMac, CommandHandler* commandHandler = nullptr);

    void begin();                          // configures packet repetitions
    void handle(Command command) override; // executes WAKE_COMMAND

private:
    const char* mac;
    WiFiUDP udp;
    WakeOnLan wol;
};
