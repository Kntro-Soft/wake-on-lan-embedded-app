# Tests

[PlatformIO](https://docs.platformio.org/en/latest/advanced/unit-testing/index.html)
test folder (Unity framework).

```bash
pio test -e native       # host unit tests for lib/wol_core (no hardware needed)
```

`test_native/` holds the unit tests for the pure logic in `lib/wol_core/`: MAC
and IPv4 parsing/validation, Telegram command mapping, and the online/offline
decision. They run on the development machine, so no ESP32 is required.

Anything that touches WiFi, UDP or ICMP (magic packet emission, actual ping)
lives in `src/` and is verified on real hardware.
