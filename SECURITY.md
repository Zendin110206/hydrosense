**English** | [Bahasa Indonesia](SECURITY.id.md)

# Security policy

HydroSense is a student prototype that switches real pumps. Read this page before leaving it running.

## Supported versions

| Version | Supported |
|---|---|
| 0.1.x (pre-release) | yes |

## Reporting a vulnerability

Use **Security → Report a vulnerability** in this repository (GitHub private vulnerability reporting). Please do not open a public issue for a security problem, and never include passwords, tokens or the address of a personal service in a report.

## Secrets

- The WiFi credentials, the Telegram bot token and chat id, and the Google Apps Script address and token live only in `firmware/HydroSense/rahasia.h`, on the laptop that uploads the firmware. Git ignores that file; the repository only holds the empty template `rahasia_contoh.h`.
- The Google Sheets token is also stored in the Script Properties of the Apps Script project, never in the code.
- The web dashboard is public code that runs in every visitor's browser, so it holds no secret: only the broker address, the topic names, the device IDs, and the Apps Script address used for reading the history. Reading the history needs no token; writing a row still needs the token that only the device knows.
- If a secret leaks: revoke the bot token with @BotFather (`/revoke`), change the `SHEETS_TOKEN` script property, change the WiFi password, update `rahasia.h`, and upload the firmware again.

## Known limitations

These are accepted for supervised tests only:

1. **Public MQTT broker without login or TLS.** The device connects to `broker.hivemq.com` on port 1883 without a password and without encryption. Anyone can read the data topics.
2. **Readable command topic.** The device ID and the topic names are in this public repository, so anyone can publish pump commands.
3. **HTTPS without certificate checks.** The Telegram and Google Sheets requests use `setInsecure()`: the connection is encrypted, but the server's identity is not verified.
4. **Token in the request address.** The Google Sheets token travels as a URL parameter.
5. **No login on the web dashboard.** Anyone who opens the dashboard can use the pump controls, the same as any MQTT client. The website adds no protection of its own and does not pretend to.
6. **The history can be read by anyone with the Apps Script address.** It contains readings and pump states only.

## What still protects the pumps

The safety rules run on the ESP32 and apply to every command, whoever sends it:

- `sir:off` and `isi:off` always stop a pump. `sir:on` is rejected while the level is low or the level sensor has failed.
- The refill pump never runs with a full tank, a failed level sensor or an active ISI GAGAL alarm. Each cycle must raise the water 2 cm in every 90 seconds and ends after at most 10 minutes.
- A failed level sensor stops both pumps. All of this keeps working without network.

A stranger could still switch the pumps off or change their modes, so do not leave the rack unattended while it uses the public broker.

## Planned improvements

- A private broker with a username, password and TLS, or at least a device ID kept in `rahasia.h` instead of the code.
- Certificate checking for the Telegram and Google Sheets connections.
- Sending the Google Sheets token in the request body instead of the address.
