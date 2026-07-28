#include "WakeOnLanDevice.h"
#include "config/app_commands.h"

#include <WiFi.h>
#include <wol_core.h>  // IPv4 validation (pure logic, testable on the host)

WakeOnLanDevice::WakeOnLanDevice(ICommunication* comm, ConfigStore* store,
                                 const char* targetMac, IPAddress defaultIp)
    : comm(comm),
      store(store),
      targetMac(targetMac),
      defaultIp(defaultIp),
      waker(targetMac, nullptr),
      pinger(defaultIp, this) {}  // the sensor propagates its events to this Device

void WakeOnLanDevice::begin() {
    waker.begin();
    // A target IP saved from Telegram wins over the compile-time default.
    if (store != nullptr) {
        store->begin();
        pinger.setTargetIp(store->pcIp(defaultIp));
    }
    if (comm != nullptr) {
        comm->setCommandHandler(this);  // Telegram Commands arrive here
        comm->begin();
    }
}

void WakeOnLanDevice::update() {
    if (comm != nullptr) comm->handle();
}

void WakeOnLanDevice::handle(Command command) {
    handle(command, "");
}

void WakeOnLanDevice::handle(Command command, const char* arg) {
    if (command.id == CMD_WAKE_ID) {
        waker.handle(WakeOnLanActuator::WAKE_COMMAND);
        if (comm != nullptr)
            comm->notify("Magic packet sent. The PC should power up in a few seconds.\n"
                         "Use /status in ~40s to confirm.");
    } else if (command.id == CMD_STATUS_ID) {
        if (comm != nullptr) comm->notify("Checking the PC status...");
        pinger.checkStatus();  // emits HOST_ONLINE/OFFLINE -> on()
    } else if (command.id == CMD_SET_IP_ID) {
        applySetIp(arg);
    } else if (command.id == CMD_CONFIG_ID) {
        reportConfig();
    }
}

void WakeOnLanDevice::applySetIp(const char* arg) {
    if (comm == nullptr) return;

    uint8_t octets[4];
    if (!wol_core::parseIpv4(arg, octets)) {
        comm->notify("Invalid IP. Expected format: /setip 192.168.1.50");
        return;
    }

    const IPAddress ip(octets[0], octets[1], octets[2], octets[3]);
    pinger.setTargetIp(ip);
    if (store != nullptr) store->setPcIp(ip);

    comm->notify("Target IP updated to " + ip.toString() +
                 " and saved to flash.\nUse /status to check it.");
}

void WakeOnLanDevice::reportConfig() {
    if (comm == nullptr) return;

    String message = "Active configuration\n";
    message += "Target MAC: " + String(targetMac) + "\n";
    message += "Target IP:  " + pinger.getTargetIp().toString();
    // Make it obvious whether the IP is the compiled default or a stored override.
    message += (pinger.getTargetIp() == defaultIp) ? " (from .env)\n" : " (saved)\n";
    message += "ESP32 IP:   " + WiFi.localIP().toString() + "\n";
    message += "WiFi:       " + WiFi.SSID() + " (" + String(WiFi.RSSI()) + " dBm)";

    comm->notify(message);
}

void WakeOnLanDevice::on(Event event) {
    if (comm == nullptr) return;
    if (event.id == PingSensor::HOST_ONLINE_EVENT_ID) {
        comm->notify("The PC is ON (it answers ping).");
    } else if (event.id == PingSensor::HOST_OFFLINE_EVENT_ID) {
        comm->notify("The PC is OFF or not responding yet.");
    }
}
