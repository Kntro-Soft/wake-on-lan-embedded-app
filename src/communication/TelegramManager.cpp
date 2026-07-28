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

void TelegramManager::setCommandHandler(IAppCommandHandler* handler) {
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

        // Text -> intent (and argument) is decided by wol_core, the same code we test.
        const wol_core::ParsedCommand parsed = wol_core::parseCommand(text.c_str());
        switch (parsed.kind) {
            case wol_core::CommandKind::Wake:
                commandHandler->handle(Command(CMD_WAKE_ID), parsed.arg);
                break;
            case wol_core::CommandKind::Status:
                commandHandler->handle(Command(CMD_STATUS_ID), parsed.arg);
                break;
            case wol_core::CommandKind::SetIp:
                commandHandler->handle(Command(CMD_SET_IP_ID), parsed.arg);
                break;
            case wol_core::CommandKind::Config:
                commandHandler->handle(Command(CMD_CONFIG_ID), parsed.arg);
                break;
            case wol_core::CommandKind::Uptime:
                commandHandler->handle(Command(CMD_UPTIME_ID), parsed.arg);
                break;
            case wol_core::CommandKind::Reboot:
                commandHandler->handle(Command(CMD_REBOOT_ID), parsed.arg);
                break;
            case wol_core::CommandKind::Help:
                notify("Wake-on-LAN ESP32\n"
                       "/on - Power up the PC\n"
                       "/status - Check whether the PC is on\n"
                       "/config - Show the active configuration\n"
                       "/setip <ip> - Change the target IP (saved to flash)\n"
                       "/uptime - Show ESP32 uptime and last reset reason\n"
                       "/reboot - Restart the ESP32\n"
                       "/help - This help");
                break;
            case wol_core::CommandKind::None:
                notify("I did not understand. Use /on, /status, /config or /help.");
                break;
        }
    }
}
