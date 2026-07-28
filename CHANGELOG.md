# Changelog

All notable changes to this project are documented here.
The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/)
and the versioning follows [Semantic Versioning](https://semver.org/).

## [Unreleased]

### Added
- ESP32 firmware that powers on a PC via Wake-on-LAN when it receives `/on` on Telegram.
- `/status` command that pings the PC and reports whether it is on.
- `/config` command reporting the active MAC, target IP and WiFi signal.
- `/setip <ip>` command to re-target `/status` at runtime, persisted in NVS flash
  so it survives reboots and overrides the compile-time `PC_IP`.
- `/uptime` command reporting time since boot and the last reset reason
  (power-on, brownout, watchdog, panic...), for diagnosing unexpected restarts.
- `/reboot` command to restart the ESP32 remotely.
- Free heap reported in `/config`, to catch a memory leak before it causes a crash.
- Authorized `chat_id` filter as a security layer.
- Automatic WiFi reconnection.
- Architecture based on the Modest IoT Nano-framework (Device/Actuator/Sensor).
- Pure host-testable logic in `lib/wol_core` (MAC/IPv4 parsing, command mapping,
  online/offline decision) with a Unity test suite (`pio test -e native`).
- Secret management via `.env` + `build_flags` (`${sysenv.*}`) with compile-time
  validation.
- Build scripts for Windows (`build.ps1`) and Linux/macOS (`build.sh`).
- Documentation: README, target PC setup guide (MAC, stable IP, BIOS/Windows
  Wake-on-LAN options), Telegram bot guide, CONTRIBUTING, SECURITY.
- GitHub Actions CI (PlatformIO build matrix + native tests + cppcheck static analysis).
