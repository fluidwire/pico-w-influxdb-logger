# PICO-W-INFLUXDB-LOGGER — log sensor data from a Raspberry Pi Pico W to InfluxDB

IoT example by [Fluidwire](https://fluidwire.com/).

Connects a $6 Raspberry Pi Pico W to WiFi and pushes sensor readings to an InfluxDB 2.x bucket over HTTP using the line-protocol write API. That turns a tiny board into a time-series data source you can chart in InfluxDB or Grafana with no backend code of your own. The demo logs the RP2040's on-chip temperature via `analogReadTemp()` so it runs with zero extra wiring — swap `readSensors()` for your real sensor when you're ready.

## What it does

- Connects to WiFi using credentials in `config.h`
- Every 15 s, reads a temperature value
- POSTs it to InfluxDB in line protocol: `pico_w,device=pico-w-demo temp_c=23.50`
- Checks for the `204 No Content` success response and prints the result
- Reconnects automatically if WiFi drops

## Required hardware

- 1x Raspberry Pi Pico W (the **W** model — it has the WiFi radio)
- Nothing else for the demo (on-chip temperature sensor). Add your own sensor and update `readSensors()` when you're ready.
- A reachable InfluxDB 2.x server (self-hosted on your LAN, or InfluxDB Cloud)

## Required libraries

Install via the Arduino IDE Library Manager (**Sketch → Include Library → Manage Libraries…**):

- **ArduinoHttpClient** by Arduino

You also need the board core installed via **Boards Manager**: search for `Raspberry Pi Pico/RP2040` by Earle F. Philhower, III, then select **Raspberry Pi Pico W** as the board. The `WiFi` library and `analogReadTemp()` ship with that core.

## Setup

1. Copy `config.h.example` to `config.h`.
2. In InfluxDB, create a bucket and an **API token** with write access to it (**Load Data → API Tokens**). Note your org name, bucket name, and the token.
3. Edit `config.h` with your WiFi SSID/password and the InfluxDB host, port (usually `8086`), org, bucket, and token.
4. Select **Tools → Board → Raspberry Pi Pico W** and the correct port, then **Upload**.

## Expected output

Open **Tools → Serial Monitor**, baud rate **115200**:

```
WiFi: connecting to your-wifi-ssid .... OK, ip=192.168.1.42
Influx: wrote -> pico_w,device=pico-w-demo temp_c=23.51
Influx: wrote -> pico_w,device=pico-w-demo temp_c=23.62
```

In InfluxDB's Data Explorer, query the `pico_w` measurement in your bucket and you'll see the points arriving every 15 s.

## Troubleshooting

- **`write failed, HTTP 401`** — bad or missing token, or the token lacks write access to the bucket. Regenerate an All-Access or bucket-scoped write token.
- **`write failed, HTTP 404`** — wrong `INFLUX_ORG` or `INFLUX_BUCKET` name, or you're pointing at InfluxDB 1.x (which uses a different `/write` endpoint). This sketch targets InfluxDB **2.x**.
- **`write failed, HTTP 400`** — malformed line protocol. If you edit the body, keep the format `measurement,tag=value field=value` with a single space before the fields and no space after the comma.
- **No response / connection hangs** — `INFLUX_HOST` unreachable. Use the server's LAN IP (not `localhost`), confirm the port, and check a firewall isn't blocking it. For InfluxDB Cloud use the region host and port `443` (and a TLS client — see security note).
- **WiFi connect spins forever** — `WIFI_SSID` wrong, or a 5 GHz-only network. The Pico W radio is 2.4 GHz only.

## Security note

Don't commit `config.h` — it holds your WiFi password and InfluxDB token. The `.gitignore` already excludes it; only `config.h.example` is tracked. This demo writes over plain HTTP, which is fine on a trusted LAN. For InfluxDB Cloud or any write across the internet, use a TLS connection (`WiFiClientSecure` on port `443`) so your token isn't sent in the clear, and scope the token to write-only on a single bucket.

## License

MIT — see [LICENSE](LICENSE).

## Got stuck?

Drop by [fluidwire.com](https://fluidwire.com/) — we ship IoT building blocks and are happy to help.
