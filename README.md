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

- **PlatformIO Core** on your machine — see [Toolchain setup](#toolchain-setup) below.
- An **ESP32** board.
- The PC and the ESP32 on the **same LAN / subnet** (the magic packet is a
  broadcast and routers do not forward it across subnets).
- **2.4 GHz WiFi** (the ESP32 does not support 5 GHz).
- Wake-on-LAN enabled on the PC, plus its MAC address and a stable IP — see
  [docs/pc-setup.md](docs/pc-setup.md).
- A Telegram bot token and your chat id — see
  [docs/telegram-setup.md](docs/telegram-setup.md).

## Toolchain setup

This project is built with **PlatformIO Core**, the build engine behind
PlatformIO. Everything else (board, framework, libraries) is already declared in
[`platformio.ini`](platformio.ini) and is downloaded automatically on the first
build — there is nothing to install by hand.

Install Core with **either** official method:

### Option A — Standalone CLI

```bash
python -m pip install --user platformio
```

Or use the [official installer script](https://docs.platformio.org/en/latest/core/installation/installation-methods.html).

### Option B — VS Code extension

Install the **PlatformIO IDE** extension (`platformio.platformio-ide`). It
downloads Core automatically into `~/.platformio/penv`.

> Note: the extension deliberately does **not** add `pio` to your system PATH.
> The command is available inside VS Code's integrated terminal, but not in a
> standalone shell. The build scripts handle both cases (see below).

### Verify

```bash
pio --version
```

If your shell does not recognize `pio` after installing, either use VS Code's
integrated terminal or add Core to your PATH:

```bash
# Windows (PowerShell), then reopen the terminal
[Environment]::SetEnvironmentVariable("PATH", $env:PATH + ";$env:USERPROFILE\.platformio\penv\Scripts", "User")
```

```bash
# Linux / macOS, then reopen the terminal
echo 'export PATH="$PATH:$HOME/.platformio/penv/bin"' >> ~/.profile
```

The `scripts/build.*` wrappers do not require this: they use `pio` when it is on
PATH and otherwise fall back to the default install location, so both setups
above work out of the box.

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

How to obtain both values, and how to keep the IP stable, is covered in
[docs/pc-setup.md](docs/pc-setup.md).

Secrets are never committed: `.env` is in `.gitignore` and the values are injected
at build time through `build_flags` (`${sysenv.*}`).

## Commands

| Command       | Action                                                    |
|---------------|-----------------------------------------------------------|
| `/on`         | Send the magic packet to power up the PC.                 |
| `/status`     | Ping the PC and report whether it is on.                  |
| `/config`     | Show the active configuration (MAC, target IP, WiFi, free heap). |
| `/setip <ip>` | Change the target IP and save it to flash.                |
| `/uptime`     | Show how long the ESP32 has been running and why it last reset. |
| `/reboot`     | Restart the ESP32.                                         |
| `/help`       | Show the available commands.                               |

`/uptime` and `/reboot` are about the **ESP32 itself**, not the PC — `/status`
tells you whether the PC answers ping, `/uptime` tells you whether the ESP32
has been running continuously or restarted unexpectedly (e.g. `Brownout (power
dip)` from a weak USB charger, or `Task watchdog` from a hang). If you ever see
an uptime far shorter than expected, that reason is the first thing to check.

`/setip` exists because only `/status` depends on the IP — the magic packet is a
broadcast matched by MAC, so waking the PC never needs it. If your PC's DHCP
lease changes, `/status` starts reporting on the wrong host, and `/setip` fixes
that from your phone without reflashing:

```
/setip 192.168.1.77
  -> Target IP updated to 192.168.1.77 and saved to flash.
```

The value is stored in the ESP32's NVS flash, so it survives reboots and takes
precedence over `PC_IP` from `.env`. A stable IP (see
[docs/pc-setup.md](docs/pc-setup.md)) is still the proper fix; `/setip` is the
escape hatch.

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
