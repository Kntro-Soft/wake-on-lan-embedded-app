/*
 * Unit tests (Unity) for the pure logic in lib/wol_core/.
 *
 * They are compiled and run on the HOST with the `native` environment (no ESP32):
 *     pio test -e native
 *
 * Covers the four pure pieces of the firmware: Telegram command mapping, the
 * online/offline decision, and MAC and IPv4 parsing/validation.
 */
#include <unity.h>
#include <wol_core.h>

#include <cstdint>
#include <cstring>

using wol_core::CommandKind;
using wol_core::HostStatus;

void setUp(void) {}
void tearDown(void) {}

// Helper: compares two CommandKind values with a readable failure message.
static void assertCommand(CommandKind expected, const char* text) {
    TEST_ASSERT_EQUAL_INT(static_cast<int>(expected),
                          static_cast<int>(wol_core::commandForText(text)));
}

// ─────────────────────────── commandForText ─────────────────────────────────

void test_command_on_maps_to_wake(void) {
    assertCommand(CommandKind::Wake, "/on");
}

void test_command_wake_maps_to_wake(void) {
    assertCommand(CommandKind::Wake, "/wake");
}

void test_command_status_maps_to_status(void) {
    assertCommand(CommandKind::Status, "/status");
}

void test_command_start_and_help_map_to_help(void) {
    assertCommand(CommandKind::Help, "/start");
    assertCommand(CommandKind::Help, "/help");
}

void test_command_unknown_maps_to_none(void) {
    assertCommand(CommandKind::None, "/foo");
    assertCommand(CommandKind::None, "hello");
    assertCommand(CommandKind::None, "");
}

void test_command_is_case_sensitive(void) {
    // Telegram delivers commands in lowercase; "/ON" must not trigger anything.
    assertCommand(CommandKind::None, "/ON");
    assertCommand(CommandKind::None, "/Status");
}

void test_command_requires_leading_slash(void) {
    assertCommand(CommandKind::None, "on");
    assertCommand(CommandKind::None, "status");
}

void test_command_null_is_none(void) {
    assertCommand(CommandKind::None, nullptr);
}

// ──────────────────────── parseCommand (arguments) ──────────────────────────

void test_parse_setip_extracts_argument(void) {
    const wol_core::ParsedCommand c = wol_core::parseCommand("/setip 192.168.18.50");
    TEST_ASSERT_EQUAL_INT(static_cast<int>(CommandKind::SetIp), static_cast<int>(c.kind));
    TEST_ASSERT_EQUAL_STRING("192.168.18.50", c.arg);
}

void test_parse_setip_trims_surrounding_blanks(void) {
    // Extra spaces must not reach the IPv4 validator, which rejects them.
    const wol_core::ParsedCommand c = wol_core::parseCommand("/setip   192.168.18.50  ");
    TEST_ASSERT_EQUAL_INT(static_cast<int>(CommandKind::SetIp), static_cast<int>(c.kind));
    TEST_ASSERT_EQUAL_STRING("192.168.18.50", c.arg);
    TEST_ASSERT_TRUE(wol_core::isValidIpv4(c.arg));
}

void test_parse_setip_without_argument_is_empty(void) {
    const wol_core::ParsedCommand c = wol_core::parseCommand("/setip");
    TEST_ASSERT_EQUAL_INT(static_cast<int>(CommandKind::SetIp), static_cast<int>(c.kind));
    TEST_ASSERT_EQUAL_STRING("", c.arg);
}

void test_parse_config_maps_to_config(void) {
    const wol_core::ParsedCommand c = wol_core::parseCommand("/config");
    TEST_ASSERT_EQUAL_INT(static_cast<int>(CommandKind::Config), static_cast<int>(c.kind));
    TEST_ASSERT_EQUAL_STRING("", c.arg);
}

void test_parse_uptime_maps_to_uptime(void) {
    const wol_core::ParsedCommand c = wol_core::parseCommand("/uptime");
    TEST_ASSERT_EQUAL_INT(static_cast<int>(CommandKind::Uptime), static_cast<int>(c.kind));
}

void test_parse_reboot_maps_to_reboot(void) {
    const wol_core::ParsedCommand c = wol_core::parseCommand("/reboot");
    TEST_ASSERT_EQUAL_INT(static_cast<int>(CommandKind::Reboot), static_cast<int>(c.kind));
}

void test_parse_argumentless_command_keeps_arg_empty(void) {
    const wol_core::ParsedCommand c = wol_core::parseCommand("/status");
    TEST_ASSERT_EQUAL_INT(static_cast<int>(CommandKind::Status), static_cast<int>(c.kind));
    TEST_ASSERT_EQUAL_STRING("", c.arg);
}

void test_parse_oversized_argument_is_dropped(void) {
    // Longer than MaxCommandArgSize: dropped, so validation rejects it downstream
    // instead of silently truncating into a different address.
    const wol_core::ParsedCommand c =
        wol_core::parseCommand("/setip 192.168.18.50000000000000000000000000000000");
    TEST_ASSERT_EQUAL_INT(static_cast<int>(CommandKind::SetIp), static_cast<int>(c.kind));
    TEST_ASSERT_EQUAL_STRING("", c.arg);
}

void test_parse_unknown_command_with_argument_is_none(void) {
    const wol_core::ParsedCommand c = wol_core::parseCommand("/foo bar");
    TEST_ASSERT_EQUAL_INT(static_cast<int>(CommandKind::None), static_cast<int>(c.kind));
}

void test_parse_null_is_none(void) {
    const wol_core::ParsedCommand c = wol_core::parseCommand(nullptr);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(CommandKind::None), static_cast<int>(c.kind));
    TEST_ASSERT_EQUAL_STRING("", c.arg);
}

// ────────────────────────── hostStatusFromPing ──────────────────────────────

void test_ping_alive_is_online(void) {
    TEST_ASSERT_EQUAL_INT(static_cast<int>(HostStatus::Online),
                          static_cast<int>(wol_core::hostStatusFromPing(true)));
}

void test_ping_dead_is_offline(void) {
    TEST_ASSERT_EQUAL_INT(static_cast<int>(HostStatus::Offline),
                          static_cast<int>(wol_core::hostStatusFromPing(false)));
}

// ───────────────────────────────── MAC ──────────────────────────────────────

void test_mac_valid_uppercase_parses_bytes(void) {
    uint8_t out[6] = {0};
    TEST_ASSERT_TRUE(wol_core::parseMac("A8:A1:59:88:E9:B0", out));
    const uint8_t expected[6] = {0xA8, 0xA1, 0x59, 0x88, 0xE9, 0xB0};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, out, 6);
}

void test_mac_valid_lowercase_parses_bytes(void) {
    uint8_t out[6] = {0};
    TEST_ASSERT_TRUE(wol_core::parseMac("aa:bb:cc:dd:ee:ff", out));
    const uint8_t expected[6] = {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, out, 6);
}

void test_mac_accepts_dash_separator(void) {
    uint8_t out[6] = {0};
    TEST_ASSERT_TRUE(wol_core::parseMac("00-11-22-33-44-55", out));
    const uint8_t expected[6] = {0x00, 0x11, 0x22, 0x33, 0x44, 0x55};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, out, 6);
}

void test_mac_rejects_bad_formats(void) {
    TEST_ASSERT_FALSE(wol_core::isValidMac(nullptr));
    TEST_ASSERT_FALSE(wol_core::isValidMac(""));
    TEST_ASSERT_FALSE(wol_core::isValidMac("AA:BB:CC:DD:EE"));        // missing groups
    TEST_ASSERT_FALSE(wol_core::isValidMac("AA:BB:CC:DD:EE:FF:00"));  // extra group
    TEST_ASSERT_FALSE(wol_core::isValidMac("AA:BB:CC:DD:EE:F"));      // 1-digit group
    TEST_ASSERT_FALSE(wol_core::isValidMac("AA:BB:CC:DD:EE:FFF"));    // 3-digit group
    TEST_ASSERT_FALSE(wol_core::isValidMac("GG:BB:CC:DD:EE:FF"));     // non-hex digit
    TEST_ASSERT_FALSE(wol_core::isValidMac("AABBCCDDEEFF"));          // no separators
    TEST_ASSERT_FALSE(wol_core::isValidMac("AA:BB:CC:DD:EE:FF "));    // trailing space
}

void test_mac_does_not_touch_out_on_failure_first_group(void) {
    // An immediate failure (invalid first group) must not write to out[0].
    uint8_t out[6];
    std::memset(out, 0x7E, sizeof(out));
    TEST_ASSERT_FALSE(wol_core::parseMac("ZZ:BB:CC:DD:EE:FF", out));
    TEST_ASSERT_EQUAL_UINT8(0x7E, out[0]);
}

// ───────────────────────────────── IPv4 ─────────────────────────────────────

void test_ipv4_valid_parses_octets(void) {
    uint8_t out[4] = {0};
    TEST_ASSERT_TRUE(wol_core::parseIpv4("192.168.1.50", out));
    const uint8_t expected[4] = {192, 168, 1, 50};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, out, 4);
}

void test_ipv4_boundaries(void) {
    uint8_t out[4] = {0};
    TEST_ASSERT_TRUE(wol_core::parseIpv4("0.0.0.0", out));
    const uint8_t zeros[4] = {0, 0, 0, 0};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(zeros, out, 4);

    TEST_ASSERT_TRUE(wol_core::parseIpv4("255.255.255.255", out));
    const uint8_t max[4] = {255, 255, 255, 255};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(max, out, 4);
}

void test_ipv4_rejects_bad_formats(void) {
    TEST_ASSERT_FALSE(wol_core::isValidIpv4(nullptr));
    TEST_ASSERT_FALSE(wol_core::isValidIpv4(""));
    TEST_ASSERT_FALSE(wol_core::isValidIpv4("192.168.1"));       // missing octet
    TEST_ASSERT_FALSE(wol_core::isValidIpv4("192.168.1.50.7"));  // extra octet
    TEST_ASSERT_FALSE(wol_core::isValidIpv4("192.168.1.256"));   // octet > 255
    TEST_ASSERT_FALSE(wol_core::isValidIpv4("192.168.1.1000"));  // >3 digits
    TEST_ASSERT_FALSE(wol_core::isValidIpv4("192.168..1"));      // empty octet
    TEST_ASSERT_FALSE(wol_core::isValidIpv4("192.168.1.50 "));   // trailing space
    TEST_ASSERT_FALSE(wol_core::isValidIpv4("192.168.1.a"));     // non-digit
    TEST_ASSERT_FALSE(wol_core::isValidIpv4("192.168.1.-1"));    // sign
}

// ─────────────────────────────── computeUptime ──────────────────────────────

void test_uptime_seconds_only(void) {
    const wol_core::Uptime u = wol_core::computeUptime(45);
    TEST_ASSERT_EQUAL_UINT32(0, u.days);
    TEST_ASSERT_EQUAL_UINT8(0, u.hours);
    TEST_ASSERT_EQUAL_UINT8(0, u.minutes);
}

void test_uptime_hours_and_minutes(void) {
    // 2h 5m 30s
    const wol_core::Uptime u = wol_core::computeUptime(2 * 3600 + 5 * 60 + 30);
    TEST_ASSERT_EQUAL_UINT32(0, u.days);
    TEST_ASSERT_EQUAL_UINT8(2, u.hours);
    TEST_ASSERT_EQUAL_UINT8(5, u.minutes);
}

void test_uptime_multiple_days(void) {
    // 3d 4h 12m
    const wol_core::Uptime u = wol_core::computeUptime(3UL * 86400 + 4UL * 3600 + 12UL * 60);
    TEST_ASSERT_EQUAL_UINT32(3, u.days);
    TEST_ASSERT_EQUAL_UINT8(4, u.hours);
    TEST_ASSERT_EQUAL_UINT8(12, u.minutes);
}

// ────────────────────────────── resetReasonText ─────────────────────────────

void test_reset_reason_known_values(void) {
    TEST_ASSERT_EQUAL_STRING("Power-on", wol_core::resetReasonText(1));
    TEST_ASSERT_EQUAL_STRING("Brownout (power dip)", wol_core::resetReasonText(9));
    TEST_ASSERT_EQUAL_STRING("Task watchdog", wol_core::resetReasonText(6));
}

void test_reset_reason_out_of_range_is_unknown(void) {
    TEST_ASSERT_EQUAL_STRING("Unknown", wol_core::resetReasonText(-1));
    TEST_ASSERT_EQUAL_STRING("Unknown", wol_core::resetReasonText(999));
}

// ─────────────────────────────── runner ─────────────────────────────────────

int main(int /*argc*/, char** /*argv*/) {
    UNITY_BEGIN();

    // commandForText
    RUN_TEST(test_command_on_maps_to_wake);
    RUN_TEST(test_command_wake_maps_to_wake);
    RUN_TEST(test_command_status_maps_to_status);
    RUN_TEST(test_command_start_and_help_map_to_help);
    RUN_TEST(test_command_unknown_maps_to_none);
    RUN_TEST(test_command_is_case_sensitive);
    RUN_TEST(test_command_requires_leading_slash);
    RUN_TEST(test_command_null_is_none);

    // parseCommand (arguments)
    RUN_TEST(test_parse_setip_extracts_argument);
    RUN_TEST(test_parse_setip_trims_surrounding_blanks);
    RUN_TEST(test_parse_setip_without_argument_is_empty);
    RUN_TEST(test_parse_config_maps_to_config);
    RUN_TEST(test_parse_uptime_maps_to_uptime);
    RUN_TEST(test_parse_reboot_maps_to_reboot);
    RUN_TEST(test_parse_argumentless_command_keeps_arg_empty);
    RUN_TEST(test_parse_oversized_argument_is_dropped);
    RUN_TEST(test_parse_unknown_command_with_argument_is_none);
    RUN_TEST(test_parse_null_is_none);

    // hostStatusFromPing
    RUN_TEST(test_ping_alive_is_online);
    RUN_TEST(test_ping_dead_is_offline);

    // MAC
    RUN_TEST(test_mac_valid_uppercase_parses_bytes);
    RUN_TEST(test_mac_valid_lowercase_parses_bytes);
    RUN_TEST(test_mac_accepts_dash_separator);
    RUN_TEST(test_mac_rejects_bad_formats);
    RUN_TEST(test_mac_does_not_touch_out_on_failure_first_group);

    // IPv4
    RUN_TEST(test_ipv4_valid_parses_octets);
    RUN_TEST(test_ipv4_boundaries);
    RUN_TEST(test_ipv4_rejects_bad_formats);

    // computeUptime
    RUN_TEST(test_uptime_seconds_only);
    RUN_TEST(test_uptime_hours_and_minutes);
    RUN_TEST(test_uptime_multiple_days);

    // resetReasonText
    RUN_TEST(test_reset_reason_known_values);
    RUN_TEST(test_reset_reason_out_of_range_is_unknown);

    return UNITY_END();
}
