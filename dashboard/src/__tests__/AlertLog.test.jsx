import { render, screen } from '@testing-library/react';
import { AlertLog } from '../components/AlertLog';

describe('AlertLog', () => {
  it('renders empty state when no alerts exist', () => {
    render(<AlertLog alerts={[]} />);
    expect(screen.getByText(/No alert or fault events recorded/i)).toBeInTheDocument();
  });

  it('renders all four immutable event types and separates UTC vs UPTIME clocks', () => {
    const alerts = [
      { id: '1', type: 'TEMP_EXCEEDED', value: 31.0, threshold: 30.0, timestamp: 1748000000000, ts_type: 'utc_ms' },
      { id: '2', type: 'TEMP_RESOLVED', value: 29.2, threshold: 30.0, timestamp: 1748000020000, ts_type: 'utc_ms' },
      { id: '3', type: 'SENSOR_ERROR', value: null, threshold: 30.0, timestamp: 18000, ts_type: 'uptime_ms' },
      { id: '4', type: 'SENSOR_RECOVERED', value: 26.5, threshold: 30.0, timestamp: 24000, ts_type: 'uptime_ms' },
    ];

    render(<AlertLog alerts={alerts} />);
    expect(screen.getByText('TEMP EXCEEDED')).toBeInTheDocument();
    expect(screen.getByText('TEMP RESOLVED')).toBeInTheDocument();
    expect(screen.getByText('SENSOR ERROR')).toBeInTheDocument();
    expect(screen.getByText('SENSOR RECOVERED')).toBeInTheDocument();
    expect(screen.getByText('N/A')).toBeInTheDocument();
    expect(screen.getAllByText('UTC')).toHaveLength(2);
    expect(screen.getAllByText('UPTIME')).toHaveLength(2);
  });
});
