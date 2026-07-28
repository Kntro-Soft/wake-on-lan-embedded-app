/*
 * ESP32 Wake-on-LAN via Telegram — entrypoint.
 *
 * Minimal setup()/loop(): they only connect WiFi and delegate to the Device,
 * following the Modest IoT style (the logic lives in the classes).
 */
#include <Arduino.h>
#include <WiFi.h>

#include "config/build_config.h"
#include "communication/TelegramManager.h"
#include "device/WakeOnLanDevice.h"
#include "storage/ConfigStore.h"

TelegramManager telegram(Config::TelegramBotToken, Config::TelegramChatId);
ConfigStore configStore;
WakeOnLanDevice device(&telegram, &configStore, Config::PcMac, Config::pcIp());

static void connectWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(Config::WifiSsid, Config::WifiPassword);
    Serial.print("Connecting to WiFi");
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
        delay(500);
        Serial.print(".");
    }
    Serial.println();
    if (WiFi.status() == WL_CONNECTED) {
        Serial.print("WiFi OK. ESP32 IP: ");
        Serial.println(WiFi.localIP());
    } else {
        Serial.println("No WiFi. Will retry in the loop.");
    }
}

void setup() {
    Serial.begin(115200);
    delay(200);

    connectWiFi();
    device.begin();

    if (WiFi.status() == WL_CONNECTED) {
        telegram.notify("ESP32 WoL is online. Send /on to power up the PC.");
    }
}

void loop() {
    if (WiFi.status() != WL_CONNECTED) {
        connectWiFi();     // automatic reconnection
        delay(1000);
        return;
    }
    device.update();
}
