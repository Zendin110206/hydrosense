# Changelog

All notable changes to HydroSense are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- Web dashboard (PWA) in `web/`: live readings and statuses over MQTT, pump control that shows the device's reply (ack), live and history charts, CSV download, a switch between the real device and the Wokwi simulation, and an offline start from the cache.
- GitHub Pages workflow that publishes `web/`.
- Guide `docs/web-dashboard.md` in English and Indonesian.
- Backup WiFi network in `rahasia.h`; the device tries both networks in turn until one connects.
- Read action `aksi=riwayat` in `apps-script/Code.gs` for the website's history; writing is unchanged.

### Changed

- README, contributing guide, security policy, testing, MQTT contract and Apps Script guide describe the website.
- CI accepts the `web` scope in pull request titles.
- The documentation and the website describe the first run on the real board, which uses an HC-SR04.

### Fixed

- The website now connects over mobile data. It uses `mqtt-dashboard.com`, an IPv4-only name for the same HiveMQ broker; the firmware is unchanged.
- LCD: the display is set up again when it is reconnected, and a missing LCD no longer slows down the sensors and pumps.
- LCD: the pump modes on the third page line up.

## [0.1.0] - 2026-12-13

Pre-release: compiled and simulated, not yet tested on hardware.

### Added

- ESP32 firmware: four sensors with fault detection, four status levels, circulation and refill pump control with safety rules in every mode, LCD, LEDs and buzzer, MQTT data with commands and replies, Telegram alerts, and Google Sheets logging.
- On-site hardware test sketch with a serial menu.
- Google Apps Script receiver for Google Sheets.
- Wokwi simulation, with a script that builds the simulation sketch from the firmware.
- Documentation in English and Indonesian, with every diagram in both languages: hardware, getting started, architecture, MQTT contract, calibration, and testing.
- CI that compiles every sketch for two ESP32 boards with pinned versions, keeps the Wokwi sketch in sync, and checks pull request titles.

[Unreleased]: https://github.com/Zendin110206/hydrosense/compare/v0.1.0...HEAD
[0.1.0]: https://github.com/Zendin110206/hydrosense/releases/tag/v0.1.0
