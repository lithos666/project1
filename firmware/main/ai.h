#pragma once
#include "globals.h"

void runAI(unsigned long now);
void performCalibration();
int calculateSmartScore(float duration_sec, int alerts, int stops, float avg_dev);
