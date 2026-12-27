#pragma once

#include <ArduinoJson.h>
#include <optional>
#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <WiFiClientSecure.h>
#include "SensorField.hpp"

class TelemetryClass {
public:
    TelemetryClass() = default;
    TelemetryClass(const TelemetryClass&) = delete;
    TelemetryClass& operator=(const TelemetryClass&) = delete;

    void begin(const SensorConfig* sensors, size_t sensorCount);
    void loop();

    template <typename Reading>
    void publish(const char* sensorId, const Reading& reading) {
        JsonDocument doc = reading.toJson();
        doc["device"] = deviceId;
        doc["sensor"] = sensorId;
        doc["metric"] = Reading::METRIC;
        if (!publishJson(doc))
            Serial.printf("ERROR: Failed to publish MQTT reading for %s!\n", sensorId);
    }

    uint32_t publishCount() const { return published; }

    std::optional<IPAddress> address() const {
        if (WiFi.status() != WL_CONNECTED)
            return std::nullopt;
        return WiFi.localIP();
    }

private:
    void publishConfig();
    bool publishJson(const JsonDocument& doc);

    BearSSL::X509List trustAnchors;
    BearSSL::X509List clientCertificate;
    BearSSL::PrivateKey clientPrivateKey;
    BearSSL::WiFiClientSecure network;
    PubSubClient client = PubSubClient(network);

    String deviceId;
    String username;
    String topic;

    const SensorConfig* sensors = nullptr;
    size_t sensorCount = 0;

    unsigned long lastMqttAttempt = 0;
    uint32_t published = 0;
};

extern TelemetryClass Telemetry;
