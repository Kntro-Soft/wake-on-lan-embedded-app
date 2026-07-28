/*
 * PingSensor — sensor that checks whether the target PC is powered on.
 *
 * Follows the Modest IoT Sensor pattern: it sends an ICMP ping and propagates
 * HOST_ONLINE_EVENT / HOST_OFFLINE_EVENT to its handler (the Device).
 */
#pragma once

#include "Sensor.h"
#include <IPAddress.h>

class PingSensor : public Sensor {
public:
    static const int HOST_ONLINE_EVENT_ID  = 10;
    static const int HOST_OFFLINE_EVENT_ID = 11;
    static const Event HOST_ONLINE_EVENT;
    static const Event HOST_OFFLINE_EVENT;

    PingSensor(IPAddress ip, EventHandler* eventHandler = nullptr);

    void checkStatus();  // pings and emits the matching event

    // The target can change at runtime (/setip), so it is not fixed at construction.
    void setTargetIp(IPAddress ip) { targetIp = ip; }
    IPAddress getTargetIp() const { return targetIp; }

private:
    IPAddress targetIp;
};
