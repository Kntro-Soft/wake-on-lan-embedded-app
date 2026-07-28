/*
 * ICommunication — interface of the remote command channel: the transport layer
 * is injected into the Device through dependency inversion.
 *
 * Any transport (Telegram, MQTT, HTTP...) implements this interface; the Device
 * does not know which one it is, it only receives Commands and sends notifications.
 */
#pragma once

#include "IAppCommandHandler.h"
#include <Arduino.h>

class ICommunication {
public:
    virtual void begin() = 0;
    virtual void handle() = 0;                                       // poll for messages (in loop)
    virtual void setCommandHandler(IAppCommandHandler* handler) = 0;  // whom to deliver Commands to
    virtual void notify(const String& message) = 0;                  // reply to the user
    virtual ~ICommunication() = default;
};
