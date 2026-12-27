# HomeSense

Home sensors that send telemetry to Azure, and a public web app that shows the readings.

```text
devices/plant-monitor/   ESP8266 firmware (Arduino): DHT11, soil moisture, OLED
src/HomeSense.Web/       Blazor WebAssembly dashboard (MudBlazor)
src/HomeSense.Api/       Azure Functions API that queries Azure Data Explorer
src/HomeSense.Shared/    Models shared by the web app and the API
adx-setup.kql            Azure Data Explorer database schema
```

Every device publishes JSON through Azure IoT Hub and Event Hubs into one Azure Data Explorer table, so a new device or sensor needs no schema change.

## Azure pipeline

IoT Hub (free F1, 8,000 messages/day) routes every device message to the `telemetry` event hub of an Event Hubs Basic namespace (about $11/month). Run `adx-setup.kql` in the `HomeSense` database on a [free Azure Data Explorer cluster](https://aka.ms/kustofree). It creates `RawTelemetry` and flattens each message into `Readings(Timestamp, Device, Sensor, Metric, Field, Value)`.

Under **Data connections**, connect `telemetry` (consumer group `$Default`) to `RawTelemetry` using JSON and `RawTelemetryMapping`. Include the `x-opt-enqueued-time` system property for the reading timestamp.

Each sensor published every minute uses 1,440 messages per day, so the free hub fits five sensors.

## Web app

A public dashboard with no sign-in. It shows the latest value of every field, and charts for the last hour, 24 hours, 7 days or 30 days, and it refreshes every minute. A reading older than 3 minutes is shown in red. It is built for Azure Static Web Apps (Free): the Blazor WebAssembly app is the static content, and the Functions project is its managed API under `/api`.

| Endpoint | Returns |
|---|---|
| `GET /api/readings/latest` | The newest value of each device, sensor and field from the last 30 days. |
| `GET /api/readings/history?range=24h` | Averages for `1h`, `24h`, `7d` or `30d`, in about 120 points per field (at least 1 minute apart). |

### Run locally

Needs the .NET 10 SDK, Azure Functions Core Tools 4 and an `az login` account that can read the database. Set `KustoCluster` and `KustoDatabase` in `src/HomeSense.Api/local.settings.json` (git-ignored), then run each line in its own terminal:

```text
cd src/HomeSense.Api && func start
dotnet run --project src/HomeSense.Web --launch-profile http
npx @azure/static-web-apps-cli start http://localhost:5218 --api-devserver-url http://localhost:7071
```

Open <http://localhost:4280>; the Static Web Apps CLI proxies `/api` to the Functions host like Azure does.

### Deploy

Managed functions in Static Web Apps have no managed identity, so the API signs in to Azure Data Explorer as a service principal:

1. Create an app registration and a client secret in Microsoft Entra ID.
2. In the database, run `.add database HomeSense viewers ('aadapp=<client-id>;<tenant-id>')`.
3. Create a Static Web App (Free). In its environment variables, set `KustoCluster`, `KustoDatabase`, `AZURE_TENANT_ID`, `AZURE_CLIENT_ID` and `AZURE_CLIENT_SECRET`.
4. Publish both projects and deploy them with the app's deployment token in `SWA_CLI_DEPLOYMENT_TOKEN`:

```text
dotnet publish src/HomeSense.Web -c Release -o publish/web
dotnet publish src/HomeSense.Api -c Release -o publish/api
npx @azure/static-web-apps-cli deploy publish/web/wwwroot --api-location publish/api --api-language dotnetisolated --api-version 10.0 --env production
```

The client secret expires after the period chosen when it was created; renew it with `az ad app credential reset` and update `AZURE_CLIENT_SECRET`.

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
