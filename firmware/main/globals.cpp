#include "globals.h"

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
Adafruit_LSM6DS3 lsm6ds3;
Eloquent::ML::Port::LogisticRegression classifier;

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

SessionMetrics session = {0};
Features feat = {0};

int predicted_class = 1;
float ui_deviation = 0, ui_shake_bar = 0;

float smooth_ax = 0, smooth_ay = 0, smooth_az = 0, smooth_gx = 0;
float base_roll = 0, base_pitch = 0;

unsigned long last_ui_time = 0;
unsigned long last_ai_time = 0;
unsigned long last_wifi_check_time = 0;

bool is_wifi_connected = false;
bool system_active = false;
