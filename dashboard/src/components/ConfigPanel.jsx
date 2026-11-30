import { useEffect, useState } from 'react';
import { validateConfigInput } from '../utils/formatters';

const DEFAULT_CFG = {
  temp_threshold: 30.0,
  hysteresis_high: 0.5,
  hysteresis_low: 0.5,
  read_interval_ms: 2000,
  upload_interval_ms: 10000,
  buzzer_enabled: true,
};

export function ConfigPanel({
  config,
  isAdmin,
  isSimulated,
  onSaveConfig,
  onSignInAdmin,
  onSignOut,
  user,
}) {
  const [form, setForm] = useState(config || DEFAULT_CFG);
  const [errors, setErrors] = useState({});
  const [statusMsg, setStatusMsg] = useState(null);
  const [saving, setSaving] = useState(false);

  useEffect(() => {
    if (config) {
      setForm(config);
    }
  }, [config]);

  const canEdit = Boolean(isAdmin && !isSimulated);
  const isNonAdminGoogleUser = Boolean(!isSimulated && !isAdmin && user && !user.isAnonymous);

  const handleChange = (field, value) => {
    setForm((prev) => ({ ...prev, [field]: value }));
    setStatusMsg(null);
  };

  const handleSubmit = async (e) => {
    e.preventDefault();
    if (!canEdit) return;

    const payload = {
      temp_threshold: Number(form.temp_threshold),
      hysteresis_high: Number(form.hysteresis_high),
      hysteresis_low: Number(form.hysteresis_low),
      read_interval_ms: Number(form.read_interval_ms),
      upload_interval_ms: Number(form.upload_interval_ms),
      buzzer_enabled: Boolean(form.buzzer_enabled),
    };

    const validation = validateConfigInput(payload);
    setErrors(validation.errors);
    if (!validation.valid) return;

    setSaving(true);
    setStatusMsg(null);
    try {
      await onSaveConfig(payload);
      setStatusMsg({ type: 'success', text: 'Configuration saved to Firebase.' });
    } catch (err) {
      setStatusMsg({
        type: 'error',
        text: err?.message || 'Failed to update configuration.',
      });
    } finally {
      setSaving(false);
    }
  };

  return (
    <section className="card config-panel" aria-label="Remote configuration">
      <div className="card__header">
        <div>
          <h2 className="card__title">Remote Configuration</h2>
          <p className="card__subtitle">
            {canEdit
              ? 'Administrator session active'
              : isNonAdminGoogleUser
                ? 'Signed in with Google as read-only viewer (UID does not match VITE_ADMIN_UID)'
                : 'Read-only viewer mode — administrator sign-in required to edit'}
          </p>
        </div>

        {!isSimulated && (
          <div>
            {isAdmin || isNonAdminGoogleUser ? (
              <button type="button" className="btn btn--secondary" onClick={onSignOut}>
                Sign Out ({user?.email || 'User'})
              </button>
            ) : (
              <button type="button" className="btn btn--secondary" onClick={onSignInAdmin}>
                Admin Google Sign-In
              </button>
            )}
          </div>
        )}
      </div>

      <form onSubmit={handleSubmit} className="config-form" noValidate>
        <div className="config-grid">
          <label className="field">
            <span>Threshold (°C)</span>
            <input
              type="number"
              step="0.5"
              value={form.temp_threshold}
              disabled={!canEdit}
              onChange={(e) => handleChange('temp_threshold', e.target.value)}
            />
            {errors.temp_threshold && (
              <small className="field__error">{errors.temp_threshold}</small>
            )}
          </label>

          <label className="field">
            <span>Hysteresis High (°C)</span>
            <input
              type="number"
              step="0.1"
              value={form.hysteresis_high}
              disabled={!canEdit}
              onChange={(e) => handleChange('hysteresis_high', e.target.value)}
            />
            {errors.hysteresis_high && (
              <small className="field__error">{errors.hysteresis_high}</small>
            )}
          </label>

          <label className="field">
            <span>Hysteresis Low (°C)</span>
            <input
              type="number"
              step="0.1"
              value={form.hysteresis_low}
              disabled={!canEdit}
              onChange={(e) => handleChange('hysteresis_low', e.target.value)}
            />
            {errors.hysteresis_low && (
              <small className="field__error">{errors.hysteresis_low}</small>
            )}
          </label>

          <label className="field">
            <span>Read Interval (ms)</span>
            <input
              type="number"
              step="500"
              value={form.read_interval_ms}
              disabled={!canEdit}
              onChange={(e) => handleChange('read_interval_ms', e.target.value)}
            />
            {errors.read_interval_ms && (
              <small className="field__error">{errors.read_interval_ms}</small>
            )}
          </label>

          <label className="field">
            <span>Upload Interval (ms)</span>
            <input
              type="number"
              step="1000"
              value={form.upload_interval_ms}
              disabled={!canEdit}
              onChange={(e) => handleChange('upload_interval_ms', e.target.value)}
            />
            {errors.upload_interval_ms && (
              <small className="field__error">{errors.upload_interval_ms}</small>
            )}
          </label>

          <label className="field field--checkbox">
            <input
              type="checkbox"
              checked={Boolean(form.buzzer_enabled)}
              disabled={!canEdit}
              onChange={(e) => handleChange('buzzer_enabled', e.target.checked)}
            />
            <span>
              Enable Temperature Alert Buzzer
              <small className="field__hint">
                Applies to temperature alerts only; SENSOR_ERROR fault buzzer is never muted.
              </small>
            </span>
          </label>
        </div>

        {statusMsg && (
          <div className={`form-status form-status--${statusMsg.type}`} role="status">
            {statusMsg.text}
          </div>
        )}

        <div className="config-actions">
          <button type="submit" className="btn btn--primary" disabled={!canEdit || saving}>
            {saving ? 'Saving...' : 'Save Configuration'}
          </button>
          {!canEdit && (
            <span className="readonly-note">
              Configuration writes are restricted to the provisioned Firebase Admin UID.
            </span>
          )}
        </div>
      </form>
    </section>
  );
}
