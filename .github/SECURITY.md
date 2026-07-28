# Security Policy

## Supported versions

While the project is in an early (`alpha`) stage, only the latest version of the
`main` branch receives security fixes.

## Reporting a vulnerability

**Do not open a public issue for vulnerabilities.** Use the
**Security → Report a vulnerability** tab (GitHub Private Vulnerability Reporting)
of this repository, or contact the maintainers privately.

Include: description, impact, steps to reproduce and, if you can, a proposed
mitigation. We will try to respond within a reasonable time frame and keep you
posted on the progress.

## Project security notes

- **Never** commit `.env`, Telegram tokens or WiFi passwords. They are in
  `.gitignore`; if a secret leaks, **rotate it immediately** (revoke the token in
  @BotFather, change the WiFi password).
- The bot only obeys the authorized `TELEGRAM_CHAT_ID`; keep that check.
- Wake-on-LAN only **powers on** the machine; the actual authentication is your
  remote-desktop tool's responsibility. Protect it with a strong password and 2FA
  if possible.
