# Firebase Configuration & Security Setup

## 1. Enable Authentication Providers

In the [Firebase Console](https://console.firebase.google.com/) for project `cold-chain-monitor-96bc9`:

1. Open **Authentication → Sign-in method**.
2. Enable **Email/Password** (used by the ESP32 device).
3. Enable **Anonymous** (used by read-only dashboard viewers).
4. Enable **Google** (used by the dashboard administrator).

---

## 2. Create the Dedicated Device Account

1. Go to **Authentication → Users → Add user**.
2. Create a dedicated machine account, e.g. `device-unit01@coldchain.local` with a strong generated password.
3. Copy the **User UID** generated for this account (`DEVICE_UID_HERE`).
4. Put `DEVICE_EMAIL` and `DEVICE_PASSWORD` into your local gitignored `firmware/src/config.h` (never commit `config.h`).

---

## 3. Identify the Administrator UID

1. Sign in once on the dashboard with your Google account (or check **Authentication → Users** after signing in).
2. Copy your Google user's **User UID** (`ADMIN_UID_HERE`).
3. Set `VITE_ADMIN_UID=<ADMIN_UID_HERE>` in your local `dashboard/.env` so the UI enables configuration editing only for that exact UID. Google Sign-In alone does **not** grant admin privileges.

> **Why UID-based admin rules?** UID-based authorization (`auth.uid === 'ADMIN_UID_HERE'`) avoids requiring a separate Firebase Admin SDK script or Cloud Function just to assign custom claims, while keeping device UID and admin UID strictly separated.

---

## 4. Deploy Realtime Database Security Rules

1. Open [firebase/database.rules.json](../firebase/database.rules.json).
2. Replace `DEVICE_UID_HERE` with the device user's UID from Step 2.
3. Replace `ADMIN_UID_HERE` with the administrator's UID from Step 3.
4. Deploy the rules via Firebase CLI (`firebase deploy --only database`) or paste them into **Realtime Database → Rules** in the Firebase Console and click **Publish**.

> [!CAUTION]
> Never leave default open rules (`".read": true, ".write": true`) in place, and never commit real credentials or `config.h`.
