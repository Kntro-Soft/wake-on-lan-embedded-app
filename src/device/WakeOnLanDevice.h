/*
 * WakeOnLanDevice — the Device that composes everything (Modest IoT pattern).
 *
 * - Receives Commands from the communication layer (Telegram) and routes them:
 *     CMD_WAKE   -> WakeOnLanActuator (magic packet)
 *     CMD_STATUS -> PingSensor (ping)
 * - Receives Events from PingSensor and reports the result over the channel.
 */
#pragma once

#include "Device.h"
#include "communication/ICommunication.h"
#include "actuators/WakeOnLanActuator.h"
#include "sensors/PingSensor.h"

class WakeOnLanDevice : public Device {
public:
    WakeOnLanDevice(ICommunication* comm, const char* targetMac, IPAddress targetIp);

    void begin();   // wires handlers and starts the actuator/communication
    void update();  // called from loop(): polls the communication channel

    void on(Event event) override;         // sensor events -> notification
    void handle(Command command) override; // commands -> actuator/sensor

private:
    ICommunication* comm;
    WakeOnLanActuator waker;
    PingSensor pinger;
};
