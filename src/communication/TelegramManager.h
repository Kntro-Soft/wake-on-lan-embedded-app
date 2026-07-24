/*
 * TelegramManager — ICommunication implementation on top of a Telegram bot.
 *
 * Polls for messages, filters by the authorized chat and translates the command
 * text (/on, /status) into a framework Command, which it hands to the Device.
 */
#pragma once

#include "ICommunication.h"
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>

class TelegramManager : public ICommunication {
public:
    TelegramManager(const char* botToken, const String& authorizedChatId);

    void begin() override;
    void handle() override;
    void setCommandHandler(CommandHandler* handler) override;
    void notify(const String& message) override;

private:
    WiFiClientSecure secureClient;
    UniversalTelegramBot bot;
    String authorizedChatId;
    CommandHandler* commandHandler;
    unsigned long lastCheck;
    const unsigned long checkInterval = 1000;  // ms between polls

    void processMessages(int count);
};
