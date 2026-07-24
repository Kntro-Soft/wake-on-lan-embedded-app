/*
 * Modest IoT Nano-framework (C++ Edition)
 * Author: Angel Velasquez
 * License: CC BY-ND 4.0  (ver lib/ModestIoT/LICENSE)
 *
 * Archivo vendorizado sin modificaciones. No editar: forma parte del framework.
 */
#ifndef MODEST_IOT_COMMAND_HANDLER_H
#define MODEST_IOT_COMMAND_HANDLER_H

// Un Command representa "haz esto" (una orden de actuación).
struct Command {
    int id;
    explicit Command(int commandId) : id(commandId) {}
    bool operator==(const Command& other) const { return id == other.id; }
};

// Quien sabe ejecutar un Command implementa esta interfaz.
class CommandHandler {
public:
    virtual void handle(Command command) = 0;
    virtual ~CommandHandler() = default;
};

#endif // MODEST_IOT_COMMAND_HANDLER_H
