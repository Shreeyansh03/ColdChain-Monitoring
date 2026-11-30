import { render, screen } from '@testing-library/react';
import { DeviceStatus } from '../components/DeviceStatus';

describe('DeviceStatus', () => {
  it('shows OFFLINE when no device heartbeat exists', () => {
    render(<DeviceStatus device={null} deviceId="esp32-unit-01" nowMs={1000000} />);
    expect(screen.getByTestId('device-connectivity')).toHaveTextContent('OFFLINE');
  });

  it('shows ONLINE when heartbeat is within 90 seconds', () => {
    const now = 1748000100000;
    const device = {
      last_seen: now - 25000,
      ts_type: 'utc_ms',
      firmware_ver: '1.0.0',
      wifi_rssi: -62,
      ip_address: '192.168.1.50',
      uptime_ms: 120000,
    };

    render(<DeviceStatus device={device} deviceId="esp32-unit-01" nowMs={now} />);
    expect(screen.getByTestId('device-connectivity')).toHaveTextContent('ONLINE');
    expect(screen.getByText('-62 dBm')).toBeInTheDocument();
  });

  it('shows OFFLINE when heartbeat is stale (> 90 seconds)', () => {
    const now = 1748000200000;
    const device = {
      last_seen: now - 120000,
      ts_type: 'utc_ms',
      firmware_ver: '1.0.0',
      status: 'online', // Even if status string says online, freshness decides
    };

    render(<DeviceStatus device={device} deviceId="esp32-unit-01" nowMs={now} />);
    expect(screen.getByTestId('device-connectivity')).toHaveTextContent('OFFLINE');
  });
});
