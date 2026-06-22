#ifndef Token_Storage_H
#define Token_Storage_H

#include <Preferences.h>

// API Key storage (replaces old JWT token storage)
void saveApiKey(const String &key);
String readApiKey();
void clearApiKey();

// Firmware version storage (for OTA)
String readFirmwareVersion();
void saveFirmwareVersion(const String &newVersion);
void clearFirmwareVersion();

// Last processed order ID storage (duplicate detection)
String readId();
void saveId(const String &paymentId);
void clearId();

#endif