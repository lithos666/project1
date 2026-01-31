#include "ui.h"

void drawWiFiIcon() {
  if (is_wifi_connected) display.fillCircle(122, 5, 3, SSD1306_WHITE);
  else {
    display.drawCircle(122, 5, 3, SSD1306_WHITE);
    display.drawLine(119, 8, 125, 2, SSD1306_WHITE);
  }
}

void showStandbyScreen() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(30, 25); display.println("Standby");
  display.setCursor(20, 40); display.println("Turn Switch ON");
  if(WiFi.status() == WL_CONNECTED) display.fillCircle(120, 5, 2, SSD1306_WHITE);
  else display.drawCircle(120, 5, 2, SSD1306_WHITE);
  display.display();
}

void drawAppleUI() {
  display.clearDisplay();
  drawWiFiIcon();
  int cx = 28, cy = 32, r = 22;
  if (predicted_class == 1) {
    display.fillCircle(cx, cy, r, SSD1306_WHITE); display.fillCircle(cx, cy, r-3, SSD1306_BLACK);
    display.setCursor(cx-6, cy-3); display.setTextSize(1); display.print("OK");
  } else if (predicted_class == 0) {
    display.drawRect(cx-r, cy-r, r*2, r*2, SSD1306_WHITE);
    display.setCursor(cx-2, cy-3); display.print("!");
  } else {
    display.fillCircle(cx, cy, r, SSD1306_WHITE); display.setTextColor(SSD1306_BLACK);
    display.setCursor(cx-10, cy-3); display.print("STOP"); display.setTextColor(SSD1306_WHITE);
  }
  display.drawFastVLine(60, 10, 44, SSD1306_WHITE);
  display.setTextSize(1); display.setCursor(68, 12); display.print("Dev:");
  display.setTextSize(2); display.setCursor(68, 22); display.print(ui_deviation, 1);
  display.setTextSize(1); display.print("o");
  display.setCursor(68, 45); display.print("Stb");
  display.drawRect(90, 45, 38, 6, SSD1306_WHITE);
  int fill = (int)((ui_shake_bar / 100.0) * 36);
  if (fill > 0) display.fillRect(91, 47, fill, 2, SSD1306_WHITE);
  display.display();
}
