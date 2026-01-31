#pragma once
#include <Adafruit_SSD1306.h>
#include <Adafruit_LSM6DS3.h>
#include <Firebase_ESP_Client.h>
#include "model.h"

// Hardware pins
#define SWITCH_PIN D1
#define OLED_SDA D4
#define OLED_SCL D5
#define IMU_SDA  D2
#define IMU_SCL  D3
#ifndef LED_BUILTIN
#define LED_BUILTIN 21
#endif

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

struct SessionMetrics {
  unsigned long start_time;
  float max_deviation;
  float avg_deviation;
  int alert_count;
  int stop_count;
  unsigned long sample_count;
};

struct Features {
  float roll, pitch, yaw;
  float acc_linear_g;
  float velocity;
  float deviation;
  float shake_level;
  float take_time;
};

// Shared globals
extern Adafruit_SSD1306 display;
extern Adafruit_LSM6DS3 lsm6ds3;
extern Eloquent::ML::Port::LogisticRegression classifier;

extern FirebaseData fbdo;
extern FirebaseAuth auth;
extern FirebaseConfig config;

extern SessionMetrics session;
extern Features feat;

extern int predicted_class;
extern float ui_deviation;
extern float ui_shake_bar;

extern float smooth_ax, smooth_ay, smooth_az, smooth_gx;
extern float base_roll, base_pitch;

extern unsigned long last_ui_time;
extern unsigned long last_ai_time;
extern unsigned long last_wifi_check_time;

extern bool is_wifi_connected;
extern bool system_active;
