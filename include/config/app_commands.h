/*
 * app_commands.h — application command IDs.
 *
 * Shared contract between the communication layer (Telegram), which translates
 * text -> Command, and WakeOnLanDevice, which routes each Command to its
 * actuator. Keep in sync with the commands exposed by the bot.
 */
#pragma once

static const int CMD_WAKE_ID   = 0;  // /on      -> send magic packet
static const int CMD_STATUS_ID = 1;  // /status  -> ping the PC
static const int CMD_SET_IP_ID = 2;  // /setip   -> change the target IP (persisted)
static const int CMD_CONFIG_ID = 3;  // /config  -> report the active configuration
static const int CMD_UPTIME_ID = 4;  // /uptime  -> report uptime and last reset reason
static const int CMD_REBOOT_ID = 5;  // /reboot  -> restart the ESP32
