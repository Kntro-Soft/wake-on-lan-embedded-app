#include "WakeOnLanDevice.h"
#include "config/app_commands.h"

WakeOnLanDevice::WakeOnLanDevice(ICommunication* comm, const char* targetMac, IPAddress targetIp)
    : comm(comm),
      waker(targetMac, nullptr),
      pinger(targetIp, this) {}  // the sensor propagates its events to this Device

void WakeOnLanDevice::begin() {
    waker.begin();
    if (comm != nullptr) {
        comm->setCommandHandler(this);  // Telegram Commands arrive here
        comm->begin();
    }
}

void WakeOnLanDevice::update() {
    if (comm != nullptr) comm->handle();
}

void WakeOnLanDevice::handle(Command command) {
    if (command.id == CMD_WAKE_ID) {
        waker.handle(WakeOnLanActuator::WAKE_COMMAND);
        if (comm != nullptr)
            comm->notify("Magic packet sent. The PC should power up in a few seconds.\n"
                         "Use /status in ~40s to confirm.");
    } else if (command.id == CMD_STATUS_ID) {
        if (comm != nullptr) comm->notify("Checking the PC status...");
        pinger.checkStatus();  // emits HOST_ONLINE/OFFLINE -> on()
    }
}

void WakeOnLanDevice::on(Event event) {
    if (comm == nullptr) return;
    if (event.id == PingSensor::HOST_ONLINE_EVENT_ID) {
        comm->notify("The PC is ON (it answers ping).");
    } else if (event.id == PingSensor::HOST_OFFLINE_EVENT_ID) {
        comm->notify("The PC is OFF or not responding yet.");
    }
}
