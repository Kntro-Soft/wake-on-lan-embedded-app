# Contributing

Thanks for your interest! This document describes how to work on
`wake-on-lan-embedded-app`.

## Requirements

- **PlatformIO Core** — install instructions in the
  [README](../README.md#toolchain-setup) (standalone CLI or VS Code extension)
- Git
- An ESP32 board to test on real hardware

## Local setup

```bash
git clone https://github.com/Kntro-Soft/wake-on-lan-embedded-app.git
cd wake-on-lan-embedded-app
cp .env.example .env      # fill in your values (never committed)
./scripts/build.sh        # or ./scripts/build.ps1 on Windows
```

## Build, upload and test

```bash
./scripts/build.ps1              # build
./scripts/build.ps1 -Upload      # build + upload to the ESP32
./scripts/build.ps1 -Upload -Monitor   # + serial monitor (115200)

pio test -e native               # run the host unit tests (no hardware)
```

Before opening a PR, make sure it **builds** (`pio run`), the native tests pass
(`pio test -e native`), and, if you have hardware, that the `/on` and `/status`
flow works.

## Project structure

Layered Modest IoT Nano architecture (see [README](../README.md#architecture)):
`config` · `lib/ModestIoT` (framework, **do not modify**) · `communication` ·
`actuators` · `sensors` · `device`. The pure, host-testable logic lives in
`lib/wol_core`.

## Branching model (Gitflow)

| Branch            | Purpose                                          |
|-------------------|--------------------------------------------------|
| `main`            | Stable releases. Only merged from `develop`.     |
| `develop`         | Integration and daily work. Base for PRs.        |
| `feature/<topic>` | New features (from `develop`).                   |
| `bugfix/<topic>`  | Fixes during development.                         |
| `hotfix/<topic>`  | Urgent fixes (from `main`).                       |
| `release/<ver>`   | Stabilization before a release.                  |

## Commit convention (Conventional Commits)

```
<type>(<scope>): <short description>
```

- **Types:** `feat`, `fix`, `refactor`, `docs`, `test`, `build`, `ci`, `chore`, `style`, `perf`
- **Scopes** (project modules): `framework`, `communication`, `actuator`,
  `sensor`, `device`, `config`, `core`, `build`, `ci`, `docs`
- Examples:
  - `feat(communication): add /status command handling`
  - `fix(actuator): correct broadcast address for magic packet`
  - `docs(readme): add BIOS troubleshooting section`

## Pull Requests

1. Branch off `develop` and open the PR **against `develop`** (never `main`).
2. One logical change per PR.
3. It must **build** and pass CI.
4. Update `CHANGELOG.md` under `[Unreleased]`.
5. **No secrets** in the diff (make sure no `.env` or tokens slipped in).
6. Requires >=1 approval from a CODEOWNER.

## Updating the CHANGELOG

Follow [Keep a Changelog](https://keepachangelog.com/). Add your entry under
`## [Unreleased]` in the matching category (`Added`, `Changed`, `Fixed`...).

## Code style

- UTF-8, LF line endings, 4 spaces (no tabs) — see `.editorconfig`.
- Naming: `PascalCase` (classes), `camelCase` (functions/variables),
  `UPPER_SNAKE_CASE` (constants/macros), `snake_case` (config files).
- Do not modify `lib/ModestIoT/` (framework vendored under CC BY-ND 4.0).
