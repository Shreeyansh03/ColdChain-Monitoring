import { useEffect, useState } from 'react';
import { useDashboardData } from './hooks/useDashboardData';
import { isFirebaseConfigured } from './firebase/firebaseConfig';
import { DEFAULT_DEVICE_ID } from './utils/formatters';
import { SimulationBanner } from './components/SimulationBanner';
import { LiveGauge } from './components/LiveGauge';
import { DeviceStatus } from './components/DeviceStatus';
import { HistoryChart } from './components/HistoryChart';
import { AlertLog } from './components/AlertLog';
import { ConfigPanel } from './components/ConfigPanel';

export function App({ initialSimulationMode }) {
  const defaultSim =
    initialSimulationMode !== undefined
      ? initialSimulationMode
      : import.meta.env.VITE_SIMULATION_MODE === 'true';

  const [simulationMode, setSimulationMode] = useState(defaultSim);
  const [nowMs, setNowMs] = useState(() => Date.now());

  // Tick wall-clock `nowMs` every 5s so stale/offline badges update cleanly
  useEffect(() => {
    const timer = setInterval(() => setNowMs(Date.now()), 5000);
    return () => clearInterval(timer);
  }, []);

  const data = useDashboardData(simulationMode, DEFAULT_DEVICE_ID);
  const firebaseReady = isFirebaseConfigured();

  return (
    <div className="app-shell">
      <SimulationBanner active={simulationMode} />

      <header className="top-bar">
        <div className="top-bar__brand">
          <div className="brand-mark" aria-hidden="true">CC</div>
          <div>
            <h1>ColdChain Pro</h1>
            <p>ESP32 + DHT11 Cold Chain Monitoring</p>
          </div>
        </div>

        <div className="top-bar__controls">
          <div className="mode-switch" role="group" aria-label="Data source mode">
            <button
              type="button"
              className={`mode-switch__btn ${!simulationMode ? 'is-active' : ''}`}
              onClick={() => setSimulationMode(false)}
            >
              Live Firebase
            </button>
            <button
              type="button"
              className={`mode-switch__btn ${simulationMode ? 'is-active' : ''}`}
              onClick={() => setSimulationMode(true)}
            >
              Simulation Mode
            </button>
          </div>
        </div>
      </header>

      <main className="dashboard-main">
        {!simulationMode && (data.error || data.authError || !firebaseReady) && (
          <div className="error-banner" role="alert">
            <div>
              <strong>Live Firebase Unavailable:</strong>{' '}
              {data.authError || data.error || 'Firebase configuration is missing.'}
            </div>
            <button
              type="button"
              className="btn btn--secondary"
              onClick={() => setSimulationMode(true)}
            >
              Switch to Simulation Mode
            </button>
          </div>
        )}

        {!simulationMode && data.loading && firebaseReady && (
          <div className="loading-bar" role="status">
            Connecting to Firebase Realtime Database...
          </div>
        )}

        <div className="grid-top">
          <LiveGauge
            reading={data.latest}
            config={data.config}
            isSimulated={simulationMode}
            nowMs={nowMs}
          />
          <DeviceStatus
            device={data.device}
            deviceId={DEFAULT_DEVICE_ID}
            nowMs={nowMs}
          />
        </div>

        <HistoryChart history={data.history} config={data.config} />

        <div className="grid-bottom">
          <AlertLog alerts={data.alerts} />
          <ConfigPanel
            config={data.config}
            isAdmin={data.isAdmin}
            isSimulated={simulationMode}
            onSaveConfig={data.saveConfig}
            onSignInAdmin={data.signInAdmin}
            onSignOut={data.signOutUser}
            user={data.user}
          />
        </div>
      </main>
    </div>
  );
}

export default App;
