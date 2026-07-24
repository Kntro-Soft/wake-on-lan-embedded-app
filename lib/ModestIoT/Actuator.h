/*
 * Modest IoT Nano-framework (C++ Edition)
 * Author: Angel Velasquez
 * License: CC BY-ND 4.0  (ver lib/ModestIoT/LICENSE)
 *
 * Archivo vendorizado sin modificaciones. No editar: forma parte del framework.
 */
#ifndef MODEST_IOT_ACTUATOR_H
#define MODEST_IOT_ACTUATOR_H

#include "CommandHandler.h"

// Un Actuator ejecuta un efecto físico al recibir un Command.
class Actuator : public CommandHandler {
protected:
    int pin;
    CommandHandler* handler;
public:
    Actuator(int pin, CommandHandler* commandHandler = nullptr)
        : pin(pin), handler(commandHandler) {}

    // Por defecto delega en el handler; las subclases sobreescriben para actuar.
    void handle(Command command) override {
        if (handler != nullptr) {
            handler->handle(command);
        }
    }

    void setHandler(CommandHandler* commandHandler) { handler = commandHandler; }

    virtual ~Actuator() = default;
};

#endif // MODEST_IOT_ACTUATOR_H
