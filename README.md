# TemperatureHttpClientAndLight

ESP8266 (NodeMCU v2) firmware that dims three LED matrices, switches them off on a timer, reads a
DS18B20 temperature sensor and reports the temperature to a home server. It is controlled from a
web page served by the board and, for other devices such as the HomeVoice assistant, over a small
HTTP API.

## Features

- Three LED matrices (front, middle, back) with smooth PWM dimming, 0–100 %.
- Off timer: all matrices switch off after the chosen number of minutes.
- DS18B20 temperature, read every 2 min and sent to `TEMPERATURE_SERVER_URL` every 10 min.
- Web page with sliders over WebSocket `/ws`, offline warning.
- HTTP API: `/api/state`, `/api/light`, `/api/timer` (see [Interfaces](#interfaces)).
- OTA firmware upload.

## Hardware and software

- NodeMCU v2 (ESP8266), DS18B20, three LED matrices driven by PWM, status LED, buzzer.
- [PlatformIO](https://platformio.org) Core 6 with the `espressif8266` platform (Arduino).
- Host tests need a native C++ compiler (`clang` or `gcc`).

## Repository structure

| Path | Contents |
| --- | --- |
| `include/`, `src/` | headers and sources, split into `domain`, `application`, `infrastructure`, `presentation` |
| `src/presentation/api/` | HTTP API: `LightApiProtocol` (validation and JSON, no Arduino types) and `LightApiController` (routes) |
| `data/` | web page, uploaded to LittleFS |
| `test/native/` | host tests (Unity) |
| `test/test_main.cpp` | old AUnit draft, not built |

## Initial setup

```bash
cp src/infrastructure/env.cpp.example src/infrastructure/env.cpp
```

Then fill in `env.cpp` (see below).

## Configuration and secrets

`src/infrastructure/env.cpp` is git-ignored and holds Wi-Fi credentials, the static IP, the OTA
password, pins, periods and the temperature server address. `env.cpp.example` lists every value
with placeholders.

## Build and test

From the repository root:

```bash
pio run -e nodemcuv2      # firmware
pio test -e native        # host tests of the HTTP API protocol
```

## Interfaces

### HTTP API

Parameters go in the query string (`?zone=all&level=50`) or in a form body. Every response is JSON.

| Request | Effect |
| --- | --- |
| `GET /api/state` | returns the state |
| `POST /api/light?zone=<all\|front\|middle\|back>&level=<0..100>` | sets the target level of a zone in percent; returns the new state |
| `POST /api/timer?minutes=<0..240>` | switches all matrices off after `minutes`; `0` cancels the timer; returns the new state |

State:

```json
{"levels":{"all":50,"front":50,"middle":50,"back":50},"timer_remaining_s":1795,"temperature_c":3.25}
```

- `levels`: target levels in whole percent; the matrices reach them over ~2 s. `all` is `null`
  when the zones differ.
- `timer_remaining_s`: seconds until the off timer fires, rounded up; `null` when no timer is set.
- `temperature_c`: last sensor reading, two decimals; `null` before the first read or when the
  sensor is missing (DS18B20 reports -127 °C).

Errors: `400` with `{"error":"<code>"}`, where the code is `missing_zone`, `unknown_zone`,
`missing_level`, `invalid_level`, `missing_minutes` or `invalid_minutes`. Numbers must be plain
decimal digits. Nothing changes unless every parameter is valid. After a successful change the
board pushes the new state to open web pages.

```bash
curl http://<board-ip>/api/state
curl -X POST 'http://<board-ip>/api/light?zone=all&level=50'
curl -X POST 'http://<board-ip>/api/timer?minutes=30'
```

The API and the WebSocket have no authentication: anyone on the local network can use them.

### WebSocket `/ws`

Used by the web page. Text commands `<n>s<value>`: `1s` all matrices, `3s`/`4s`/`5s` front,
middle, back (percent), `2s` off timer in minutes; `getValues` requests the state. The board
replies with `{"sliderValue1": ..., "sliderValue6": <temperature>}`.

## Hardware connections

Pins are set in `env.cpp`; the example uses D0/D1/D2 for the front/middle/back matrices, D5 for
the DS18B20, D6 for the status LED and D7 for the buzzer.

## Deployment

`platformio.ini` uploads over OTA to `upload_port`. Firmware and the web page are separate:

```bash
pio run -e nodemcuv2 -t upload     # firmware
pio run -e nodemcuv2 -t uploadfs   # web page in data/
```

For a first upload over USB, switch `upload_protocol` to `esptool`.

## Diagnostics and troubleshooting

Serial log at 115200 baud shows Wi-Fi, WebSocket and temperature events. `GET /api/state` shows
the current levels, timer and temperature.

## Known limitations

- Levels and the timer are not persisted: after a restart the matrices are off and no timer runs.
- On the web page, setting the timer slider to 0 switches the light off at once instead of
  cancelling the timer.
- The API and WebSocket are open to the local network.

## Engineering guidance

See `TECHNICAL_CONTEXT.md` in the parent IoT workspace.
