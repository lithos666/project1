================================================================================
  ESP32 DENTAL HANDPIECE TRAINING AI SYSTEM - README
================================================================================

PROJECT OVERVIEW
================================================================================
A real-time AI-based monitoring system for dental handpiece training detection,
deployed on ESP32 with IMU sensor fusion, OLED display feedback, and cloud 
logging via Firebase.

HARDWARE REQUIREMENTS
================================================================================
- ESP32 microcontroller (with WiFi)
- Adafruit LSM6DS3 6-axis IMU (I2C)
- SSD1306 OLED display 128x64 (I2C)
- Push-button switch (GPIO for session control)
- Power supply (USB or battery)

FIRMWARE STRUCTURE
================================================================================
/firmware/main/
├── main.ino                 Entry point; minimal setup/loop delegation
├── config.h                 WiFi/Firebase credentials & device constants
├── globals.h/.cpp           Shared objects (IMU, display, classifier)
├── ai.h/.cpp                AI inference, feature extraction, smoothing
├── ui.h/.cpp                OLED rendering (Apple-style UI)
├── comms.h/.cpp             WiFi, Firebase, upload queue, logging
├── model.h                  Logistic regression weights/biases (static)
└── platformio.ini / Arduino board config

KEY FEATURES
================================================================================

1. PREDICTION SMOOTHING & DEBOUNCE
   - 5-element ring buffer with majority voting
   - Prevents false positives from sensor jitter
   - Time-based debounce: 1.5s for state changes, 5s for repeats

2. ROBUST DATA LOGGING & OFFLINE QUEUE
   - SPIFFS local queue (/upload_queue.txt) for failed uploads
   - Exponential backoff retry (200ms → 400ms → 800ms)
   - Automatic queue flush every 60 seconds
   - Serial logging with timestamps

3. OPTIMIZED SCORING SYSTEM
   - Base score: 100 (perfect technique)
   - Alert penalty: Based on alert density (alerts/minute)
     * Alert rate ≤ 5/min: 0 penalty
     * Alert rate > 5/min: scaled penalty up to 30 points
   - Stop penalty: 15 points per stop event
   - Deviation penalty: Based on average deviation angle
     * 0-5°: 0 penalty
     * 5-15°: linear penalty (1 point per degree)
     * 15°+: capped at 20 points
   - Duration confidence: Sessions < 20 seconds get reduced weight

4. REAL-TIME IMU PROCESSING
   - 8-dimensional feature vector:
     * Roll, Pitch, Yaw (Euler angles)
     * Linear acceleration (g)
     * Velocity (integrated)
     * Deviation from base (angles)
     * Shake level
     * Session time
   - Min-max normalization with scaler arrays
   - 100ms inference rate, 30ms UI refresh

5. CLASS PREDICTIONS
   - Class 0: ALERT (unsafe technique)
   - Class 1: LEVEL (acceptable)
   - Class 2: STOP (critical issue)

SETUP INSTRUCTIONS
================================================================================

1. Arduino IDE / PlatformIO Setup
   - Install ESP32 board (v2.0.12+)
   - Install required libraries:
     * Firebase_Arduino_Client_Library_for_ESP8266_and_ESP32
     * Adafruit LSM6DS3 library
     * Adafruit SSD1306 library
     * ArduinoJson

2. Configure Hardware Pins (globals.h)
   - SWITCH_PIN, OLED_SDA, OLED_SCL, LSM I2C bus
   - Verify I2C addresses (0x6A for LSM6DS3, 0x3C for SSD1306)

3. Update WiFi & Firebase Credentials (config.h)
   - WIFI_SSID / WIFI_PASSWORD
   - API_KEY, DATABASE_URL
   - DEVICE_NAME (for session identification)

4. Compile & Flash
   - Build: `pio run` (PlatformIO) or Arduino IDE Sketch → Verify
   - Upload to ESP32
   - Monitor serial output: 115200 baud

USAGE
================================================================================

1. Power On & Calibration
   - System displays "System Start" splash
   - WiFi connection attempt (15 retries max)
   - 3-second calibration countdown (keep handpiece level)
   - "Standby" screen with WiFi indicator

2. Training Session
   - Press switch to start
   - Real-time feedback:
     * Center circle: OK (green), ALERT (orange), STOP (red)
     * Deviation angle bar
     * Stability/shake level bar
   - Session logs: alerts, max/avg deviation, stops

3. End Session
   - Press switch to stop
   - Score calculated & displayed
   - JSON session record uploaded to Firebase
   - Failed uploads queued locally for retry

4. Data in Firebase
   Path: /sessions/{sessionID}/
   Fields:
   - device: Device name
   - timestamp: Session start time
   - duration: Session length (seconds)
   - score: Final score (0-100)
   - alert_count: Number of alerts
   - stop_count: Number of stops
   - max_deviation: Maximum angle deviation
   - avg_deviation: Average angle deviation
   - algorithm: Model version

SCORING EXAMPLES
================================================================================

Scenario 1: Good Technique
- Duration: 30 sec, Alerts: 1, Stops: 0, Avg Dev: 3°
- Alert penalty: (1*60/30)/5 * 30 = 12 → 12 points
- Dev penalty: 0 (< 5°)
- Score: 100 - 12 - 0 - 0 = 88

Scenario 2: Acceptable (Your Data)
- Duration: 23.66 sec, Alerts: 5, Stops: 0, Avg Dev: 6.9°
- Alert penalty: min(30, (5*60/23.66)/5 * 30) = 30 points
- Dev penalty: 6.9 - 5.0 = 1.9 points
- Duration factor: 23.66/20 → capped at 1.0
- Score: 100 - 30 - 0 - 1.9 = 68

Scenario 3: Poor Technique
- Duration: 45 sec, Alerts: 15, Stops: 2, Avg Dev: 18°
- Alert penalty: min(30, (15*60/45)/5 * 30) = 30 points
- Stop penalty: 2 * 15 = 30 points
- Dev penalty: 10 + (18-15)*0.5 = 11.5 points
- Score: 100 - 30 - 30 - 11.5 = 28.5

TROUBLESHOOTING
================================================================================

Issue: WiFi not connecting
- Check SSID/password in config.h
- Verify router 2.4GHz support
- Check signal strength near device

Issue: No IMU data
- Verify I2C address (scan with Arduino I2C scanner)
- Check SDA/SCL pin definitions
- Confirm LSM6DS3 breakout power & pullup resistors

Issue: High false alert rate
- Run calibration in neutral position (handpiece level)
- Check alert thresholds in prediction smoothing
- Verify sensor mounting stability

Issue: Compilation errors
- Ensure only Firebase_Arduino_Client_Library (not standalone FirebaseJson)
- Run Sketch → Include Library → Manage Libraries → uninstall duplicates
- Check Arduino board selection (ESP32-WROOM or variant)

DATA COLLECTION & MODEL TRAINING
================================================================================

To improve the logistic regression model:
1. Collect labeled training sessions (10+ per class)
2. Export Firebase session logs as CSV
3. Extract 8D feature vectors from raw IMU logs
4. Retrain model with larger dataset
5. Update weight arrays in model.h
6. Flash new firmware

PERFORMANCE METRICS
================================================================================

- Inference latency: ~5ms (100ms update rate)
- UI refresh: 30ms
- WiFi upload: ~500ms-2s per session
- Memory: ~70KB RAM, ~300KB Flash
- Battery life: ~8-10 hours (continuous operation)

FUTURE ENHANCEMENTS
================================================================================

✓ Implemented: 8D feature set, prediction smoothing, debounce, offline queue
✓ Implemented: Real-time OLED feedback, calibration routine
⚠ Planned: Jerk/time-in-band metrics (pending data collection)
⚠ Planned: Adaptive thresholding based on user baseline
⚠ Planned: Bluetooth mobile app integration
⚠ Planned: Model quantization for faster inference

LICENSE & SUPPORT
================================================================================

For questions or issues, contact the development team.

Version: 2.0 (Modular, Firebase, Optimized Scoring)
Last Updated: 2026-01-30
Board Target: ESP32-WROOM-32D
Arduino Core: 2.0.12+

================================================================================
