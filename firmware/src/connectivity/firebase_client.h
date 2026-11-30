// =============================================================================
// connectivity/firebase_client.h — Async Firebase RTDB client (mobizt/FirebaseClient)
//
// Uses FirebaseClient v2.2.13 with dedicated Email/Password UserAuth.
// All operations are asynchronous and driven by app.loop() inside loop().
// No service-account private keys are ever stored or used.
// =============================================================================
#pragma once

#include <Arduino.h>
#include <WiFiClientSecure.h>
#include <FirebaseClient.h>
#include "common/types.h"
#include "common/config_validator.h"

class FirebaseClientWrapper {
public:
    using ConfigCallback       = void (*)(const RemoteConfig& cfg);
    using ReadingResultCallback = void (*)(bool success);

    FirebaseClientWrapper();

    void begin(const char* apiKey,
               const char* databaseUrl,
               const char* deviceEmail,
               const char* devicePassword,
               const char* deviceId,
               const char* firmwareVersion);

    void setConfigCallback(ConfigCallback cb)               { _configCb = cb; }
    void setReadingResultCallback(ReadingResultCallback cb) { _readingCb = cb; }

    // Must be called every loop() iteration
    void loop(bool wifiConnected);

    bool isReady();
    bool isConfigured()    const { return _credentialsConfigured; }
    bool isUploadPending() const { return _readingUploadPending; }

    // Async RTDB operations
    bool pushReading(const SensorData& data);
    bool pushAlert(const AlertEvent& ev, uint64_t timestamp, TimestampType tsType);
    bool pushHeartbeat(int32_t rssi, const String& ip, uint64_t uptimeMs,
                       uint64_t timestamp, TimestampType tsType);
    bool fetchConfig();

private:
    const char* _apiKey;
    const char* _databaseUrl;
    const char* _deviceEmail;
    const char* _devicePassword;
    const char* _deviceId;
    const char* _firmwareVersion;

    bool _credentialsConfigured;
    bool _appInitialized;
    bool _readingUploadPending;
    unsigned long _uploadStartedMs;

    WiFiClientSecure  _sslClient;
    AsyncClientClass  _aClient;
    UserAuth*         _userAuth;
    FirebaseApp       _app;
    RealtimeDatabase  _database;

    ConfigCallback        _configCb;
    ReadingResultCallback _readingCb;

    static FirebaseClientWrapper* s_instance;
    static void onAsyncResult(AsyncResult& aResult);
    void handleAsyncResult(AsyncResult& aResult);
    void handleConfigPayload(const String& payload);

    static const char* tsTypeToString(TimestampType t);
    static const char* alertEventToString(AlertEventType t);
};
