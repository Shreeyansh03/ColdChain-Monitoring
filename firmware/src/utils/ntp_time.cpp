// =============================================================================
// utils/ntp_time.cpp — Non-blocking NTP time synchronization
// =============================================================================
#include "utils/ntp_time.h"
#include <Arduino.h>
#include <time.h>
#include <sys/time.h>

// Sanity threshold: Nov 14, 2023 in Unix seconds.
// Any epoch time below this means SNTP has not yet synchronized.
static const time_t NTP_VALID_EPOCH_SEC = 1700000000L;

NtpTime::NtpTime(uint32_t resyncIntervalMs)
    : _resyncIntervalMs(resyncIntervalMs),
      _lastSyncAttemptMs(0),
      _syncStarted(false),
      _loggedSync(false)
{}

void NtpTime::startSync(unsigned long nowMs) {
    configTime(0, 0, "pool.ntp.org", "time.nist.gov");
    _lastSyncAttemptMs = nowMs;
    _syncStarted       = true;
    Serial.println("[NTP] SNTP sync requested (non-blocking)...");
}

void NtpTime::update(bool wifiConnected, unsigned long nowMs) {
    if (!wifiConnected) {
        return;
    }

    if (!_syncStarted || (nowMs - _lastSyncAttemptMs >= _resyncIntervalMs)) {
        startSync(nowMs);
    }

    if (!_loggedSync && isSynced()) {
        _loggedSync = true;
        Serial.printf("[NTP] Time synchronized (UTC epoch=%ld s)\n",
                      static_cast<long>(time(nullptr)));
    }
}

bool NtpTime::isSynced() const {
    return time(nullptr) > NTP_VALID_EPOCH_SEC;
}

void NtpTime::getTimestamp(unsigned long nowMs, uint64_t& outTs, TimestampType& outType) const {
    if (isSynced()) {
        struct timeval tv;
        gettimeofday(&tv, nullptr);
        outTs   = static_cast<uint64_t>(tv.tv_sec) * 1000ULL +
                  static_cast<uint64_t>(tv.tv_usec / 1000ULL);
        outType = TimestampType::UTC_MS;
    } else {
        outTs   = static_cast<uint64_t>(nowMs);
        outType = TimestampType::UPTIME_MS;
    }
}
