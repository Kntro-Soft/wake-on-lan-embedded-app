#include "TelegramManager.h"
#include "config/app_commands.h"
#include <wol_core.h>  // text -> command mapping (pure logic, testable on the host)

TelegramManager::TelegramManager(const char* botToken, const String& authorizedChatId)
    : bot(botToken, secureClient),
      authorizedChatId(authorizedChatId),
      commandHandler(nullptr),
      lastCheck(0) {}

void TelegramManager::begin() {
    secureClient.setInsecure();  // plain TLS against the Telegram API
}

void TelegramManager::setCommandHandler(CommandHandler* handler) {
    commandHandler = handler;
}

void TelegramManager::notify(const String& message) {
    bot.sendMessage(authorizedChatId, message, "");
}

void TelegramManager::handle() {
    if (millis() - lastCheck < checkInterval) return;
    int n = bot.getUpdates(bot.last_message_received + 1);
    while (n) {
        processMessages(n);
        n = bot.getUpdates(bot.last_message_received + 1);
    }
    lastCheck = millis();
}

void TelegramManager::processMessages(int count) {
    for (int i = 0; i < count; i++) {
        String chatId = bot.messages[i].chat_id;
        String text   = bot.messages[i].text;

        // Security: only the authorized chat may issue orders.
        if (chatId != authorizedChatId) {
            bot.sendMessage(chatId, "Not authorized.", "");
            continue;
        }
        if (commandHandler == nullptr) continue;

        // Text -> intent is decided by wol_core (the same code we test).
        switch (wol_core::commandForText(text.c_str())) {
            case wol_core::CommandKind::Wake:
                commandHandler->handle(Command(CMD_WAKE_ID));      // the Device confirms
                break;
            case wol_core::CommandKind::Status:
                commandHandler->handle(Command(CMD_STATUS_ID));    // the Device replies
                break;
            case wol_core::CommandKind::Help:
                notify("Wake-on-LAN ESP32\n"
                       "/on - Power up the PC\n"
                       "/status - Check whether the PC is on\n"
                       "/help - This help");
                break;
            case wol_core::CommandKind::None:
                notify("I did not understand. Use /on, /status or /help.");
                break;
        }
    }
}
