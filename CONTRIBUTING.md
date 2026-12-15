**English** | [Bahasa Indonesia](CONTRIBUTING.id.md)

# Contributing

How the HydroSense team works in this repository.

## Workflow

1. Start from an up-to-date `main` and create a branch:

   ```sh
   git switch main
   git pull
   git switch -c docs/short-description
   ```

2. Name the branch `feat/…`, `fix/…`, `docs/…`, `ci/…`, `chore/…`, `refactor/…` or `test/…`, followed by a short English description in kebab-case, for example `docs/hardware-guide`. One purpose per branch.
3. Make small commits in the format below. Stage files by name and check `git status` before every commit.
4. Push the branch and open a pull request into `main`. Fill in the template, including what is not verified yet.
5. Wait for CI. If a check is red, fix it on the same branch.
6. After the review (a teammate, or a final "LGTM" from the author after checking the diff once more), the pull request is **squash merged** and the branch is deleted.

`main` is protected: every change reaches it through a pull request with passing checks.

## Commit messages and pull request titles

Format: `type(scope): description`. English, imperative ("add", not "added"), starting with a lowercase letter, no period at the end, at most 100 characters. An optional body explains *why*.

| | Allowed values |
|---|---|
| Types | `feat`, `fix`, `docs`, `refactor`, `test`, `build`, `ci`, `chore`, `style`, `perf`, `revert` |
| Scopes | `firmware`, `device-test`, `apps-script`, `simulation`, `hardware`, `docs`, `ci`, `deps`, `repo`, `web` |

Examples:

```text
feat(firmware): add HydroSense ESP32 firmware
docs(hardware): document pin map, power rails, and board headers
fix(firmware): keep both pumps off when the level sensor is not trusted
```

CI checks the pull request title, and the squash commit on `main` takes that title.

## Code conventions

- Arduino C++ for Arduino IDE, one tab per job (sensors, status, pumps, display, network, services).
- Every number that may change goes into `konfigurasi.h`; every secret goes into `rahasia.h`, whose template is `rahasia_contoh.h`.
- Identifiers, comments and Serial texts in Indonesian, short and clear.
- No long `delay()` in `loop()`; schedule work with `millis()`.
- No new library without a reason written in the pull request, and a pinned version in CI and in [getting started](docs/getting-started.md).
- A change to pump safety also updates [architecture](docs/architecture.md); a change to messages also updates the [MQTT contract](docs/mqtt-contract.md).

Website (`web/`):

- Plain HTML, CSS and JavaScript. No framework, no build step, no package manager: the files in `web/` are the files the browser loads.
- Only the two libraries in `web/vendor/` (MQTT.js and Chart.js), with pinned versions and their licenses. A new library needs a written reason.
- One file per job, named like the firmware tabs; every setting in `web/js/konfigurasi.js`. Screen text in Indonesian.
- `web/js/koneksi.js` stays the easiest file to read: from top to bottom, plain functions, a comment before every step.
- The website follows the [MQTT contract](docs/mqtt-contract.md) exactly: it shows what the device reports, never computes a status itself, never shows a command result before the ack, and never publishes a command with the retain flag.
- No secret in `web/`: the website is public code.

## Compile locally

In Arduino IDE, open the sketch and click **Verify** for both boards. With arduino-cli (the copy bundled with Arduino IDE works too), from the repository root:

```sh
arduino-cli compile --fqbn esp32:esp32:esp32 --build-path ../build/esp32 firmware/HydroSense
arduino-cli compile --fqbn esp32:esp32:esp32doit-devkit-v1 --build-path ../build/doit firmware/HydroSense
```

Do the same for `firmware/uji_perangkat` and `simulation/wokwi/sketch`. Keep build folders outside the repository.

## Run the website locally

From the repository root:

```sh
python -m http.server 8000 --directory web
```

Open http://localhost:8000 and choose **Simulasi Wokwi** (or open http://localhost:8000/?alat=wokwi). Start the [Wokwi simulation](simulation/wokwi/README.md) to see live data. Check the page at phone and laptop widths before opening a pull request. Details: [docs/web-dashboard.md](docs/web-dashboard.md).

## Wokwi sketch

`simulation/wokwi/sketch/sketch.ino` is generated. After changing anything in `firmware/HydroSense/`, run this from the repository root and commit the result:

```sh
python tools/buat_sketch_wokwi.py
```

CI runs the same script with `--check` and fails when the sketch is out of date.

## Documents

Every document has an English file (`name.md`) and an Indonesian twin (`name.id.md`) with the same structure and meaning. Diagrams follow the same rule: `docs/images/name.webp` (English labels) and `name.id.webp` (Indonesian labels); screenshots of real program output stay as they are. Update both in the same pull request. A status statement carries a date and says how it was verified: compiled, simulated, or tested on hardware.

## Secrets

Never commit `rahasia.h`, WiFi passwords, bot tokens, the Sheets token, phone numbers or student ID numbers. The only Apps Script address allowed in the repository is the one in `web/js/konfigurasi.js`, used by the website to read the history; writing still needs the token. `.gitignore` ignores every `rahasia.h`. If a secret is pushed by mistake, change it at its source first (new token, new password), then remove it from the repository. See [SECURITY.md](SECURITY.md).
