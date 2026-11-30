import { formatTimestamp } from '../utils/formatters';

const EVENT_LABELS = {
  TEMP_EXCEEDED: { label: 'TEMP EXCEEDED', tone: 'danger' },
  TEMP_RESOLVED: { label: 'TEMP RESOLVED', tone: 'success' },
  SENSOR_ERROR: { label: 'SENSOR ERROR', tone: 'warning' },
  SENSOR_RECOVERED: { label: 'SENSOR RECOVERED', tone: 'info' },
};

export function AlertLog({ alerts = [] }) {
  return (
    <section className="card alert-log" aria-label="Alert event history">
      <div className="card__header">
        <div>
          <h2 className="card__title">Alert Event Log</h2>
          <p className="card__subtitle">Immutable audit events from device</p>
        </div>
        <span className="count-pill">{alerts.length} events</span>
      </div>

      {alerts.length === 0 ? (
        <div className="empty-state" role="status">
          No alert or fault events recorded.
        </div>
      ) : (
        <div className="table-scroll">
          <table className="alert-table">
            <thead>
              <tr>
                <th>Event</th>
                <th>Reading</th>
                <th>Threshold</th>
                <th>Timestamp</th>
                <th>Clock</th>
              </tr>
            </thead>
            <tbody>
              {alerts.map((ev) => {
                const meta = EVENT_LABELS[ev.type] || {
                  label: ev.type || 'UNKNOWN',
                  tone: 'info',
                };
                return (
                  <tr key={ev.id || `${ev.type}-${ev.timestamp}`}>
                    <td>
                      <span className={`event-pill event-pill--${meta.tone}`}>
                        {meta.label}
                      </span>
                    </td>
                    <td>
                      {ev.value !== null && ev.value !== undefined
                        ? `${Number(ev.value).toFixed(1)} °C`
                        : 'N/A'}
                    </td>
                    <td>
                      {ev.threshold !== undefined
                        ? `${Number(ev.threshold).toFixed(1)} °C`
                        : '—'}
                    </td>
                    <td>{formatTimestamp(ev.timestamp, ev.ts_type)}</td>
                    <td>
                      <span className="ts-pill">
                        {ev.ts_type === 'uptime_ms' ? 'UPTIME' : 'UTC'}
                      </span>
                    </td>
                  </tr>
                );
              })}
            </tbody>
          </table>
        </div>
      )}
    </section>
  );
}
