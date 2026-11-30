import {
  DEFAULT_DEVICE_ID,
  formatDurationMs,
  formatTimestamp,
  isDeviceOnline,
} from '../utils/formatters';

export function DeviceStatus({ device, deviceId = DEFAULT_DEVICE_ID, nowMs }) {
  const online = isDeviceOnline(device, nowMs);

  return (
    <section className="card device-status" aria-label="Device information">
      <div className="card__header">
        <div>
          <h2 className="card__title">Device Connectivity</h2>
          <p className="card__subtitle">Derived from heartbeat freshness (90s window)</p>
        </div>
        <span
          className={`conn-badge ${online ? 'conn-badge--online' : 'conn-badge--offline'}`}
          data-testid="device-connectivity"
        >
          {online ? 'ONLINE' : 'OFFLINE'}
        </span>
      </div>

      {!device ? (
        <div className="empty-state" role="status">
          No heartbeat recorded for <code>{deviceId}</code>.
        </div>
      ) : (
        <dl className="device-dl">
          <div>
            <dt>Device ID</dt>
            <dd><code>{deviceId}</code></dd>
          </div>
          <div>
            <dt>Firmware</dt>
            <dd>{device.firmware_ver || '—'}</dd>
          </div>
          <div>
            <dt>Last Heartbeat</dt>
            <dd>{formatTimestamp(device.last_seen, device.ts_type)}</dd>
          </div>
          <div>
            <dt>Wi-Fi RSSI</dt>
            <dd>{device.wifi_rssi !== undefined ? `${device.wifi_rssi} dBm` : '—'}</dd>
          </div>
          <div>
            <dt>Local IP</dt>
            <dd>{device.ip_address || '—'}</dd>
          </div>
          <div>
            <dt>Uptime</dt>
            <dd>{device.uptime_ms !== undefined ? formatDurationMs(device.uptime_ms) : '—'}</dd>
          </div>
        </dl>
      )}
    </section>
  );
}
