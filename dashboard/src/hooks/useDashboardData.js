// =============================================================================
// hooks/useDashboardData.js — Unified data & auth hook for Live / Sim modes
//
// In Simulation Mode: runs local mockDataGenerator interval, zero Firebase calls.
// In Live Mode: signs in anonymously (read-only), subscribes to RTDB nodes,
// and cleans up all listeners on unmount. Never silently falls back to sim data.
// =============================================================================
import { useEffect, useState, useCallback } from 'react';
import {
  onAuthStateChanged,
  signInAnonymously,
  GoogleAuthProvider,
  signInWithPopup,
  signOut,
} from 'firebase/auth';
import { getFirebaseServices } from '../firebase/firebaseConfig';
import {
  subscribeLatestReading,
  subscribeHistory,
  subscribeAlerts,
  subscribeDevice,
  subscribeConfig,
  updateRemoteConfig,
} from '../firebase/db';
import {
  createInitialSimulationState,
  advanceSimulationState,
  DEFAULT_SIM_CONFIG,
} from '../simulation/mockDataGenerator';
import { DEFAULT_DEVICE_ID } from '../utils/formatters';

export function useDashboardData(simulationMode, deviceId = DEFAULT_DEVICE_ID) {
  const [simState, setSimState] = useState(() => createInitialSimulationState());

  const [liveState, setLiveState] = useState({
    loading: true,
    latest: null,
    history: [],
    alerts: [],
    device: null,
    config: null,
    error: null,
    authError: null,
    user: null,
  });

  // ── Simulation Mode Loop ──────────────────────────────────────────────────
  useEffect(() => {
    if (!simulationMode) return undefined;

    const timer = setInterval(() => {
      setSimState((prev) => advanceSimulationState(prev, Date.now()));
    }, 2000);

    return () => clearInterval(timer);
  }, [simulationMode]);

  // ── Live Firebase Auth + RTDB Listeners ───────────────────────────────────
  useEffect(() => {
    if (simulationMode) return undefined;

    const services = getFirebaseServices();
    if (!services.configured || services.error || !services.db || !services.auth) {
      setLiveState((prev) => ({
        ...prev,
        loading: false,
        error: services.error || 'Firebase is not configured.',
      }));
      return undefined;
    }

    const { db, auth } = services;
    let unsubscribes = [];
    let cancelled = false;

    const cleanupListeners = () => {
      unsubscribes.forEach((u) => {
        try {
          u();
        } catch {
          // ignore cleanup errors
        }
      });
      unsubscribes = [];
    };

    const handleDbError = (errMsg) => {
      if (cancelled) return;
      setLiveState((prev) => ({ ...prev, loading: false, error: errMsg }));
    };

    const attachListeners = () => {
      cleanupListeners();
      unsubscribes = [
        subscribeLatestReading(
          db,
          (latest) => setLiveState((p) => ({ ...p, loading: false, latest, error: null })),
          handleDbError
        ),
        subscribeHistory(
          db,
          200,
          (history) => setLiveState((p) => ({ ...p, history })),
          handleDbError
        ),
        subscribeAlerts(
          db,
          100,
          (alerts) => setLiveState((p) => ({ ...p, alerts })),
          handleDbError
        ),
        subscribeDevice(
          db,
          deviceId,
          (device) => setLiveState((p) => ({ ...p, device })),
          handleDbError
        ),
        subscribeConfig(
          db,
          (config) => setLiveState((p) => ({ ...p, config })),
          handleDbError
        ),
      ];
    };

    const unsubAuth = onAuthStateChanged(auth, async (user) => {
      if (cancelled) return;
      if (!user) {
        try {
          await signInAnonymously(auth);
        } catch (err) {
          if (!cancelled) {
            setLiveState((p) => ({
              ...p,
              loading: false,
              authError: err?.message || 'Anonymous authentication failed.',
            }));
          }
        }
        return;
      }

      setLiveState((p) => ({ ...p, user, authError: null }));
      attachListeners();
    });

    return () => {
      cancelled = true;
      unsubAuth();
      cleanupListeners();
    };
  }, [simulationMode, deviceId]);

  const signInAdmin = useCallback(async () => {
    if (simulationMode) return;
    const services = getFirebaseServices();
    if (!services.auth) return;
    const provider = new GoogleAuthProvider();
    await signInWithPopup(services.auth, provider);
  }, [simulationMode]);

  const signOutUser = useCallback(async () => {
    if (simulationMode) return;
    const services = getFirebaseServices();
    if (!services.auth) return;
    await signOut(services.auth);
  }, [simulationMode]);

  const saveConfig = useCallback(
    async (newConfig) => {
      if (simulationMode) {
        setSimState((prev) => ({ ...prev, config: { ...newConfig } }));
        return;
      }
      const services = getFirebaseServices();
      if (!services.db) {
        throw new Error('Firebase database is not initialized.');
      }
      await updateRemoteConfig(services.db, newConfig);
    },
    [simulationMode]
  );

  if (simulationMode) {
    return {
      loading: false,
      latest: simState.latest,
      history: simState.history,
      alerts: simState.alerts,
      device: simState.device,
      config: simState.config || DEFAULT_SIM_CONFIG,
      error: null,
      authError: null,
      user: { uid: 'sim-viewer', isAnonymous: true },
      isAdmin: false, // Viewer read-only boundaries demonstrated even in sim
      signInAdmin,
      signOutUser,
      saveConfig,
    };
  }

  // Admin privileges require BOTH a non-anonymous Google session AND an exact
  // match against VITE_ADMIN_UID. Google Sign-In alone keeps the user read-only.
  const configuredAdminUid = (import.meta.env.VITE_ADMIN_UID || '').trim();
  const isAdmin = Boolean(
    configuredAdminUid &&
      liveState.user &&
      !liveState.user.isAnonymous &&
      liveState.user.uid === configuredAdminUid
  );

  return {
    loading: liveState.loading,
    latest: liveState.latest,
    history: liveState.history,
    alerts: liveState.alerts,
    device: liveState.device,
    config: liveState.config,
    error: liveState.error,
    authError: liveState.authError,
    user: liveState.user,
    isAdmin,
    signInAdmin,
    signOutUser,
    saveConfig,
  };
}
