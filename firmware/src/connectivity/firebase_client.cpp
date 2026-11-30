// =============================================================================
// connectivity/firebase_client.cpp — Async Firebase RTDB client implementation
// =============================================================================
#include "connectivity/firebase_client.h"
#include <ArduinoJson.h>
#include <string.h>
#include <math.h>

// Timeout guard so a lost async callback never leaves _readingUploadPending stuck
static const unsigned long UPLOAD_PENDING_TIMEOUT_MS = 15000UL;

FirebaseClientWrapper* FirebaseClientWrapper::s_instance = nullptr;

FirebaseClientWrapper::FirebaseClientWrapper()
    : _apiKey(nullptr),
      _databaseUrl(nullptr),
      _deviceEmail(nullptr),
      _devicePassword(nullptr),
      _deviceId(nullptr),
      _firmwareVersion("1.0.0"),
      _credentialsConfigured(false),
      _appInitialized(false),
      _readingUploadPending(false),
      _uploadStartedMs(0),
      _aClient(_sslClient),
      _userAuth(nullptr),
      _configCb(nullptr),
      _readingCb(nullptr)
{
    s_instance = this;
}

void FirebaseClientWrapper::begin(const char* apiKey,
                                  const char* databaseUrl,
                                  const char* deviceEmail,
                                  const char* devicePassword,
                                  const char* deviceId,
                                  const char* firmwareVersion) {
    _apiKey          = apiKey;
    _databaseUrl     = databaseUrl;
    _deviceEmail     = deviceEmail;
    _devicePassword  = devicePassword;
    _deviceId        = deviceId;
    _firmwareVersion = firmwareVersion ? firmwareVersion : "1.0.0";

    if (!_apiKey || strlen(_apiKey) == 0 ||
        strcmp(_apiKey, "YOUR_FIREBASE_WEB_API_KEY_HERE") == 0 ||
        !_deviceEmail || strcmp(_deviceEmail, "device-unit01@your-domain.example") == 0) {
        Serial.println("[FIREBASE] Placeholder credentials detected; cloud uploads disabled.");
        _credentialsConfigured = false;
        return;
    }

    _credentialsConfigured = true;
    _sslClient.setInsecure();   // Standard ESP32 TLS without pinned root CA rotation
    _userAuth = new UserAuth(_apiKey, _deviceEmail, _devicePassword, 3000);
    Serial.println("[FIREBASE] Configured; waiting for Wi-Fi to authenticate.");
}

void FirebaseClientWrapper::loop(bool wifiConnected) {
    if (!_credentialsConfigured || !wifiConnected) {
        return;
    }

    if (!_appInitialized && _userAuth != nullptr) {
        _appInitialized = true;
        initializeApp(_aClient, _app, getAuth(*_userAuth), onAsyncResult, "authTask");
        _app.getApp<RealtimeDatabase>(_database);
        _database.url(_databaseUrl);
        Serial.println("[FIREBASE] Initializing FirebaseApp & UserAuth...");
    }

    _app.loop();

    if (_readingUploadPending &&
        (millis() - _uploadStartedMs >= UPLOAD_PENDING_TIMEOUT_MS)) {
        Serial.println("[FIREBASE] Reading upload timed out; will retry.");
        _readingUploadPending = false;
        if (_readingCb) {
            _readingCb(false);
        }
    }
}

bool FirebaseClientWrapper::isReady() {
    return _credentialsConfigured && _appInitialized && _app.ready();
}

bool FirebaseClientWrapper::pushReading(const SensorData& data) {
    if (!isReady() || _readingUploadPending) {
        return false;
    }

    // 1. /readings/latest (overwritten each cycle)
    JsonDocument latestDoc;
    latestDoc["temperature"]  = data.temperature;
    latestDoc["humidity"]     = data.humidity;
    latestDoc["alert"]        = data.alert;
    latestDoc["fault"]        = data.fault;
    latestDoc["valid"]        = data.valid;
    latestDoc["timestamp"]    = data.timestamp;
    latestDoc["ts_type"]      = tsTypeToString(data.tsType);
    latestDoc["device_id"]    = _deviceId;
    latestDoc["firmware_ver"] = _firmwareVersion;

    String latestJson;
    serializeJson(latestDoc, latestJson);

    // 2. /readings/history (push-keyed immutable entry)
    JsonDocument histDoc;
    histDoc["temperature"] = data.temperature;
    histDoc["humidity"]    = data.humidity;
    histDoc["alert"]       = data.alert;
    histDoc["fault"]       = data.fault;
    histDoc["valid"]       = data.valid;
    histDoc["timestamp"]   = data.timestamp;
    histDoc["ts_type"]     = tsTypeToString(data.tsType);
    histDoc["device_id"]   = _deviceId;

    String histJson;
    serializeJson(histDoc, histJson);

    _readingUploadPending = true;
    _uploadStartedMs      = millis();

    _database.set<object_t>(_aClient, "/readings/latest",
                            object_t(latestJson), onAsyncResult, "setLatestTask");
    _database.push<object_t>(_aClient, "/readings/history",
                             object_t(histJson), onAsyncResult, "pushHistoryTask");
    return true;
}

bool FirebaseClientWrapper::pushAlert(const AlertEvent& ev,
                                      uint64_t timestamp,
                                      TimestampType tsType) {
    if (!isReady()) {
        return false;
    }

    JsonDocument doc;
    doc["type"]      = alertEventToString(ev.type);
    if (isnan(ev.temperature)) {
        doc["value"] = nullptr;
    } else {
        doc["value"] = ev.temperature;
    }
    doc["threshold"] = ev.threshold;
    doc["timestamp"] = timestamp;
    doc["ts_type"]   = tsTypeToString(tsType);
    doc["device_id"] = _deviceId;

    String json;
    serializeJson(doc, json);

    _database.push<object_t>(_aClient, "/alerts",
                             object_t(json), onAsyncResult, "pushAlertTask");
    return true;
}

bool FirebaseClientWrapper::pushHeartbeat(int32_t rssi,
                                          const String& ip,
                                          uint64_t uptimeMs,
                                          uint64_t timestamp,
                                          TimestampType tsType) {
    if (!isReady()) {
        return false;
    }

    JsonDocument doc;
    doc["last_seen"]    = timestamp;
    doc["ts_type"]      = tsTypeToString(tsType);
    doc["firmware_ver"] = _firmwareVersion;
    doc["ip_address"]   = ip;
    doc["wifi_rssi"]    = rssi;
    doc["uptime_ms"]    = uptimeMs;
    doc["status"]       = "online";

    String json;
    serializeJson(doc, json);

    String path = String("/devices/") + _deviceId;
    _database.set<object_t>(_aClient, path,
                            object_t(json), onAsyncResult, "heartbeatTask");
    return true;
}

bool FirebaseClientWrapper::fetchConfig() {
    if (!isReady()) {
        return false;
    }
    _database.get(_aClient, "/config", onAsyncResult, false, "getConfigTask");
    return true;
}

void FirebaseClientWrapper::onAsyncResult(AsyncResult& aResult) {
    if (s_instance) {
        s_instance->handleAsyncResult(aResult);
    }
}

void FirebaseClientWrapper::handleAsyncResult(AsyncResult& aResult) {
    if (!aResult.isResult()) {
        return;
    }

    const String taskUid = aResult.uid();

    if (aResult.isError()) {
        Serial.printf("[FIREBASE] Error (%s): %s (code %d)\n",
                      taskUid.c_str(),
                      aResult.error().message().c_str(),
                      aResult.error().code());
        if (taskUid == "pushHistoryTask" && _readingUploadPending) {
            _readingUploadPending = false;
            if (_readingCb) _readingCb(false);
        }
        return;
    }

    if (aResult.available()) {
        if (taskUid == "pushHistoryTask" && _readingUploadPending) {
            _readingUploadPending = false;
            if (_readingCb) _readingCb(true);
        } else if (taskUid == "getConfigTask") {
            handleConfigPayload(aResult.c_str());
        }
    }
}

void FirebaseClientWrapper::handleConfigPayload(const String& payload) {
    if (payload == "null" || payload.length() == 0) {
        return;
    }

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, payload);
    if (err) {
        Serial.printf("[FIREBASE] Failed to parse /config JSON: %s\n", err.c_str());
        return;
    }

    if (!_configCb) {
        return;
    }

    RemoteConfig cfg;
    cfg.tempThreshold    = doc["temp_threshold"]     | 30.0f;
    cfg.hysteresisHigh   = doc["hysteresis_high"]    | 0.5f;
    cfg.hysteresisLow    = doc["hysteresis_low"]     | 0.5f;
    cfg.readIntervalMs   = doc["read_interval_ms"]   | 2000UL;
    cfg.uploadIntervalMs = doc["upload_interval_ms"] | 10000UL;
    cfg.buzzerEnabled    = doc["buzzer_enabled"]     | true;

    _configCb(cfg);
}

const char* FirebaseClientWrapper::tsTypeToString(TimestampType t) {
    return (t == TimestampType::UTC_MS) ? "utc_ms" : "uptime_ms";
}

const char* FirebaseClientWrapper::alertEventToString(AlertEventType t) {
    switch (t) {
        case AlertEventType::TEMP_EXCEEDED:        return "TEMP_EXCEEDED";
        case AlertEventType::TEMP_RESOLVED:        return "TEMP_RESOLVED";
        case AlertEventType::SENSOR_ERROR_ENTERED: return "SENSOR_ERROR";
        case AlertEventType::SENSOR_RECOVERED:     return "SENSOR_RECOVERED";
    }
    return "UNKNOWN";
}
