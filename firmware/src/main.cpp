// =============================================================================
// main.cpp — Cold Chain Monitoring System (Stage 2: Cloud Connectivity)
//
// Non-blocking millis()-based main loop:
//   - Local monitoring (DHT11 every 2s, LCD, LEDs, buzzer) runs independently
//     of Wi-Fi or Firebase availability.
//   - Wi-Fi reconnects automatically in the background without rebooting.
//   - NTP synchronizes UTC time when Wi-Fi is up; falls back to uptime_ms.
//   - RAM RingBuffer queues up to 10 readings (~20s at 2s sampling) and
//     flushes to Firebase every uploadIntervalMs (default 10s).
//   - Remote /config is fetched on connect and every 60s, then validated.
// =============================================================================
#include <Arduino.h>

#include "config.h"
#include "common/types.h"
#include "common/config_validator.h"
#include "sensor/dht_sensor.h"
#include "display/lcd_display.h"
#include "alerts/alert_manager.h"
#include "alerts/hardware_outputs.h"
#include "connectivity/wifi_manager.h"
#include "connectivity/firebase_client.h"
#include "utils/ntp_time.h"
#include "utils/ring_buffer.h"

#ifndef FIRMWARE_VERSION
#define FIRMWARE_VERSION "1.0.0"
#endif

static const uint32_t CONFIG_POLL_INTERVAL_MS = 60000UL;

// ── Module instances ─────────────────────────────────────────────────────────
static DHTSensor       g_sensor(DHT_PIN, DHT_TYPE);
static LCDDisplay      g_lcd(LCD_I2C_ADDR, LCD_COLS, LCD_ROWS, LCD_SDA_PIN, LCD_SCL_PIN);
static AlertManager    g_alertManager(TEMP_THRESHOLD,
                                      HYSTERESIS_HIGH,
                                      HYSTERESIS_LOW,
                                      SENSOR_ERROR_FAIL_COUNT,
                                      SENSOR_RECOVERY_COUNT);
static HardwareOutputs g_outputs(LED_GREEN_PIN, LED_RED_PIN, BUZZER_PIN);
static WifiManager     g_wifi(WIFI_SSID, WIFI_PASSWORD, WIFI_RETRY_INTERVAL_MS);
static NtpTime         g_ntp(NTP_RESYNC_INTERVAL_MS);
static FirebaseClientWrapper g_firebase;
static RingBuffer<SensorData, RING_BUFFER_CAPACITY> g_readingBuffer;

// ── Runtime state & active validated config ──────────────────────────────────
static RemoteConfig g_activeConfig = {
    TEMP_THRESHOLD,
    HYSTERESIS_HIGH,
    HYSTERESIS_LOW,
    SENSOR_READ_INTERVAL_MS,
    UPLOAD_INTERVAL_MS,
    true
};

static unsigned long g_lastSensorReadMs = 0;
static unsigned long g_lastUploadMs     = 0;
static unsigned long g_lastHeartbeatMs  = 0;
static unsigned long g_lastConfigPollMs = 0;
static bool          g_firstReadDone    = false;
static bool          g_initialConfigFetched = false;
static AlertState    g_currentState     = AlertState::NORMAL;

static const char* stateToString(AlertState s) {
    switch (s) {
        case AlertState::NORMAL:       return "NORMAL";
        case AlertState::ALERT:        return "ALERT";
        case AlertState::SENSOR_ERROR: return "SENSOR_ERROR";
    }
    return "UNKNOWN";
}

static const char* eventTypeToString(AlertEventType t) {
    switch (t) {
        case AlertEventType::TEMP_EXCEEDED:        return "TEMP_EXCEEDED";
        case AlertEventType::TEMP_RESOLVED:        return "TEMP_RESOLVED";
        case AlertEventType::SENSOR_ERROR_ENTERED: return "SENSOR_ERROR";
        case AlertEventType::SENSOR_RECOVERED:     return "SENSOR_RECOVERED";
    }
    return "UNKNOWN";
}

static void onRemoteConfigReceived(const RemoteConfig& incoming) {
    RemoteConfig validated = incoming;
    const bool allValid = validateRemoteConfig(validated, g_activeConfig);
    if (!allValid) {
        Serial.println("[CONFIG] Remote config had out-of-range values; clamped to safe bounds.");
    }

    g_activeConfig = validated;
    g_alertManager.setThreshold(g_activeConfig.tempThreshold);
    g_alertManager.setHysteresis(g_activeConfig.hysteresisHigh, g_activeConfig.hysteresisLow);

    Serial.printf("[CONFIG] Applied: threshold=%.1fC, hyst=+%.1f/-%.1f, read=%lums, upload=%lums, buzzer=%s\n",
                  g_activeConfig.tempThreshold,
                  g_activeConfig.hysteresisHigh,
                  g_activeConfig.hysteresisLow,
                  static_cast<unsigned long>(g_activeConfig.readIntervalMs),
                  static_cast<unsigned long>(g_activeConfig.uploadIntervalMs),
                  g_activeConfig.buzzerEnabled ? "ON" : "OFF");
}

static void onReadingUploadComplete(bool success) {
    if (success) {
        SensorData popped;
        g_readingBuffer.pop(popped);
        Serial.printf("[FIREBASE] Reading uploaded. Buffer remaining=%u\n",
                      static_cast<unsigned>(g_readingBuffer.size()));
    } else {
        Serial.println("[FIREBASE] Reading upload failed; retained in RAM buffer for retry.");
    }
}

void setup() {
    Serial.begin(115200);
    delay(200);   // Brief UART stabilization on boot only
    Serial.println();
    Serial.println("==========================================");
    Serial.printf("Cold Chain Monitoring System v%s\n", FIRMWARE_VERSION);
    Serial.printf("Device ID: %s\n", DEVICE_ID);
    Serial.println("Stage 2: Local monitoring + Cloud sync");
    Serial.println("==========================================");

    g_outputs.begin();
    g_sensor.begin();
    g_lcd.begin();
    g_lcd.showStartup(FIRMWARE_VERSION);

    g_outputs.update(g_currentState, g_activeConfig.buzzerEnabled, millis());

    // Start non-blocking Wi-Fi and configure Firebase client
    g_wifi.begin();
    g_firebase.setConfigCallback(onRemoteConfigReceived);
    g_firebase.setReadingResultCallback(onReadingUploadComplete);
    g_firebase.begin(FIREBASE_API_KEY,
                       FIREBASE_DATABASE_URL,
                       DEVICE_EMAIL,
                       DEVICE_PASSWORD,
                       DEVICE_ID,
                       FIRMWARE_VERSION);
}

void loop() {
    const unsigned long now = millis();

    // 1. Connectivity & time maintenance (always non-blocking)
    g_wifi.update(now);
    const bool wifiUp = g_wifi.isConnected();
    g_ntp.update(wifiUp, now);
    g_firebase.loop(wifiUp);

    // 2. Sensor reading & alert evaluation (runs independently of Wi-Fi/Firebase)
    if (!g_firstReadDone || (now - g_lastSensorReadMs >= g_activeConfig.readIntervalMs)) {
        g_lastSensorReadMs = now;
        g_firstReadDone    = true;

        const SensorReading reading = g_sensor.read();
        const AlertResult   res     = g_alertManager.evaluate(reading);
        g_currentState = res.state;

        uint64_t      ts     = 0;
        TimestampType tsType = TimestampType::UPTIME_MS;
        g_ntp.getTimestamp(now, ts, tsType);

        if (reading.valid) {
            Serial.printf("[DATA] T=%.1fC, H=%.1f%%, State=%s, tsType=%s\n",
                          reading.temperature, reading.humidity,
                          stateToString(g_currentState),
                          (tsType == TimestampType::UTC_MS) ? "utc_ms" : "uptime_ms");
        } else {
            Serial.printf("[WARN] Invalid sensor reading, State=%s\n",
                          stateToString(g_currentState));
        }

        if (res.hasEvent) {
            Serial.printf("[EVENT] %s (T=%.1fC, threshold=%.1fC)\n",
                          eventTypeToString(res.event.type),
                          res.event.temperature,
                          res.event.threshold);
            g_firebase.pushAlert(res.event, ts, tsType);
        }

        // Update local 16x2 LCD
        g_lcd.update(reading, g_currentState, wifiUp);

        // Buffer valid readings in RAM
        if (reading.valid) {
            SensorData data;
            data.temperature = reading.temperature;
            data.humidity    = reading.humidity;
            data.alert       = (g_currentState == AlertState::ALERT);
            data.fault       = (g_currentState == AlertState::SENSOR_ERROR);
            data.valid       = reading.valid;
            data.timestamp   = ts;
            data.tsType      = tsType;
            g_readingBuffer.push(data);
        }
    }

    // 3. Drive local LEDs and non-blocking buzzer pattern every loop tick
    g_outputs.update(g_currentState, g_activeConfig.buzzerEnabled, now);

    // 4. Cloud sync tasks (only when FirebaseApp is authenticated & ready)
    if (g_firebase.isReady()) {
        // Fetch remote config on first ready and every CONFIG_POLL_INTERVAL_MS
        if (!g_initialConfigFetched || (now - g_lastConfigPollMs >= CONFIG_POLL_INTERVAL_MS)) {
            g_lastConfigPollMs     = now;
            g_initialConfigFetched = true;
            g_firebase.fetchConfig();
        }

        // Upload oldest buffered reading every uploadIntervalMs
        if (!g_readingBuffer.isEmpty() &&
            !g_firebase.isUploadPending() &&
            (now - g_lastUploadMs >= g_activeConfig.uploadIntervalMs)) {
            SensorData nextReading;
            if (g_readingBuffer.peek(nextReading)) {
                g_lastUploadMs = now;
                g_firebase.pushReading(nextReading);
            }
        }

        // Device heartbeat every HEARTBEAT_INTERVAL_MS
        if (now - g_lastHeartbeatMs >= HEARTBEAT_INTERVAL_MS) {
            g_lastHeartbeatMs = now;
            uint64_t      hbTs   = 0;
            TimestampType hbType = TimestampType::UPTIME_MS;
            g_ntp.getTimestamp(now, hbTs, hbType);
            g_firebase.pushHeartbeat(g_wifi.getRssi(),
                                     g_wifi.getLocalIP(),
                                     static_cast<uint64_t>(now),
                                     hbTs,
                                     hbType);
        }
    }
}
