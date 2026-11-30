// =============================================================================
// utils/ntp_time.h — Non-blocking NTP time synchronization
//
// Uses ESP32's built-in SNTP client (configTime).  Never blocks the loop.
// Clearly distinguishes UTC Unix-ms timestamps from device-uptime timestamps.
// =============================================================================
#pragma once

#include <stdint.h>
#include "common/types.h"

class NtpTime {
public:
    explicit NtpTime(uint32_t resyncIntervalMs);

    // Call every loop() iteration; triggers SNTP sync when Wi-Fi connects
    // and re-syncs periodically.
    void update(bool wifiConnected, unsigned long nowMs);

    // Returns true once system clock has synchronized past a sanity epoch
    bool isSynced() const;

    // Populates outTs and outType:
    //   - If isSynced() : outType = UTC_MS,    outTs = Unix epoch milliseconds
    //   - Otherwise     : outType = UPTIME_MS, outTs = nowMs since boot
    void getTimestamp(unsigned long nowMs, uint64_t& outTs, TimestampType& outType) const;

private:
    uint32_t      _resyncIntervalMs;
    unsigned long _lastSyncAttemptMs;
    bool          _syncStarted;
    bool          _loggedSync;

    void startSync(unsigned long nowMs);
};
