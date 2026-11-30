// =============================================================================
// connectivity/wifi_manager.h — Non-blocking Wi-Fi connection manager
//
// Connects on boot and automatically retries in the background if the
// connection drops, without blocking sensor reading or restarting the ESP32.
// =============================================================================
#pragma once

#include <Arduino.h>
#include <stdint.h>

class WifiManager {
public:
    WifiManager(const char* ssid, const char* password, uint32_t retryIntervalMs);

    // Start initial non-blocking connection attempt
    void begin();

    // Call every loop() iteration to monitor status and trigger non-blocking
    // reconnects when disconnected.  Returns true if connection state changed
    // to connected on this tick.
    bool update(unsigned long nowMs);

    bool    isConnected() const;
    int32_t getRssi()     const;
    String  getLocalIP()  const;

private:
    const char*   _ssid;
    const char*   _password;
    uint32_t      _retryIntervalMs;
    unsigned long _lastRetryMs;
    bool          _wasConnected;
    bool          _credentialsConfigured;
};
