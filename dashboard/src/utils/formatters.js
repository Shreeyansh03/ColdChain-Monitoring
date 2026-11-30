// =============================================================================
// utils/formatters.js — Formatting, timestamp separation, and validation
// =============================================================================

export const DEFAULT_DEVICE_ID = import.meta.env?.VITE_DEVICE_ID || 'esp32-unit-01';
export const HEARTBEAT_STALE_MS = 90000; // 90s (1.5x 60s heartbeat interval)
export const READING_STALE_MS = 30000;   // 30s (3x 10s upload interval)

/**
 * Format a timestamp according to its explicit ts_type.
 * UTC timestamps and uptime timestamps are NEVER treated as equivalent.
 */
export function formatTimestamp(ts, tsType = 'utc_ms') {
  if (ts === null || ts === undefined || Number.isNaN(Number(ts))) {
    return '—';
  }

  if (tsType === 'uptime_ms') {
    return `Uptime +${formatDurationMs(Number(ts))}`;
  }

  const date = new Date(Number(ts));
  if (Number.isNaN(date.getTime())) {
    return '—';
  }

  return date.toLocaleString(undefined, {
    month: 'short',
    day: '2-digit',
    hour: '2-digit',
    minute: '2-digit',
    second: '2-digit',
    hour12: false,
  });
}

export function formatShortTime(ts, tsType = 'utc_ms') {
  if (ts === null || ts === undefined || Number.isNaN(Number(ts))) {
    return '—';
  }

  if (tsType === 'uptime_ms') {
    return `+${Math.floor(Number(ts) / 1000)}s`;
  }

  const date = new Date(Number(ts));
  if (Number.isNaN(date.getTime())) {
    return '—';
  }

  return date.toLocaleTimeString(undefined, {
    hour: '2-digit',
    minute: '2-digit',
    second: '2-digit',
    hour12: false,
  });
}

export function formatDurationMs(ms) {
  const totalSec = Math.max(0, Math.floor(Number(ms) / 1000));
  const hours = Math.floor(totalSec / 3600);
  const mins = Math.floor((totalSec % 3600) / 60);
  const secs = totalSec % 60;

  if (hours > 0) {
    return `${hours}h ${String(mins).padStart(2, '0')}m ${String(secs).padStart(2, '0')}s`;
  }
  if (mins > 0) {
    return `${mins}m ${String(secs).padStart(2, '0')}s`;
  }
  return `${secs}s`;
}

/**
 * Derive operational monitoring state from a reading object.
 * SENSOR_ERROR is strictly distinct from ALERT.
 */
export function getMonitoringState(reading) {
  if (!reading) return 'UNAVAILABLE';
  if (reading.fault) return 'SENSOR_ERROR';
  if (reading.valid === false) return 'SENSOR_ERROR';
  if (reading.alert) return 'ALERT';
  return 'NORMAL';
}

/**
 * Determine whether a reading is stale.
 * Only UTC timestamps can be compared against wall-clock `nowMs`.
 */
export function isReadingStale(reading, nowMs = Date.now(), staleMs = READING_STALE_MS) {
  if (!reading || reading.timestamp === undefined || reading.timestamp === null) {
    return true;
  }
  if (reading.ts_type !== 'utc_ms') {
    return false;
  }
  return nowMs - Number(reading.timestamp) > staleMs;
}

/**
 * Derive device connectivity from heartbeat freshness, not merely Firebase connection.
 */
export function isDeviceOnline(device, nowMs = Date.now(), staleMs = HEARTBEAT_STALE_MS) {
  if (!device || device.last_seen === undefined || device.last_seen === null) {
    return false;
  }
  if (device.ts_type === 'utc_ms') {
    return nowMs - Number(device.last_seen) <= staleMs;
  }
  // If device is using uptime_ms (NTP not synced yet), rely on status field
  // combined with client-side receipt timestamp if available.
  if (device._receivedAtMs !== undefined) {
    return nowMs - Number(device._receivedAtMs) <= staleMs;
  }
  return device.status === 'online';
}

/**
 * Validate remote configuration values before submission.
 * Enforces DHT11 datasheet limits (0-50°C, >= 2000ms read interval).
 */
export function validateConfigInput(cfg) {
  const errors = {};

  const threshold = Number(cfg.temp_threshold);
  if (Number.isNaN(threshold) || threshold < 0 || threshold > 50) {
    errors.temp_threshold = 'Threshold must be between 0°C and 50°C (DHT11 range).';
  }

  const hystHigh = Number(cfg.hysteresis_high);
  if (Number.isNaN(hystHigh) || hystHigh < 0.1 || hystHigh > 10) {
    errors.hysteresis_high = 'Hysteresis high must be between 0.1°C and 10°C.';
  }

  const hystLow = Number(cfg.hysteresis_low);
  if (Number.isNaN(hystLow) || hystLow < 0.1 || hystLow > 10) {
    errors.hysteresis_low = 'Hysteresis low must be between 0.1°C and 10°C.';
  }

  const readMs = Number(cfg.read_interval_ms);
  if (Number.isNaN(readMs) || readMs < 2000 || readMs > 60000) {
    errors.read_interval_ms = 'Read interval must be between 2000 ms (DHT11 min) and 60000 ms.';
  }

  const uploadMs = Number(cfg.upload_interval_ms);
  if (Number.isNaN(uploadMs) || uploadMs < readMs || uploadMs > 300000) {
    errors.upload_interval_ms = 'Upload interval must be >= read interval and <= 300000 ms.';
  }

  return {
    valid: Object.keys(errors).length === 0,
    errors,
  };
}
