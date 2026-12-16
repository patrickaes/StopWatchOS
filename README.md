# StopWatchOS

[![CI](https://github.com/patrickaes/StopWatchOS/actions/workflows/ci.yml/badge.svg)](https://github.com/patrickaes/StopWatchOS/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

Firmware for the **M5Stack StopWatch (C152)**: a small "OS" with a launcher and several apps,
focused on power efficiency and a clean separation of logic (engine) and rendering (view).

- Architecture & hardware: [docs/architecture.md](docs/architecture.md)
- Roadmap: [milestones](https://github.com/patrickaes/StopWatchOS/milestones) · [issues](https://github.com/patrickaes/StopWatchOS/issues) · [project board](https://github.com/users/patrickaes/projects/1)

## Requirements

- VS Code + the PlatformIO IDE extension (open **this folder**, the one containing `platformio.ini`)
- For the unit tests on the PC: a GCC on the `PATH` (on Windows e.g. WinLibs/MinGW-w64)
- On Windows, build from PowerShell or VS Code, not from Git Bash (the ESP-IDF tools refuse MSys)

## Build, flash, test

```sh
pio run -e stopwatch                # build the firmware
pio run -e stopwatch -t upload      # flash
pio device monitor                  # serial output
pio test -e native                  # engine tests on the PC (no hardware)
```

Prebuilt firmware images are available under [Releases](https://github.com/patrickaes/StopWatchOS/releases)
(flash `firmware.factory.bin` at address `0x0`).

## Structure

```
src/
  main.cpp        hardware init, wiring, input → events
  core/           App interface, AppManager, events, ResourceRequest
  services/       power, haptics (later audio, BLE, time, settings)
  board/          hardware workarounds (e.g. cold-boot display fix, M5GFX#466)
  apps/breath/    BreathEngine (logic) · BreathView (M5GFX) · BreathApp (glue)
test/             Unity tests for the engines
scripts/          helper scripts (e.g. personal data check)
docs/
```

## Development

Set up the Git hooks ([pre-commit](https://pre-commit.com)) before your first commit:

```sh
uv tool install pre-commit      # or: pipx install pre-commit
pre-commit install              # installs the pre-commit, commit-msg and pre-push hooks
```

Among other things, the hooks check for secrets ([gitleaks](https://github.com/gitleaks/gitleaks)),
private keys, large files and personal data (`scripts/check_personal_data.py`).
An optional, **local** denylist with your own terms lives outside the repo at
`~/.config/stopwatchos/denylist.txt` (path configurable via `STOPWATCHOS_DENYLIST`).

Workflow: one branch per issue (e.g. `feat/4-breath-engine`), pull request with `Closes #4`,
merge once CI is green.

## License

[MIT](LICENSE)
