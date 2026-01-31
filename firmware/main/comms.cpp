#include "comms.h"
#include "config.h"
#include "ai.h"
#include <SPIFFS.h>
#include <stdarg.h>

const char *QUEUE_PATH = "/upload_queue.txt";
unsigned long last_queue_flush_time = 0;
const unsigned long QUEUE_FLUSH_INTERVAL_MS = 60000;

void logInfo(const char *fmt, ...) {
  char buf[256];
  va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof(buf), fmt, ap); va_end(ap);
  Serial.printf("[%lu] INFO: %s\n", millis(), buf);
}

void logError(const char *fmt, ...) {
  char buf[256];
  va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof(buf), fmt, ap); va_end(ap);
  Serial.printf("[%lu] ERROR: %s\n", millis(), buf);
}

bool appendQueueLine(const String &line) {
  File f = SPIFFS.open(QUEUE_PATH, FILE_APPEND);
  if (!f) {
    logError("Failed open queue for append");
    return false;
  }
  f.println(line);
  f.close();
  logInfo("Saved session to queue (len=%u)", line.length());
  return true;
}

bool tryPushJsonString(const String &s) {
  if (WiFi.status() != WL_CONNECTED) return false;
  FirebaseJson json;
  json.setJsonData(s);
  String path = "/sessions";
  int attempts = 0;
  int max_attempts = 3;
  unsigned long backoff = 200;
  while (attempts < max_attempts) {
    if (Firebase.RTDB.pushJSON(&fbdo, path.c_str(), &json)) {
      logInfo("Uploaded queued session");
      return true;
    } else {
      logError("Upload attempt %d failed: %s", attempts + 1, fbdo.errorReason().c_str());
      attempts++;
      delay(backoff);
      backoff *= 2;
    }
  }
  return false;
}

void flushUploadQueue() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (!SPIFFS.exists(QUEUE_PATH)) return;
  File f = SPIFFS.open(QUEUE_PATH, FILE_READ);
  if (!f) return;
  String remaining = "";
  while (f.available()) {
    String line = f.readStringUntil('\n');
    line.trim();
    if (line.length() == 0) continue;
    if (!tryPushJsonString(line)) {
      remaining += line + "\n";
    }
  }
  f.close();
  File fo = SPIFFS.open(QUEUE_PATH, FILE_WRITE);
  if (fo) {
    if (remaining.length() > 0) fo.print(remaining);
    fo.close();
  }
}

void startUpRoutine() {
  digitalWrite(LED_BUILTIN, LOW);
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(10, 10); display.println("System Start");
  display.setCursor(10, 30); display.println("Connecting WiFi...");
  display.display();

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  int retry = 0;
  while(WiFi.status() != WL_CONNECTED && retry < 15) {
    delay(200); display.print("."); display.display(); retry++;
  }

  if(WiFi.status() == WL_CONNECTED) {
    Firebase.begin(&config, &auth);
    Firebase.reconnectWiFi(true);
    is_wifi_connected = true;
    display.setCursor(10, 50); display.println("WiFi Connected!");
  } else {
    display.setCursor(10, 50); display.println("Offline Mode");
  }
  display.display();
  delay(1000);

  performCalibration();
  session = {0};
  session.start_time = millis();

  if (WiFi.status() == WL_CONNECTED) {
    flushUploadQueue();
  }
}

void uploadAndShutdown() {
  digitalWrite(LED_BUILTIN, HIGH);
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(20, 20); display.println("Switch OFF");
  display.setCursor(20, 40); display.println("Uploading...");
  display.drawRect(10, 52, 108, 6, SSD1306_WHITE);
  display.display();

  if (WiFi.status() != WL_CONNECTED) {
     WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
     int t=0;
     while(WiFi.status() != WL_CONNECTED && t<30) {
        delay(200); t++;
        display.fillRect(12, 54, (t*3)%100, 2, SSD1306_WHITE); display.display();
     }
  }

  if (WiFi.status() == WL_CONNECTED) {
    Firebase.begin(&config, &auth);
    Firebase.reconnectWiFi(true);

    String path = "/sessions";
    float duration = (millis() - session.start_time) / 1000.0;
    int final_score = calculateSmartScore(duration, session.alert_count, session.stop_count, session.avg_deviation);

    String sjson = "{";
    sjson += String("\"device\":\"") + DEVICE_NAME + String("\",");
    sjson += String("\"duration\":") + String(duration, 2) + String(",");
    sjson += String("\"score\":") + String(final_score) + String(",");
    sjson += String("\"max_dev\":") + String(session.max_deviation, 2) + String(",");
    sjson += String("\"avg_dev\":") + String(session.avg_deviation, 3) + String(",");
    sjson += String("\"alerts\":") + String(session.alert_count) + String(",");
    sjson += String("\"algorithm\":\"v2_density\"");
    sjson += String("}");

    display.fillRect(12, 54, 50, 2, SSD1306_WHITE); display.display();

    if (tryPushJsonString(sjson)) {
      display.clearDisplay();
      display.setTextSize(2);
      display.setCursor(35, 25); display.println("DONE!");
      display.setTextSize(1);
      display.setCursor(20, 45); display.println(DEVICE_NAME);
    } else {
      display.clearDisplay();
      display.setCursor(0, 0);
      display.println("Upload queued");
      appendQueueLine(sjson);
    }
  } else {
    display.clearDisplay();
    display.setCursor(20, 30); display.println("No WiFi!");
  }
  display.display();
  delay(3000);
}
