# wake-on-lan-embedded-app

> Turn on your PC remotely from Telegram using an ESP32.

Send `/on` to a Telegram bot and an ESP32 on your LAN broadcasts a Wake-on-LAN
"magic packet" that powers up your PC. Send `/status` and it pings the PC to tell
you whether it is already on. Only your authorized `chat_id` can issue commands.

## How it works

```
You (Telegram) --/on--> Telegram Bot API --> ESP32 --magic packet (UDP broadcast)--> PC
```

Wake-on-LAN only **powers on** the machine. To actually use it afterwards, pair
this with a remote-desktop tool (e.g. AnyDesk with unattended access).

## Requirements

- An **ESP32** board.
- The PC and the ESP32 on the **same LAN / subnet** (the magic packet is a
  broadcast and routers do not forward it across subnets).
- **2.4 GHz WiFi** (the ESP32 does not support 5 GHz).
- Wake-on-LAN enabled on the PC:
  - **BIOS/UEFI:** enable "Wake on LAN" / "Power On by PCIe".
  - **Windows:** in the NIC driver, enable "Wake on Magic Packet" and "Enable PME",
    and disable "Fast Startup" (Control Panel → Power Options).
- A Telegram bot token and your chat id — see
  [docs/telegram-setup.md](docs/telegram-setup.md).

## Quick start

```bash
git clone https://github.com/Kntro-Soft/wake-on-lan-embedded-app.git
cd wake-on-lan-embedded-app
cp .env.example .env          # Windows: copy .env.example .env
# edit .env with your WiFi, Telegram and PC values
./scripts/build.ps1 -Upload -Monitor    # Windows
# ./scripts/build.sh monitor            # Linux/macOS
```

Then, in your bot chat, send `/on`. After ~40 s send `/status` to confirm.

### Configuration (`.env`)

| Variable             | Description                                              |
|----------------------|----------------------------------------------------------|
| `WIFI_SSID`          | 2.4 GHz WiFi network name.                               |
| `WIFI_PASSWORD`      | WiFi password.                                           |
| `TELEGRAM_BOT_TOKEN` | Bot token from @BotFather.                               |
| `TELEGRAM_CHAT_ID`   | Your chat id (from @userinfobot); the only one allowed.  |
| `PC_MAC`             | Target PC Ethernet MAC (`AA:BB:CC:DD:EE:FF`).            |
| `PC_IP`              | Target PC local IP (for `/status`); reserve it via DHCP. |

Secrets are never committed: `.env` is in `.gitignore` and the values are injected
at build time through `build_flags` (`${sysenv.*}`).

## Commands

| Command   | Action                                     |
|-----------|--------------------------------------------|
| `/on`     | Send the magic packet to power up the PC.  |
| `/status` | Ping the PC and report whether it is on.   |
| `/help`   | Show the available commands.               |

## Build, upload and test

```bash
./scripts/build.ps1              # build
./scripts/build.ps1 -Upload      # build + upload to the ESP32
./scripts/build.ps1 -Upload -Monitor   # + serial monitor (115200)

pio test -e native               # run the host unit tests (no hardware)
pio check                        # static analysis (cppcheck)
```

PlatformIO environments: `esp32dev` (release, default), `esp32dev_debug`
(symbols + verbose logs), `native` (host unit tests).

## Architecture

Built on the **Modest IoT Nano-framework** (Device / Actuator / Sensor,
event-driven). The pure, hardware-independent logic lives in `lib/wol_core` and
is unit-tested on the host. Full details in
[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## Contributing

See [CONTRIBUTING](.github/CONTRIBUTING.md) (Gitflow + Conventional Commits) and
the [security policy](.github/SECURITY.md).

## License

[Apache-2.0](LICENSE). The vendored Modest IoT Nano-framework in `lib/ModestIoT/`
keeps its own CC BY-ND 4.0 license — see [NOTICE](NOTICE).
