// =============================================================================
// simulation/mockDataGenerator.js — Deterministic ColdChain simulation engine
//
// Operates completely in-memory with zero Firebase calls.
// Demonstrates NORMAL, ALERT (> 30.5°C), hysteresis dead band (29.5–30.5°C),
// recovery (< 29.5°C), and SENSOR_ERROR / SENSOR_RECOVERED states.
// =============================================================================

export const DEFAULT_SIM_CONFIG = {
  temp_threshold: 30.0,
  hysteresis_high: 0.5,
  hysteresis_low: 0.5,
  read_interval_ms: 2000,
  upload_interval_ms: 10000,
  buzzer_enabled: true,
};

// Temperature & fault script over a 24-step cycle
const SIM_SEQUENCE = [
  { temp: 25.2, hum: 62, fault: false },
  { temp: 26.8, hum: 61, fault: false },
  { temp: 28.4, hum: 60, fault: false },
  { temp: 30.1, hum: 58, fault: false }, // Above 30.0 but <= 30.5 -> still NORMAL
  { temp: 30.8, hum: 57, fault: false }, // > 30.5 -> enters ALERT (TEMP_EXCEEDED)
  { temp: 31.4, hum: 56, fault: false },
  { temp: 30.2, hum: 58, fault: false }, // Dead band -> stays ALERT
  { temp: 29.7, hum: 59, fault: false }, // Dead band -> stays ALERT
  { temp: 29.2, hum: 60, fault: false }, // < 29.5 -> clears to NORMAL (TEMP_RESOLVED)
  { temp: 27.5, hum: 61, fault: false },
  { temp: null, hum: null, fault: true }, // SENSOR_ERROR
  { temp: null, hum: null, fault: true },
  { temp: 26.4, hum: 63, fault: false }, // SENSOR_RECOVERED -> NORMAL
  { temp: 25.8, hum: 64, fault: false },
];

export function createInitialSimulationState(nowMs = Date.now(), config = DEFAULT_SIM_CONFIG) {
  const history = [];
  const alerts = [];
  let inAlert = false;
  let inFault = false;

  const baseTs = nowMs - SIM_SEQUENCE.length * 10000;

  SIM_SEQUENCE.forEach((step, idx) => {
    const ts = baseTs + idx * 10000;
    const highBand = config.temp_threshold + config.hysteresis_high;
    const lowBand = config.temp_threshold - config.hysteresis_low;

    if (step.fault) {
      if (!inFault) {
        inFault = true;
        alerts.push({
          id: `sim-alert-${idx}`,
          type: 'SENSOR_ERROR',
          value: null,
          threshold: config.temp_threshold,
          timestamp: ts,
          ts_type: 'utc_ms',
          device_id: 'esp32-unit-01',
        });
      }
      history.push({
        id: `sim-hist-${idx}`,
        temperature: 0,
        humidity: 0,
        alert: false,
        fault: true,
        valid: false,
        timestamp: ts,
        ts_type: 'utc_ms',
        device_id: 'esp32-unit-01',
      });
      return;
    }

    if (inFault) {
      inFault = false;
      inAlert = step.temp > highBand;
      alerts.push({
        id: `sim-alert-${idx}`,
        type: 'SENSOR_RECOVERED',
        value: step.temp,
        threshold: config.temp_threshold,
        timestamp: ts,
        ts_type: 'utc_ms',
        device_id: 'esp32-unit-01',
      });
    } else if (!inAlert && step.temp > highBand) {
      inAlert = true;
      alerts.push({
        id: `sim-alert-${idx}`,
        type: 'TEMP_EXCEEDED',
        value: step.temp,
        threshold: config.temp_threshold,
        timestamp: ts,
        ts_type: 'utc_ms',
        device_id: 'esp32-unit-01',
      });
    } else if (inAlert && step.temp < lowBand) {
      inAlert = false;
      alerts.push({
        id: `sim-alert-${idx}`,
        type: 'TEMP_RESOLVED',
        value: step.temp,
        threshold: config.temp_threshold,
        timestamp: ts,
        ts_type: 'utc_ms',
        device_id: 'esp32-unit-01',
      });
    }

    history.push({
      id: `sim-hist-${idx}`,
      temperature: step.temp,
      humidity: step.hum,
      alert: inAlert,
      fault: false,
      valid: true,
      timestamp: ts,
      ts_type: 'utc_ms',
      device_id: 'esp32-unit-01',
    });
  });

  const latest = { ...history[history.length - 1], firmware_ver: '1.0.0-sim' };

  return {
    latest,
    history,
    alerts: alerts.reverse(),
    device: {
      last_seen: nowMs,
      ts_type: 'utc_ms',
      firmware_ver: '1.0.0-sim',
      ip_address: '192.168.1.42 (sim)',
      wifi_rssi: -58,
      uptime_ms: 420000,
      status: 'online',
      _receivedAtMs: nowMs,
    },
    config: { ...config },
    stepIndex: 0,
    inAlert,
    inFault,
  };
}

export function advanceSimulationState(prevState, nowMs = Date.now()) {
  const step = SIM_SEQUENCE[prevState.stepIndex % SIM_SEQUENCE.length];
  const cfg = prevState.config;
  const highBand = cfg.temp_threshold + cfg.hysteresis_high;
  const lowBand = cfg.temp_threshold - cfg.hysteresis_low;

  let inAlert = prevState.inAlert;
  let inFault = prevState.inFault;
  const newAlerts = [...prevState.alerts];

  let nextReading;

  if (step.fault) {
    if (!inFault) {
      inFault = true;
      newAlerts.unshift({
        id: `sim-alert-${nowMs}`,
        type: 'SENSOR_ERROR',
        value: null,
        threshold: cfg.temp_threshold,
        timestamp: nowMs,
        ts_type: 'utc_ms',
        device_id: 'esp32-unit-01',
      });
    }
    nextReading = {
      id: `sim-hist-${nowMs}`,
      temperature: 0,
      humidity: 0,
      alert: false,
      fault: true,
      valid: false,
      timestamp: nowMs,
      ts_type: 'utc_ms',
      device_id: 'esp32-unit-01',
      firmware_ver: '1.0.0-sim',
    };
  } else {
    if (inFault) {
      inFault = false;
      inAlert = step.temp > highBand;
      newAlerts.unshift({
        id: `sim-alert-${nowMs}`,
        type: 'SENSOR_RECOVERED',
        value: step.temp,
        threshold: cfg.temp_threshold,
        timestamp: nowMs,
        ts_type: 'utc_ms',
        device_id: 'esp32-unit-01',
      });
    } else if (!inAlert && step.temp > highBand) {
      inAlert = true;
      newAlerts.unshift({
        id: `sim-alert-${nowMs}`,
        type: 'TEMP_EXCEEDED',
        value: step.temp,
        threshold: cfg.temp_threshold,
        timestamp: nowMs,
        ts_type: 'utc_ms',
        device_id: 'esp32-unit-01',
      });
    } else if (inAlert && step.temp < lowBand) {
      inAlert = false;
      newAlerts.unshift({
        id: `sim-alert-${nowMs}`,
        type: 'TEMP_RESOLVED',
        value: step.temp,
        threshold: cfg.temp_threshold,
        timestamp: nowMs,
        ts_type: 'utc_ms',
        device_id: 'esp32-unit-01',
      });
    }

    nextReading = {
      id: `sim-hist-${nowMs}`,
      temperature: step.temp,
      humidity: step.hum,
      alert: inAlert,
      fault: false,
      valid: true,
      timestamp: nowMs,
      ts_type: 'utc_ms',
      device_id: 'esp32-unit-01',
      firmware_ver: '1.0.0-sim',
    };
  }

  return {
    ...prevState,
    latest: nextReading,
    history: [...prevState.history.slice(-49), nextReading],
    alerts: newAlerts.slice(0, 50),
    device: {
      ...prevState.device,
      last_seen: nowMs,
      uptime_ms: prevState.device.uptime_ms + 2000,
      _receivedAtMs: nowMs,
    },
    stepIndex: (prevState.stepIndex + 1) % SIM_SEQUENCE.length,
    inAlert,
    inFault,
  };
}
