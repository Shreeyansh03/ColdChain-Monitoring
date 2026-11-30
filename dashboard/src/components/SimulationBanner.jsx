export function SimulationBanner({ active }) {
  if (!active) return null;

  return (
    <div className="sim-banner" role="alert" aria-live="polite">
      <span className="sim-banner__dot" aria-hidden="true" />
      <strong>SIMULATION MODE — DATA IS NOT FROM A PHYSICAL DEVICE</strong>
    </div>
  );
}
