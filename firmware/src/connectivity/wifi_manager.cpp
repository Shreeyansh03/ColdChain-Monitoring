// =============================================================================
// connectivity/wifi_manager.cpp — Non-blocking Wi-Fi connection manager
// =============================================================================
#include "connectivity/wifi_manager.h"
#include <WiFi.h>
#include <string.h>

WifiManager::WifiManager(const char* ssid, const char* password, uint32_t retryIntervalMs)
    : _ssid(ssid),
      _password(password),
      _retryIntervalMs(retryIntervalMs),
      _lastRetryMs(0),
      _wasConnected(false),
      _credentialsConfigured(false)
{}

void WifiManager::begin() {
    if (!_ssid || strlen(_ssid) == 0 || strcmp(_ssid, "YOUR_WIFI_SSID_HERE") == 0) {
        Serial.println("[WIFI] Placeholder SSID detected; staying in local-only mode.");
        _credentialsConfigured = false;
        return;
    }

    _credentialsConfigured = true;
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(_ssid, _password);
    _lastRetryMs = millis();
    Serial.printf("[WIFI] Connecting to '%s' (non-blocking)...\n", _ssid);
}

bool WifiManager::update(unsigned long nowMs) {
    if (!_credentialsConfigured) {
        return false;
    }

    const bool connected = (WiFi.status() == WL_CONNECTED);

    if (connected && !_wasConnected) {
        _wasConnected = true;
        Serial.printf("[WIFI] Connected! IP=%s, RSSI=%d dBm\n",
                      WiFi.localIP().toString().c_str(), WiFi.RSSI());
        return true;
    }

    if (!connected && _wasConnected) {
        _wasConnected = false;
        _lastRetryMs  = nowMs;
        Serial.println("[WIFI] Connection lost. Local monitoring continues; will retry.");
    }

    if (!connected && (nowMs - _lastRetryMs >= _retryIntervalMs)) {
        _lastRetryMs = nowMs;
        Serial.println("[WIFI] Attempting non-blocking reconnect...");
        WiFi.disconnect(false);
        WiFi.begin(_ssid, _password);
    }

    return false;
}

bool WifiManager::isConnected() const {
    return _credentialsConfigured && (WiFi.status() == WL_CONNECTED);
}

int32_t WifiManager::getRssi() const {
    return isConnected() ? WiFi.RSSI() : 0;
}

String WifiManager::getLocalIP() const {
    return isConnected() ? WiFi.localIP().toString() : String("0.0.0.0");
}
