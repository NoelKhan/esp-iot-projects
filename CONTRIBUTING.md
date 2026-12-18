# Contributing to esp-iot-projects

Thanks for your interest! This is a collection of small PlatformIO sketches for ESP32 and
ESP8266 boards. CI proves each one compiles; nobody has run most of them on hardware, so
reports from real boards are the most useful contribution.

## Getting started

You need Python 3.10+ and about 3 GB of disk for the toolchains (PlatformIO downloads them on
the first build).

```bash
make setup                                  # .venv with PlatformIO + simulation deps
make build P=02-intermediate/pir-motion     # compile one project
bash ci/run.sh --fast                       # layout and BUILD_STATUS.md checks, no toolchain
bash ci/run.sh                              # then compile every project with ci/build_all.sh (slow)
```

## Ground rules

- **A project is a folder** `NN-track/<name>/` with `platformio.ini` (with `default_envs`),
  `src/main.cpp` and a `README.md` (what it does, parts, wiring). Run `bash ci/build_all.sh` so it appears in `BUILD_STATUS.md`.
- **It must build** with `pio run` for its default env. CI enforces this.
- **No real credentials.** Wi-Fi SSIDs, passwords, API keys and tokens stay as placeholders
  (`YOUR_WIFI_SSID`, `YOUR_API_KEY`). Reviewers reject anything that looks real.
- **Be honest in the README.** Say whether you ran it on a board, and which one.
- **No offensive Wi-Fi tools** (deauthers, credential-capturing portals). They won't be merged.

## Pull requests

- One change per pull request, with a short what and why.
- Commit messages follow [Conventional Commits](https://www.conventionalcommits.org/).

How changes land: this repository is published from the maintainer's main workspace. Accepted
pull requests are applied there with your authorship kept, then synced back here, so your PR may be
closed as "merged upstream" instead of merged with the button.
