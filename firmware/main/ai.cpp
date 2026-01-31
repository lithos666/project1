#include "ai.h"
#include "comms.h"
#include "ui.h"

// scaler arrays kept local to ai
static float scaler_min[8]   = { -27.66000, -5.68000, -8.37000, 0.00000, 0.00000, 0.02000, 0.00000, 0.00000 };
static float scaler_scale[8] = { 0.01774, 0.08651, 0.05907, 0.66667, 0.02804, 0.08500, 0.10000, 0.01000 };

#define PRED_BUF_SIZE 5
static int pred_buffer[PRED_BUF_SIZE] = {1,1,1,1,1};
static int pred_buf_idx = 0;
static int pred_buf_count = 0;
static unsigned long last_counted_event_time = 0;
static int last_counted_class = -1;
const unsigned long EVENT_DEBOUNCE_MS = 1500;
const unsigned long EVENT_REPEAT_INTERVAL_MS = 5000;

int calculateSmartScore(float duration_sec, int alerts, int stops, float avg_dev) {
  // Base score: 100 (perfect technique)
  float raw_score = 100.0;
  
  // Penalty 1: Alert density (alerts per minute)
  // Expected acceptable range: 0-1 alert per minute for trained users
  // Random motion: typically 5+ alerts per minute
  float alert_rate = (duration_sec > 0) ? (alerts * 60.0 / duration_sec) : 0;
  float alert_penalty = 0.0;
  if (alert_rate <= 1.0) {
    alert_penalty = 0.0;
  } else if (alert_rate <= 3.0) {
    alert_penalty = (alert_rate - 1.0) * 5.0; // 5-10 points
  } else {
    alert_penalty = 10.0 + (alert_rate - 3.0) * 8.0; // 10+ points, steep curve
    if (alert_penalty > 40.0) alert_penalty = 40.0; // max 40 points
  }
  
  // Penalty 2: Stop events (critical issue, heavy penalty)
  // Each stop deducts 25 points
  float stop_penalty = stops * 25.0;
  
  // Penalty 3: Deviation/Shakiness (stricter)
  // avg_dev of 0-3: excellent (0 penalty)
  // avg_dev of 3-8: acceptable (0.5 point per degree)
  // avg_dev of 8-15: poor (4 + steeper curve)
  // avg_dev of 15+: unacceptable (capped at 35 points)
  float dev_penalty = 0.0;
  if (avg_dev < 3.0) {
    dev_penalty = 0.0;
  } else if (avg_dev < 8.0) {
    dev_penalty = (avg_dev - 3.0) * 0.8;
  } else if (avg_dev < 15.0) {
    dev_penalty = 4.0 + (avg_dev - 8.0) * 2.0;
  } else {
    dev_penalty = 18.0 + (avg_dev - 15.0) * 1.5;
    if (dev_penalty > 35.0) dev_penalty = 35.0;
  }
  
  // Duration confidence: sessions < 30sec get reduced credibility
  float duration_factor = 1.0;
  if (duration_sec < 30.0) {
    duration_factor = duration_sec / 30.0;
  }
  
  // Calculate final score
  raw_score = raw_score - alert_penalty - stop_penalty - dev_penalty;
  raw_score *= duration_factor;
  
  // Clamp to [0, 100]
  if (raw_score < 0) raw_score = 0;
  if (raw_score > 100) raw_score = 100;
  
  return (int)raw_score;
}

void performCalibration() {
  for(int i=3; i>0; i--) {
    display.clearDisplay();
    drawWiFiIcon();
    display.setTextSize(2); display.setCursor(10, 15); display.print("Level It");
    display.setTextSize(3); display.setCursor(55, 38); display.print(i);
    display.display();
    delay(1000);
  }
  long num = 0; float sa=0, sy=0, sz=0;
  for(int j=0; j<50; j++) {
      sensors_event_t a, g, t; lsm6ds3.getEvent(&a, &g, &t);
      sa+=a.acceleration.x; sy+=a.acceleration.y; sz+=a.acceleration.z; delay(10);
  }
  smooth_ax=sa/50; smooth_ay=sy/50; smooth_az=sz/50;
  base_roll  = atan2(smooth_ay, smooth_az) * 180.0 / PI;
  base_pitch = atan2(-smooth_ax, sqrt(smooth_ay * smooth_ay + smooth_az * smooth_az)) * 180.0 / PI;
}

void runAI(unsigned long now) {
  sensors_event_t a, g, t;
  lsm6ds3.getEvent(&a, &g, &t);

  smooth_ax = 0.2 * a.acceleration.x + 0.8 * smooth_ax;
  smooth_ay = 0.2 * a.acceleration.y + 0.8 * smooth_ay;
  smooth_az = 0.2 * a.acceleration.z + 0.8 * smooth_az;
  smooth_gx = 0.2 * g.gyro.x + 0.8 * smooth_gx;

  feat.roll  = atan2(smooth_ay, smooth_az) * 180.0 / PI;
  feat.pitch = atan2(-smooth_ax, sqrt(smooth_ay * smooth_ay + smooth_az * smooth_az)) * 180.0 / PI;

  static unsigned long last_loop = 0;
  float dt = (now - last_loop) / 1000.0;
  last_loop = now;
  feat.yaw += (smooth_gx * 57.2958) * dt;

  float acc_g = sqrt(pow(smooth_ax,2)+pow(smooth_ay,2)+pow(smooth_az,2)) / 9.80665;
  feat.acc_linear_g = abs(acc_g - 1.0);
  if (feat.acc_linear_g > 0.05) feat.velocity += feat.acc_linear_g * dt;
  else feat.velocity *= 0.95;

  float dr = feat.roll - base_roll;
  float dp = feat.pitch - base_pitch;
  feat.deviation = sqrt(dr*dr + dp*dp);
  feat.take_time = (now - session.start_time) / 1000.0;
  feat.shake_level = feat.acc_linear_g * 5.0;

  if (feat.deviation > session.max_deviation) session.max_deviation = feat.deviation;
  session.avg_deviation = ((session.avg_deviation * session.sample_count) + feat.deviation) / (session.sample_count + 1);
  session.sample_count++;

  if (now - last_ai_time > 100) {
    last_ai_time = now;
    float raw[8] = {feat.roll, feat.pitch, feat.yaw, feat.acc_linear_g, feat.velocity, feat.deviation, feat.shake_level, feat.take_time};
    float input[8];
    for(int i=0; i<8; i++) {
      float val = (raw[i] - scaler_min[i]) * scaler_scale[i];
      if(val>5) val=5; if(val<-5) val=-5;
      input[i] = val;
    }

    int raw_pred = classifier.predict(input);
    if (feat.deviation > 18.0) raw_pred = 2;

    pred_buffer[pred_buf_idx] = raw_pred;
    pred_buf_idx = (pred_buf_idx + 1) % PRED_BUF_SIZE;
    if (pred_buf_count < PRED_BUF_SIZE) pred_buf_count++;

    int counts[3] = {0,0,0};
    for (int i = 0; i < pred_buf_count; i++) counts[pred_buffer[i]]++;
    int smoothed = 0;
    if (counts[1] >= counts[0] && counts[1] >= counts[2]) smoothed = 1;
    else if (counts[0] >= counts[1] && counts[0] >= counts[2]) smoothed = 0;
    else smoothed = 2;

    predicted_class = smoothed;

    unsigned long now_ms = millis();
    if (smoothed != last_counted_class) {
      if (now_ms - last_counted_event_time > EVENT_DEBOUNCE_MS) {
        if (smoothed == 0) session.alert_count++;
        if (smoothed == 2) session.stop_count++;
        last_counted_class = smoothed;
        last_counted_event_time = now_ms;
      }
    } else {
      if ((smoothed == 0 || smoothed == 2) && (now_ms - last_counted_event_time > EVENT_REPEAT_INTERVAL_MS)) {
        if (smoothed == 0) session.alert_count++;
        if (smoothed == 2) session.stop_count++;
        last_counted_event_time = now_ms;
      }
    }
  }

  if (now - last_ui_time > 30) {
    last_ui_time = now;
    ui_deviation = 0.3 * feat.deviation + 0.7 * ui_deviation;
    float target = 100.0 - (feat.shake_level * 100.0);
    if(target<0) target=0; if(target>100) target=100;
    ui_shake_bar = (target < ui_shake_bar) ? (0.8*target+0.2*ui_shake_bar) : (0.15*target+0.85*ui_shake_bar);
    drawAppleUI();
  }
}
