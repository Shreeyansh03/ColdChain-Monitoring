import { render, screen } from '@testing-library/react';
import userEvent from '@testing-library/user-event';
import { HistoryChart } from '../components/HistoryChart';

describe('HistoryChart', () => {
  const config = { temp_threshold: 30.0, hysteresis_high: 0.5 };

  it('shows empty state when history is empty', () => {
    render(<HistoryChart history={[]} config={config} />);
    expect(screen.getByText(/No valid UTC-synchronized readings/i)).toBeInTheDocument();
  });

  it('separates UTC and uptime timestamps and never mixes them', async () => {
    const user = userEvent.setup();
    const history = [
      { temperature: 25, humidity: 55, valid: true, fault: false, timestamp: 1748000000000, ts_type: 'utc_ms' },
      { temperature: 26, humidity: 56, valid: true, fault: false, timestamp: 1748000010000, ts_type: 'utc_ms' },
      { temperature: 27, humidity: 57, valid: true, fault: false, timestamp: 14000, ts_type: 'uptime_ms' },
    ];

    render(<HistoryChart history={history} config={config} />);
    expect(screen.getByRole('button', { name: 'UTC (2)' })).toBeInTheDocument();
    expect(screen.getByRole('button', { name: 'Uptime (1)' })).toBeInTheDocument();
    expect(screen.getByText(/Threshold: 30.0 °C \(alert triggers > 30.5 °C\)/i)).toBeInTheDocument();

    await user.click(screen.getByRole('button', { name: 'Uptime (1)' }));
    expect(screen.queryByText(/No valid uptime-clock readings/i)).not.toBeInTheDocument();
  });
});
