# Guide: creating and configuring the Telegram bot

This guide explains, step by step and with best practices, how to create the bot
that will trigger your PC's power-on. When you finish you will have two values:
the **bot token** and your **chat id**, which go into your `.env` file.

---

## 1. Create the bot with @BotFather

1. Open Telegram and search for **@BotFather** (the official one, with the verified badge).
2. Send `/newbot`.
3. Choose a **display name** (e.g. `WoL Home`).
4. Choose a unique **username** that **must end in `bot`** (e.g.
   `wol_home_jhosep_bot`). Recommended convention: `<project>_<something-unique>_bot`,
   lowercase with underscores.
5. BotFather replies with the **token**, something like:
   `7712345678:AAH1a2B3c4D5e6F7g8H9...`
   > 🔒 **The token is a credential.** Anyone who has it controls the bot.
   > Do not share it, do not push it to the repo (it goes in `.env`, which is in `.gitignore`).

## 2. Get your chat id with @userinfobot

1. Search for **@userinfobot** in Telegram and open it.
2. Send `/start`.
3. It replies with your **Id** (a number, e.g. `123456789`). That is your
   `TELEGRAM_CHAT_ID`.

Only that chat id will be able to run commands: the firmware ignores any other.
It is the second security layer, on top of the secret token.

## 3. (Recommended) Register the commands in the bot

So Telegram shows the command menu, in @BotFather send `/setcommands`, pick your
bot and paste:

```
on - Power up the PC (sends the magic packet)
status - Check whether the PC is on
config - Show the active configuration
setip - Change the target IP, e.g. /setip 192.168.1.50
uptime - Show ESP32 uptime and last reset reason
reboot - Restart the ESP32
help - Show help
```

## 4. Put the values in your `.env`

At the project root:

```bash
cp .env.example .env      # Windows: copy .env.example .env
```

Edit `.env` and fill in:

```dotenv
TELEGRAM_BOT_TOKEN=7712345678:AAH1a2B3c4D5e6F7g8H9...
TELEGRAM_CHAT_ID=123456789
```

(along with your WiFi, `PC_MAC` and `PC_IP`).

## 5. First boot

After building and uploading the firmware (see [README](../README.md)), open the
chat with your bot and send `/start`. You should receive the ESP32's welcome
message. Try `/on` and, after ~40 s, `/status`.

---

## Security best practices

- **Rotate the token** (in @BotFather, `/revoke`) if you suspect it leaked.
- **Never** commit the `.env` or the token; they are already in `.gitignore`.
- Keep the `TELEGRAM_CHAT_ID` filter: it is what stops a stranger who discovers
  the bot from powering on your PC.
- Remember: Wake-on-LAN **only powers on**. The actual access to your desktop is
  controlled by your remote-desktop tool (e.g. AnyDesk with unattended access and
  a strong password).
