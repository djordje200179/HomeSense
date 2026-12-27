#include "Telemetry.hpp"
#include <ArduinoJson.h>
#include "Clock.hpp"
#include "Config.hpp"
#include "Secrets.hpp"

static_assert(sizeof(secrets::MQTT_CA_CERT) > 1, "MQTT CA certificate must be configured in Secrets.hpp.");
static_assert(sizeof(secrets::MQTT_CLIENT_CERT) > 1, "MQTT client certificate must be configured in Secrets.hpp.");
static_assert(sizeof(secrets::MQTT_PRIVATE_KEY) > 1, "MQTT private key must be configured in Secrets.hpp.");

TelemetryClass Telemetry;

void TelemetryClass::publishConfig() {
    JsonDocument doc;
    doc["device"] = deviceId;
    doc["schema_version"] = cfg::MQTT_SCHEMA_VERSION;
    doc["room"] = cfg::ROOM;
    for (size_t i = 0; i < sensorCount; i++) {
        const SensorConfig& sensor = sensors[i];

        JsonObject config = doc["sensors"][sensor.sensorId].to<JsonObject>();
        config["metric"] = sensor.metric;

        for (const SensorField& field : sensor.fields)
            config["units"][field.name] = field.unit;
    }

    if (doc.overflowed()) {
        Serial.println(F("ERROR: Failed to build MQTT configuration!"));
        return;
    }

    if (!publishJson(doc))
        Serial.println(F("ERROR: Failed to publish MQTT configuration!"));
}

void TelemetryClass::begin(const SensorConfig* sensors, size_t sensorCount) {
    this->sensors = sensors;
    this->sensorCount = sensorCount;

    deviceId = "esp-" + String(ESP.getChipId(), HEX);
    username = String(cfg::MQTT_BROKER) + "/" + deviceId + "/?api-version=2021-04-12";
    topic    = "devices/" + deviceId + "/messages/events/%24.ct=application%2Fjson&%24.ce=utf-8";

    WiFi.mode(WIFI_STA);
    WiFi.begin(secrets::WIFI_SSID, secrets::WIFI_PASS);

    trustAnchors.append(secrets::MQTT_CA_CERT);
    network.setTrustAnchors(&trustAnchors);
    network.setSSLVersion(BR_TLS12, BR_TLS12);
    clientCertificate.append(secrets::MQTT_CLIENT_CERT);
    clientPrivateKey.parse(secrets::MQTT_PRIVATE_KEY);
    if (clientPrivateKey.isRSA())
        network.setClientRSACert(&clientCertificate, &clientPrivateKey);
    else
        network.setClientECCert(&clientCertificate, &clientPrivateKey, BR_KEYTYPE_SIGN, BR_KEYTYPE_EC);

    client.setServer(cfg::MQTT_BROKER, cfg::MQTT_PORT);
    client.setSocketTimeout(cfg::MQTT_SOCKET_TIMEOUT_S);
    client.setBufferSize(cfg::MQTT_BUFFER_SIZE);
}

void TelemetryClass::loop() {
    if (client.connected()) {
        client.loop();
        return;
    }
    if (WiFi.status() != WL_CONNECTED || !Clock.now())
        return;
    if (millis() - lastMqttAttempt < cfg::MQTT_RECONNECT_INTERVAL_MS)
        return;

    if (client.connect(deviceId.c_str(), username.c_str(), nullptr)) {
        Serial.println(F("MQTT connected."));
        publishConfig();
    } else {
        Serial.printf("ERROR: MQTT connection failed (MQTT %d, TLS %d).\n", client.state(), network.getLastSSLError());
        network.stop();
    }
    lastMqttAttempt = millis();
}

bool TelemetryClass::publishJson(const JsonDocument& doc) {
    String payload;
    serializeJson(doc, payload);
    if (!client.publish(topic.c_str(), payload.c_str()))
        return false;
    ++published;
    return true;
}
