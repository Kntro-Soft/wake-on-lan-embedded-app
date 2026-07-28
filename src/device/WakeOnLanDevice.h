/*
 * WakeOnLanDevice — the Device that composes everything (Modest IoT pattern).
 *
 * - Receives Commands from the communication layer (Telegram) and routes them:
 *     CMD_WAKE   -> WakeOnLanActuator (magic packet)
 *     CMD_STATUS -> PingSensor (ping)
 *     CMD_SET_IP -> validates, persists and re-targets the PingSensor
 *     CMD_CONFIG -> reports the active configuration
 * - Receives Events from PingSensor and reports the result over the channel.
 */
#pragma once

#include "Device.h"
#include "communication/ICommunication.h"
#include "communication/IAppCommandHandler.h"
#include "actuators/WakeOnLanActuator.h"
#include "sensors/PingSensor.h"
#include "storage/ConfigStore.h"

class WakeOnLanDevice : public Device, public IAppCommandHandler {
public:
    // `defaultIp` is the compile-time PC_IP; a value stored in NVS overrides it.
    WakeOnLanDevice(ICommunication* comm, ConfigStore* store,
                    const char* targetMac, IPAddress defaultIp);

    void begin();   // wires handlers, restores stored config, starts the actuator
    void update();  // called from loop(): polls the communication channel

    void on(Event event) override;          // sensor events -> notification
    void handle(Command command) override;  // framework entry point (no argument)
    void handle(Command command, const char* arg) override;  // with argument

private:
    void applySetIp(const char* arg);
    void reportConfig();
    void reportUptime();
    void reboot();

    ICommunication* comm;
    ConfigStore* store;
    const char* targetMac;
    IPAddress defaultIp;
    WakeOnLanActuator waker;
    PingSensor pinger;
};
