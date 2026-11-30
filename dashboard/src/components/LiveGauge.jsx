import {
  formatTimestamp,
  getMonitoringState,
  isReadingStale,
} from '../utils/formatters';

export function LiveGauge({ reading, config, isSimulated, nowMs }) {
  const state = getMonitoringState(reading);
  const stale = !isSimulated && reading ? isReadingStale(reading, nowMs) : false;

  const threshold = config?.temp_threshold ?? 30.0;
  const hystHigh = config?.hysteresis_high ?? 0.5;
  const hystLow = config?.hysteresis_low ?? 0.5;
  const triggerTemp = (threshold + hystHigh).toFixed(1);
  const clearTemp = (threshold - hystLow).toFixed(1);

  const tempDisplay =
    reading && reading.valid && state !== 'SENSOR_ERROR'
      ? `${Number(reading.temperature).toFixed(1)} °C`
      : '— °C';

  const humDisplay =
    reading && reading.valid && state !== 'SENSOR_ERROR'
      ? `${Number(reading.humidity).toFixed(0)} %RH`
      : '— %RH';

  return (
    <section className="card live-gauge" aria-label="Live sensor monitoring">
      <div className="card__header">
        <div>
          <h2 className="card__title">Live Sensor Monitoring</h2>
          <p className="card__subtitle">
            {isSimulated
              ? 'Simulated DHT11 stream (2s cycle)'
              : stale
                ? 'Last recorded reading (stale — >30s old)'
                : 'Real-time DHT11 telemetry'}
          </p>
        </div>
        <span className={`state-badge state-badge--${state.toLowerCase()}`}>
          {state}
        </span>
      </div>

      {!reading && (
        <div className="empty-state" role="status">
          No reading available yet. Waiting for device telemetry.
        </div>
      )}

      {reading && (
        <>
          <div className="metrics-grid">
            <div className={`metric-box ${state === 'ALERT' ? 'metric-box--alert' : ''}`}>
              <span className="metric-box__label">Temperature</span>
              <span className="metric-box__value" data-testid="live-temp">
                {tempDisplay}
              </span>
              <span className="metric-box__meta">
                Configured threshold: {threshold.toFixed(1)} °C
              </span>
            </div>

            <div className="metric-box">
              <span className="metric-box__label">Humidity</span>
              <span className="metric-box__value" data-testid="live-humidity">
                {humDisplay}
              </span>
              <span className="metric-box__meta">DHT11 range: 20–90 %RH</span>
            </div>
          </div>

          <div className="hysteresis-note">
            <span>
              Hysteresis: Alert triggers above <strong>{triggerTemp} °C</strong> and
              clears below <strong>{clearTemp} °C</strong>.
            </span>
          </div>

          {state === 'SENSOR_ERROR' && (
            <div className="fault-callout" role="alert">
              Sensor fault active: DHT11 returned invalid or out-of-range readings.
              Local Red LED and fault buzzer pattern are active.
            </div>
          )}

          {stale && (
            <div className="stale-callout" role="status">
              Reading is stale. Do not treat as current live temperature.
            </div>
          )}

          <div className="card__footer">
            <span>
              Last update:{' '}
              <strong>{formatTimestamp(reading.timestamp, reading.ts_type)}</strong>
            </span>
            <span className="ts-pill">
              {reading.ts_type === 'uptime_ms' ? 'UPTIME CLOCK' : 'UTC NTP'}
            </span>
          </div>
        </>
      )}
    </section>
  );
}
