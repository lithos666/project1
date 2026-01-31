#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_LSM6DS3.h>
#include <math.h>
#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <SPIFFS.h>

#include "config.h"
#include "globals.h"
#include "comms.h"
#include "ai.h"
#include "ui.h"

// ================= D. Setup (精简版) =================
void setup() {
  Serial.begin(115200);
  delay(2000);

  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(SWITCH_PIN, INPUT_PULLUP);

  // 初始化屏幕
  Wire.begin(OLED_SDA, OLED_SCL);
  Wire.setClock(400000);
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) for(;;);
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.display();

  // 初始化 IMU
  Wire1.begin(IMU_SDA, IMU_SCL);
  Wire1.setClock(400000);
  lsm6ds3.begin_I2C(0x6B, &Wire1);

  // 初始化 Firebase 配置 (但不连接，等到 startUpRoutine 再连)
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  config.signer.test_mode = true;

  // 初始化 SPIFFS
  if (!SPIFFS.begin(true)) {
    Serial.println("[ERROR] SPIFFS mount failed");
  } else {
    Serial.println("[INFO] SPIFFS mounted");
  }
}

// ================= E. Loop =================
void loop() {
  bool switch_is_on = (digitalRead(SWITCH_PIN) == LOW);

  if (switch_is_on) {
    if (!system_active) {
      startUpRoutine();
      system_active = true;
    }

    runAI(millis());

    if (millis() - last_wifi_check_time > 2000) {
      last_wifi_check_time = millis();
      is_wifi_connected = (WiFi.status() == WL_CONNECTED);
    }

    if (is_wifi_connected) flushUploadQueue();
  } else {
    if (system_active) {
      uploadAndShutdown();
      system_active = false;
    }

    showStandbyScreen();
    delay(100);
  }
}
