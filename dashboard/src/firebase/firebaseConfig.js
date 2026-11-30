// =============================================================================
// firebase/firebaseConfig.js — Environment-based Firebase initialization
//
// Reads all credentials from Vite environment variables (import.meta.env).
// Never hardcodes secrets or embeds service-account private keys.
// =============================================================================
import { initializeApp, getApps } from 'firebase/app';
import { getDatabase } from 'firebase/database';
import { getAuth } from 'firebase/auth';

const firebaseConfig = {
  apiKey: import.meta.env.VITE_FIREBASE_API_KEY,
  authDomain: import.meta.env.VITE_FIREBASE_AUTH_DOMAIN,
  databaseURL: import.meta.env.VITE_FIREBASE_DATABASE_URL,
  projectId: import.meta.env.VITE_FIREBASE_PROJECT_ID,
  storageBucket: import.meta.env.VITE_FIREBASE_STORAGE_BUCKET,
  messagingSenderId: import.meta.env.VITE_FIREBASE_MESSAGING_SENDER_ID,
  appId: import.meta.env.VITE_FIREBASE_APP_ID,
};

export function isFirebaseConfigured() {
  return Boolean(
    firebaseConfig.apiKey &&
      firebaseConfig.databaseURL &&
      firebaseConfig.projectId &&
      firebaseConfig.appId
  );
}

let cachedServices = null;

export function getFirebaseServices() {
  if (!isFirebaseConfigured()) {
    return {
      configured: false,
      app: null,
      db: null,
      auth: null,
      error: 'Firebase environment variables are not configured. Set VITE_FIREBASE_* in dashboard/.env or use Simulation Mode.',
    };
  }

  if (cachedServices) {
    return cachedServices;
  }

  try {
    const app = getApps().length > 0 ? getApps()[0] : initializeApp(firebaseConfig);
    const db = getDatabase(app);
    const auth = getAuth(app);
    cachedServices = { configured: true, app, db, auth, error: null };
    return cachedServices;
  } catch (err) {
    return {
      configured: true,
      app: null,
      db: null,
      auth: null,
      error: err?.message || 'Failed to initialize Firebase SDK.',
    };
  }
}
