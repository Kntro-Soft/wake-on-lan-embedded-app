#include "PingSensor.h"
#include <ESP32Ping.h>
#include <wol_core.h>  // online/offline decision (pure logic, testable on the host)

const Event PingSensor::HOST_ONLINE_EVENT  = Event(PingSensor::HOST_ONLINE_EVENT_ID);
const Event PingSensor::HOST_OFFLINE_EVENT = Event(PingSensor::HOST_OFFLINE_EVENT_ID);

PingSensor::PingSensor(IPAddress ip, EventHandler* eventHandler)
    : Sensor(-1, eventHandler),  // virtual pin: uses no GPIO
      targetIp(ip) {}

void PingSensor::checkStatus() {
    bool alive = Ping.ping(targetIp, 3);  // 3 attempts
    // The online/offline decision lives in wol_core (the same code we test).
    const wol_core::HostStatus status = wol_core::hostStatusFromPing(alive);
    // Sensor::on() propagates the event to the handler (the Device).
    on(status == wol_core::HostStatus::Online ? HOST_ONLINE_EVENT : HOST_OFFLINE_EVENT);
}
