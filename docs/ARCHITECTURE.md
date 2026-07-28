# Architecture

This firmware follows the **Modest IoT Nano-framework** (Angel Velasquez): an
*event-driven* pattern inspired by CQRS with two parallel flows.

- **Commands (output):** something orders "do this" → a `CommandHandler` executes it.
- **Events (input):** something detects "this happened" → an `EventHandler` reacts.

A `Device` composes sensors and actuators, receives the `Command`s from the
communication layer and reacts to the `Event`s of its sensors.

```mermaid
classDiagram
    class Device {
        <<abstract>>
        +on(Event)
        +handle(Command)
    }
    class ICommunication {
        <<interface>>
        +handle()
        +notify(msg)
    }
    Device <|-- WakeOnLanDevice
    Actuator <|-- WakeOnLanActuator
    Sensor <|-- PingSensor
    ICommunication <|.. TelegramManager
    WakeOnLanDevice --> WakeOnLanActuator : handle(Command)
    WakeOnLanDevice --> PingSensor : checkStatus()
    WakeOnLanDevice --> ICommunication : notify()
    TelegramManager --> Device : Command
```

## Layers and folders

```
include/config/     build_config.h  -> validates and injects secrets (compile-time)
                    app_commands.h  -> shared command IDs (contract)
lib/ModestIoT/      vendored framework (DO NOT modify; CC BY-ND 4.0)
                    EventHandler · CommandHandler · Sensor · Actuator · Device
lib/wol_core/       pure logic (no Arduino/WiFi), host-testable with Unity
src/
  communication/    ICommunication (interface)  ->  TelegramManager (implementation)
                    IAppCommandHandler -> Commands that carry a text argument
  actuators/        WakeOnLanActuator  -> emits the UDP magic packet
  sensors/          PingSensor         -> ICMP ping -> Event
  storage/          ConfigStore        -> runtime config persisted in NVS flash
  device/           WakeOnLanDevice    -> composes and routes
  main.cpp          minimal setup()/loop()
```

## Commands with arguments

The framework's `Command` carries only an `int id`, and `lib/ModestIoT/` is
vendored read-only (CC BY-ND 4.0), so it cannot grow a payload. Commands such as
`/setip 192.168.1.50` therefore travel through `IAppCommandHandler`, an interface
in our own layer that adds `handle(Command, const char* arg)`.

It deliberately does **not** derive from `CommandHandler`: `Device` already does,
and inheriting it twice would make the base ambiguous in `WakeOnLanDevice`.

Splitting the text into command and argument is pure logic, so it lives in
`wol_core::parseCommand()` and is covered by the host tests.

## Diagnostics (`/uptime`, `/config`)

Formatting the uptime breakdown (days/hours/minutes) and translating the
ESP-IDF reset reason into text are both pure logic, so they live in
`wol_core::computeUptime()` and `wol_core::resetReasonText()` and are
host-tested. `resetReasonText()` takes a plain `int` rather than
`esp_reset_reason_t` on purpose: including `esp_system.h` would drag an
ESP-IDF dependency into `wol_core`, breaking the `native` build. Instead it
mirrors the enum's values positionally, which is stable IDF ABI.

## Runtime configuration

`ConfigStore` persists values in the ESP32's NVS flash. The compile-time values
from `.env` act as defaults; anything stored in NVS overrides them at `begin()`.
This is what makes `/setip` survive a reboot.

```
/setip 192.168.1.77
  -> wol_core::parseIpv4()  valid?
     -> yes: ConfigStore::setPcIp() + PingSensor::setTargetIp()
     -> no:  "Invalid IP. Expected format: /setip 192.168.1.50"
```

The communication layer is **injected by interface** (`ICommunication*`) into the
`Device`: the device does not know whether the transport is Telegram, MQTT or
HTTP; it only receives `Command`s and publishes notifications. Swapping the
transport does not touch the logic.

## Concept mapping

| Modest IoT concept  | In this project        | File                             |
|---------------------|------------------------|----------------------------------|
| `Device`            | `WakeOnLanDevice`      | `src/device/`                    |
| `Actuator`          | `WakeOnLanActuator`    | `src/actuators/`                 |
| `Sensor`            | `PingSensor`           | `src/sensors/`                   |
| `Command`           | `CMD_WAKE`, `CMD_STATUS` | `include/config/app_commands.h` |
| `Event`             | `HOST_ONLINE/OFFLINE`  | `src/sensors/PingSensor.h`       |
| Transport           | `TelegramManager`      | `src/communication/`             |

## `/on` flow (power on)

```
Telegram "/on"
  -> TelegramManager (filters chat_id) -> commandHandler->handle(Command(CMD_WAKE))
    -> WakeOnLanDevice::handle -> WakeOnLanActuator::handle(WAKE_COMMAND)
      -> sendMagicPacket(MAC)  [UDP broadcast, port 9]
    -> comm->notify("Magic packet sent...")
```

## `/status` flow (query)

```
Telegram "/status"
  -> TelegramManager -> handle(Command(CMD_STATUS))
    -> WakeOnLanDevice::handle -> PingSensor::checkStatus()
      -> Ping.ping(IP) -> on(HOST_ONLINE_EVENT | HOST_OFFLINE_EVENT)
        -> WakeOnLanDevice::on(Event) -> comm->notify("The PC is ON/OFF")
```

## How to add a new command

1. Define its ID in `include/config/app_commands.h`.
2. Map the text in `TelegramManager::processMessages`.
3. Route it in `WakeOnLanDevice::handle`, delegating to an actuator/sensor.
4. Document the command in `README.md` and `docs/telegram-setup.md`.

> Rule: the logic lives in the `Device`/actuator/sensor classes. `main.cpp` only
> connects WiFi and calls `device.update()`.
