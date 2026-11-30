import { useMemo, useState } from 'react';
import {
  ResponsiveContainer,
  LineChart,
  Line,
  XAxis,
  YAxis,
  CartesianGrid,
  Tooltip,
  ReferenceLine,
  Legend,
} from 'recharts';
import { formatShortTime } from '../utils/formatters';

export function HistoryChart({ history = [], config }) {
  const [timeBase, setTimeBase] = useState('utc_ms');

  const threshold = config?.temp_threshold ?? 30.0;
  const hystHigh = config?.hysteresis_high ?? 0.5;
  const triggerTemp = (threshold + hystHigh).toFixed(1);

  const { utcPoints, uptimePoints } = useMemo(() => {
    const valid = history.filter((item) => item && item.valid !== false && !item.fault);
    return {
      utcPoints: valid
        .filter((item) => item.ts_type !== 'uptime_ms')
        .map((item) => ({
          ...item,
          timeLabel: formatShortTime(item.timestamp, 'utc_ms'),
        })),
      uptimePoints: valid
        .filter((item) => item.ts_type === 'uptime_ms')
        .map((item) => ({
          ...item,
          timeLabel: formatShortTime(item.timestamp, 'uptime_ms'),
        })),
    };
  }, [history]);

  const activeData = timeBase === 'utc_ms' ? utcPoints : uptimePoints;

  return (
    <section className="card history-chart" aria-label="Historical telemetry chart">
      <div className="card__header">
        <div>
          <h2 className="card__title">Historical Telemetry</h2>
          <p className="card__subtitle">
            Threshold: {threshold.toFixed(1)} °C (alert triggers &gt; {triggerTemp} °C)
          </p>
        </div>

        <div className="segmented" role="group" aria-label="Timestamp base filter">
          <button
            type="button"
            className={`segmented__btn ${timeBase === 'utc_ms' ? 'is-active' : ''}`}
            onClick={() => setTimeBase('utc_ms')}
          >
            UTC ({utcPoints.length})
          </button>
          <button
            type="button"
            className={`segmented__btn ${timeBase === 'uptime_ms' ? 'is-active' : ''}`}
            onClick={() => setTimeBase('uptime_ms')}
          >
            Uptime ({uptimePoints.length})
          </button>
        </div>
      </div>

      {activeData.length === 0 ? (
        <div className="empty-state" role="status">
          No valid {timeBase === 'utc_ms' ? 'UTC-synchronized' : 'uptime-clock'} readings
          available in history.
        </div>
      ) : (
        <div className="chart-wrap">
          <ResponsiveContainer width="100%" height={280}>
            <LineChart data={activeData} margin={{ top: 10, right: 20, left: 0, bottom: 5 }}>
              <CartesianGrid strokeDasharray="3 3" stroke="#1e3a5f" />
              <XAxis dataKey="timeLabel" stroke="#94a3b8" fontSize={12} />
              <YAxis
                yAxisId="temp"
                domain={[0, 50]}
                stroke="#38bdf8"
                fontSize={12}
                unit="°C"
              />
              <YAxis
                yAxisId="hum"
                orientation="right"
                domain={[0, 100]}
                stroke="#34d399"
                fontSize={12}
                unit="%"
              />
              <Tooltip
                contentStyle={{
                  backgroundColor: '#0f172a',
                  border: '1px solid #334155',
                  borderRadius: '8px',
                  color: '#f8fafc',
                }}
              />
              <Legend />
              <ReferenceLine
                yAxisId="temp"
                y={threshold}
                stroke="#f59e0b"
                strokeDasharray="5 5"
                label={{
                  value: `Threshold ${threshold.toFixed(1)}°C`,
                  fill: '#f59e0b',
                  fontSize: 11,
                  position: 'insideTopRight',
                }}
              />
              <Line
                yAxisId="temp"
                type="monotone"
                dataKey="temperature"
                name="Temperature (°C)"
                stroke="#38bdf8"
                strokeWidth={2}
                dot={false}
                isAnimationActive={false}
              />
              <Line
                yAxisId="hum"
                type="monotone"
                dataKey="humidity"
                name="Humidity (%RH)"
                stroke="#34d399"
                strokeWidth={2}
                dot={false}
                isAnimationActive={false}
              />
            </LineChart>
          </ResponsiveContainer>
        </div>
      )}
    </section>
  );
}
