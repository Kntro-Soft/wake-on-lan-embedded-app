/*
 * Modest IoT Nano-framework (C++ Edition)
 * Author: Angel Velasquez
 * License: CC BY-ND 4.0  (ver lib/ModestIoT/LICENSE)
 *
 * Archivo vendorizado sin modificaciones. No editar: forma parte del framework.
 */
#ifndef MODEST_IOT_DEVICE_H
#define MODEST_IOT_DEVICE_H

#include "EventHandler.h"
#include "CommandHandler.h"

// Un Device compone sensores y actuadores: recibe Events de sus sensores
// y enruta Commands a sus actuadores (patrón event-driven / CQRS).
class Device : public EventHandler, public CommandHandler {
public:
    void on(Event event) override = 0;
    void handle(Command command) override = 0;
    virtual ~Device() = default;
};

#endif // MODEST_IOT_DEVICE_H
