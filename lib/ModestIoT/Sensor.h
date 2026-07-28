/*
 * Modest IoT Nano-framework (C++ Edition)
 * Author: Angel Velasquez
 * License: CC BY-ND 4.0  (ver lib/ModestIoT/LICENSE)
 *
 * Archivo vendorizado sin modificaciones. No editar: forma parte del framework.
 */
#ifndef MODEST_IOT_SENSOR_H
#define MODEST_IOT_SENSOR_H

#include "EventHandler.h"

// Un Sensor detecta algo y propaga un Event hacia su handler (normalmente el Device).
class Sensor : public EventHandler {
protected:
    int pin;
    EventHandler* handler;
public:
    Sensor(int pin, EventHandler* eventHandler = nullptr)
        : pin(pin), handler(eventHandler) {}

    // Propaga el evento al handler asociado.
    void on(Event event) override {
        if (handler != nullptr) {
            handler->on(event);
        }
    }

    void setHandler(EventHandler* eventHandler) { handler = eventHandler; }

    virtual ~Sensor() = default;
};

#endif // MODEST_IOT_SENSOR_H
