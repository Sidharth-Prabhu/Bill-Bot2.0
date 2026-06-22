#include "local_storage.h"

Preferences preferences;

// ============================================================
// API Key Storage (persisted in NVS flash)
// The API key is received during OTP-based pairing with the
// Spring Boot backend and persists across reboots.
// ============================================================

void saveApiKey(const String &key)
{
    preferences.begin("local", false);
    preferences.putString("apiKey", key);
    Serial.print("API Key Saved: ");
    Serial.println(key.c_str());
    preferences.end();
}

String readApiKey()
{
    preferences.begin("local", false);
    String key = "";

    if (preferences.isKey("apiKey"))
    {
        key = preferences.getString("apiKey", "");
    }

    preferences.end();
    return key;
}

void clearApiKey()
{
    preferences.begin("local", false);
    preferences.remove("apiKey");
    Serial.println("API Key Cleared!");
    preferences.end();
}

// ============================================================
// Firmware Version Storage (for OTA updates)
// ============================================================

String readFirmwareVersion()
{
    preferences.begin("local", false);
    String version = "";

    if (preferences.isKey("version"))
    {
        version = preferences.getString("version", "1.0.0");
    }

    preferences.end();
    return version;
}

void saveFirmwareVersion(const String &newVersion)
{
    preferences.begin("local", false);
    preferences.putString("version", newVersion);
    Serial.print("Firmware Version Saved:");
    Serial.println(newVersion.c_str());
    preferences.end();
}

void clearFirmwareVersion()
{
    preferences.begin("local", false);
    preferences.remove("version");
    Serial.println("Firmware Version Cleared!");
    preferences.end();
}

// ============================================================
// Last Processed Order ID (duplicate print detection)
// ============================================================

void saveId(const String &paymentId)
{
    preferences.begin("local", false);
    preferences.putString("id", paymentId);
    Serial.print("Id Saved:");
    Serial.println(paymentId.c_str());
    preferences.end();
}

String readId()
{
    preferences.begin("local", false);

    String id = "";
    if (preferences.isKey("id"))
    {
        id = preferences.getString("id");
    }

    preferences.end();
    return id;
}

void clearId()
{
    preferences.begin("local", false);
    preferences.remove("id");
    Serial.println("Id Cleared!");
    preferences.end();
}