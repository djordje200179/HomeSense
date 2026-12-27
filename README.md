# HomeSense

Home sensors that send telemetry to Azure. A family web app to view the readings is planned.

```text
devices/plant-monitor/   ESP8266 firmware (Arduino): DHT11, soil moisture, OLED
adx-setup.kql            Azure Data Explorer database schema
```

Every device publishes JSON through Azure IoT Hub and Event Hubs into one Azure Data Explorer table, so a new device or sensor needs no schema change.

## Azure pipeline

IoT Hub (free F1, 8,000 messages/day) routes every device message to the `telemetry` event hub of an Event Hubs Basic namespace (about $11/month). A free Azure Data Explorer cluster (<https://aka.ms/kustofree>) reads it through an Event Hubs data connection. Run `adx-setup.kql` in the cluster's database first: it creates `RawTelemetry` and flattens each message into `Readings(Timestamp, Device, Sensor, Metric, Field, Value)`.

Each sensor published every minute uses 1,440 messages per day, so the free hub fits five sensors.

## plant-monitor

ESP8266 climate and soil-moisture monitor with an OLED, Serial Plotter, and Azure IoT Hub (MQTT) telemetry. Both sensors are sampled during setup, then every 30 seconds. If the DHT11 is not ready at startup, the display shows placeholders until the first successful climate reading.

The built-in LED flashes for 200 ms per successful MQTT publish, with a 200 ms gap between flashes. Expect one flash for configuration on connection and two each minute when both sensors publish. A flash confirms a local write, not delivery to Azure (QoS 0).

### Libraries

Install through Arduino IDE's Library Manager:

- DHT sensor library
- Adafruit SSD1306
- arduino-timer
- ArduinoJson 7
- PubSubClient 2.8

### Setup

1. Install ESP8266 core 3.1.2 and select the WeMos D1 R1 (`esp8266:esp8266:d1`).
2. Copy `Secrets.example.hpp` to `Secrets.hpp` (git-ignored) in `devices/plant-monitor/` and set the Wi-Fi credentials and TLS certificates.
3. Configure the IoT Hub hostname, room, and sensor settings in `Config.hpp`; calibrate the soil sensor's dry/wet values.
4. Open `devices/plant-monitor/plant-monitor.ino` in Arduino IDE, then build and upload. With the CLI: `arduino-cli compile --fqbn esp8266:esp8266:d1 devices/plant-monitor`.

### Secure MQTT connection

MQTT uses TLS 1.2 and a self-signed X.509 client certificate to authenticate to Azure IoT Hub. In `Secrets.hpp`, set `MQTT_CA_CERT` to PEM strings of the DigiCert Global Root G2 and Microsoft RSA Root Certificate Authority 2017 roots (Microsoft recommends trusting both; concatenate them), and `MQTT_CLIENT_CERT` and `MQTT_PRIVATE_KEY` to the device's RSA certificate and key. Register the device in the hub as `esp-<chip-id>` with `x509_thumbprint` authentication and the certificate's SHA-256 thumbprint; the MQTT user name is built from the hub hostname and device ID.

MQTT waits for a clock value of 2026-01-01 UTC or later; Wi-Fi and sensors keep running, and MQTT and Wi-Fi reconnect automatically.

### MQTT format

Device ID is `esp-<chip-id>`. Every message is a JSON body sent to `devices/<device>/messages/events/` with QoS 0, not retained (IoT Hub doesn't keep retained messages) and not timestamped (Event Hubs adds `x-opt-enqueued-time`). Azure Data Explorer ignores message properties, so each body carries its own `device`. There is no status topic; use IoT Hub's connection state.

Configuration is republished after each connection. Default configuration:

```json
{
  "device": "esp-9faa57",
  "schema_version": 1,
  "room": "bedroom",
  "sensors": {
    "dht-1": {
      "metric": "climate",
      "units": {
        "temperature": "degC",
        "humidity": "%"
      }
    },
    "soil-1": {
      "metric": "soil",
      "units": {
        "moisture": "%"
      }
    }
  }
}
```

Sensor IDs come from `Config.hpp`. Reading payloads; the firmware adds `device`, `sensor` and `metric` to each:

| Default sensor ID | Example payload | Meaning |
|---|---|---|
| `dht-1` | `{"temperature":22.4,"humidity":48.0,"device":"esp-9faa57","sensor":"dht-1","metric":"climate"}` | Temperature in degrees Celsius and relative humidity in percent. |
| `soil-1` | `{"moisture":63,"device":"esp-9faa57","sensor":"soil-1","metric":"soil"}` | Calibrated relative moisture: 0% at the dry ADC reference and 100% at the wet reference, clamped to this range. This is not volumetric water content. |

Readings publish only after a successful sample; a failed DHT read leaves the last good value cached.
