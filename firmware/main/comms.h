#pragma once
#include <Arduino.h>
#include "globals.h"

void startUpRoutine();
void uploadAndShutdown();
void flushUploadQueue();
bool appendQueueLine(const String &line);
bool tryPushJsonString(const String &s);
void logInfo(const char *fmt, ...);
void logError(const char *fmt, ...);
