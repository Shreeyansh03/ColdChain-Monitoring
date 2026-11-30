// =============================================================================
// firebase/db.js — Real-time RTDB subscriptions matching Stage 2 schema
// =============================================================================
import {
  ref,
  query,
  limitToLast,
  onValue,
  set,
} from 'firebase/database';

function formatDbError(err) {
  if (!err) return 'Unknown database error';
  if (err.code === 'PERMISSION_DENIED' || /permission_denied/i.test(err.message || '')) {
    return 'Permission denied by Firebase Realtime Database security rules.';
  }
  return err.message || 'Database connection error.';
}

export function subscribeLatestReading(db, onData, onError) {
  const r = ref(db, '/readings/latest');
  return onValue(
    r,
    (snap) => {
      onData(snap.exists() ? snap.val() : null);
    },
    (err) => onError?.(formatDbError(err))
  );
}

export function subscribeHistory(db, limitCount = 200, onData, onError) {
  const q = query(ref(db, '/readings/history'), limitToLast(limitCount));
  return onValue(
    q,
    (snap) => {
      if (!snap.exists()) {
        onData([]);
        return;
      }
      const raw = snap.val();
      const entries = Object.entries(raw).map(([id, val]) => ({ id, ...val }));
      onData(entries);
    },
    (err) => onError?.(formatDbError(err))
  );
}

export function subscribeAlerts(db, limitCount = 100, onData, onError) {
  const q = query(ref(db, '/alerts'), limitToLast(limitCount));
  return onValue(
    q,
    (snap) => {
      if (!snap.exists()) {
        onData([]);
        return;
      }
      const raw = snap.val();
      const entries = Object.entries(raw)
        .map(([id, val]) => ({ id, ...val }))
        .reverse(); // Newest first (Firebase push keys are chronological)
      onData(entries);
    },
    (err) => onError?.(formatDbError(err))
  );
}

export function subscribeDevice(db, deviceId, onData, onError) {
  const r = ref(db, `/devices/${deviceId}`);
  return onValue(
    r,
    (snap) => {
      if (!snap.exists()) {
        onData(null);
        return;
      }
      onData({ ...snap.val(), _receivedAtMs: Date.now() });
    },
    (err) => onError?.(formatDbError(err))
  );
}

export function subscribeConfig(db, onData, onError) {
  const r = ref(db, '/config');
  return onValue(
    r,
    (snap) => {
      onData(snap.exists() ? snap.val() : null);
    },
    (err) => onError?.(formatDbError(err))
  );
}

export async function updateRemoteConfig(db, config) {
  await set(ref(db, '/config'), config);
}
