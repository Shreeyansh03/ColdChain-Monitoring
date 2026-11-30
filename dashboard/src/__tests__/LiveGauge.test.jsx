import { render, screen } from '@testing-library/react';
import { LiveGauge } from '../components/LiveGauge';

const BASE_CONFIG = {
  temp_threshold: 30.0,
  hysteresis_high: 0.5,
  hysteresis_low: 0.5,
};

describe('LiveGauge', () => {
  it('renders missing reading state gracefully', () => {
    render(<LiveGauge reading={null} config={BASE_CONFIG} isSimulated={false} nowMs={1000000} />);
    expect(screen.getByText('UNAVAILABLE')).toBeInTheDocument();
    expect(screen.getByText(/No reading available yet/i)).toBeInTheDocument();
  });

  it('displays temperature, humidity, threshold, and hysteresis bands in NORMAL state', () => {
    const now = 1748000010000;
    const reading = {
      temperature: 26.4,
      humidity: 58,
      alert: false,
      fault: false,
      valid: true,
      timestamp: now - 5000,
      ts_type: 'utc_ms',
    };

    render(<LiveGauge reading={reading} config={BASE_CONFIG} isSimulated={false} nowMs={now} />);
    expect(screen.getByTestId('live-temp')).toHaveTextContent('26.4 °C');
    expect(screen.getByTestId('live-humidity')).toHaveTextContent('58 %RH');
    expect(screen.getByText('NORMAL')).toBeInTheDocument();
    expect(screen.getByText(/Configured threshold: 30.0 °C/i)).toBeInTheDocument();
    expect(screen.getByText(/30.5 °C/)).toBeInTheDocument();
    expect(screen.getByText(/29.5 °C/)).toBeInTheDocument();
    expect(screen.getByText('UTC NTP')).toBeInTheDocument();
  });

  it('highlights ALERT state when reading.alert is true', () => {
    const now = 1748000010000;
    const reading = {
      temperature: 31.2,
      humidity: 60,
      alert: true,
      fault: false,
      valid: true,
      timestamp: now - 2000,
      ts_type: 'utc_ms',
    };

    render(<LiveGauge reading={reading} config={BASE_CONFIG} isSimulated={false} nowMs={now} />);
    expect(screen.getByText('ALERT')).toBeInTheDocument();
    expect(screen.getByTestId('live-temp')).toHaveTextContent('31.2 °C');
  });

  it('masks values and shows fault callout in SENSOR_ERROR state', () => {
    const reading = {
      temperature: 0,
      humidity: 0,
      alert: false,
      fault: true,
      valid: false,
      timestamp: 12000,
      ts_type: 'uptime_ms',
    };

    render(<LiveGauge reading={reading} config={BASE_CONFIG} isSimulated={false} nowMs={999999} />);
    expect(screen.getByText('SENSOR_ERROR')).toBeInTheDocument();
    expect(screen.getByTestId('live-temp')).toHaveTextContent('— °C');
    expect(screen.getByText(/Sensor fault active/i)).toBeInTheDocument();
    expect(screen.getByText('UPTIME CLOCK')).toBeInTheDocument();
  });

  it('flags stale UTC readings older than 30 seconds', () => {
    const now = 1748000100000;
    const reading = {
      temperature: 25.0,
      humidity: 50,
      alert: false,
      fault: false,
      valid: true,
      timestamp: now - 45000,
      ts_type: 'utc_ms',
    };

    render(<LiveGauge reading={reading} config={BASE_CONFIG} isSimulated={false} nowMs={now} />);
    expect(screen.getByText(/Reading is stale/i)).toBeInTheDocument();
  });
});
