/*
 * IAppCommandHandler — receives a Command together with its text argument.
 *
 * The framework's Command carries only an id, and lib/ModestIoT is vendored
 * read-only (CC BY-ND 4.0), so it cannot grow a payload. Commands that need one
 * (for example `/setip 192.168.1.50`) travel through this interface instead,
 * which lives in our own layer.
 *
 * It deliberately does NOT derive from CommandHandler: Device already does, and
 * inheriting it twice would make the base ambiguous in WakeOnLanDevice.
 */
#pragma once

#include "CommandHandler.h"

class IAppCommandHandler {
public:
    // `arg` is never null; it is an empty string for argument-less commands.
    virtual void handle(Command command, const char* arg) = 0;
    virtual ~IAppCommandHandler() = default;
};
