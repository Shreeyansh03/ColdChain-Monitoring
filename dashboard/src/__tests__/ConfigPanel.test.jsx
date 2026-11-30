import { render, screen } from '@testing-library/react';
import userEvent from '@testing-library/user-event';
import { ConfigPanel } from '../components/ConfigPanel';
import { App } from '../App';
import {
  createInitialSimulationState,
  advanceSimulationState,
} from '../simulation/mockDataGenerator';

describe('ConfigPanel', () => {
  const baseConfig = {
    temp_threshold: 30.0,
    hysteresis_high: 0.5,
    hysteresis_low: 0.5,
    read_interval_ms: 2000,
    upload_interval_ms: 10000,
    buzzer_enabled: true,
  };

  it('disables all editing controls for anonymous read-only viewers', () => {
    render(
      <ConfigPanel
        config={baseConfig}
        isAdmin={false}
        isSimulated={false}
        onSaveConfig={vi.fn()}
        onSignInAdmin={vi.fn()}
      />
    );

    expect(screen.getByRole('button', { name: 'Save Configuration' })).toBeDisabled();
    expect(screen.getByLabelText(/Threshold/i)).toBeDisabled();
    expect(screen.getByText(/SENSOR_ERROR fault buzzer is never muted/i)).toBeInTheDocument();
  });

  it('validates DHT11 minimum read interval and blocks invalid submission for admin', async () => {
    const user = userEvent.setup();
    const onSave = vi.fn();

    render(
      <ConfigPanel
        config={baseConfig}
        isAdmin={true}
        isSimulated={false}
        onSaveConfig={onSave}
        onSignOut={vi.fn()}
        user={{ email: 'admin@example.com' }}
      />
    );

    const readInput = screen.getByLabelText(/Read Interval/i);
    await user.clear(readInput);
    await user.type(readInput, '500');
    await user.click(screen.getByRole('button', { name: 'Save Configuration' }));

    expect(onSave).not.toHaveBeenCalled();
    expect(screen.getByText(/2000 ms \(DHT11 min\)/i)).toBeInTheDocument();
  });

  it('keeps Google-signed-in user read-only when isAdmin is false (UID mismatch)', () => {
    render(
      <ConfigPanel
        config={baseConfig}
        isAdmin={false}
        isSimulated={false}
        onSaveConfig={vi.fn()}
        onSignOut={vi.fn()}
        user={{ email: 'viewer@example.com', isAnonymous: false }}
      />
    );

    expect(screen.getByRole('button', { name: 'Save Configuration' })).toBeDisabled();
    expect(screen.getByText(/read-only viewer \(UID does not match VITE_ADMIN_UID\)/i)).toBeInTheDocument();
  });

  it('submits valid configuration when admin clicks Save', async () => {
    const user = userEvent.setup();
    const onSave = vi.fn().mockResolvedValue(undefined);

    render(
      <ConfigPanel
        config={baseConfig}
        isAdmin={true}
        isSimulated={false}
        onSaveConfig={onSave}
        onSignOut={vi.fn()}
        user={{ email: 'admin@example.com' }}
      />
    );

    await user.click(screen.getByRole('button', { name: 'Save Configuration' }));
    expect(onSave).toHaveBeenCalledWith(baseConfig);
  });
});

describe('Simulation Mode & Live Fallback Boundaries', () => {
  it('displays unmistakable simulation banner and cycles through NORMAL, ALERT, SENSOR_ERROR', () => {
    render(<App initialSimulationMode={true} />);
    expect(
      screen.getByText('SIMULATION MODE — DATA IS NOT FROM A PHYSICAL DEVICE')
    ).toBeInTheDocument();

    let state = createInitialSimulationState(1748000000000);
    const seenStates = new Set();
    for (let i = 0; i < 16; i += 1) {
      state = advanceSimulationState(state, 1748000000000 + (i + 1) * 2000);
      if (state.latest.fault) seenStates.add('SENSOR_ERROR');
      else if (state.latest.alert) seenStates.add('ALERT');
      else seenStates.add('NORMAL');
    }
    expect(seenStates.has('NORMAL')).toBe(true);
    expect(seenStates.has('ALERT')).toBe(true);
    expect(seenStates.has('SENSOR_ERROR')).toBe(true);
  });

  it('shows Live Firebase Unavailable error rather than silently replacing with simulation data', () => {
    render(<App initialSimulationMode={false} />);
    expect(screen.getByText(/Live Firebase Unavailable:/i)).toBeInTheDocument();
    expect(
      screen.queryByText('SIMULATION MODE — DATA IS NOT FROM A PHYSICAL DEVICE')
    ).not.toBeInTheDocument();
  });
});
