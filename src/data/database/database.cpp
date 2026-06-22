#include "database.h"

String oldOtp;
String currentOtp;

// ============================================================
// GET ORDER DETAILS
// Fetches order from Spring Boot backend using X-API-KEY header.
// Endpoint: GET /api/terminals/orders/{orderNumber}
// Returns: "responseCode:responseBody"
// ============================================================
String getData(String orderNumber)
{
    HTTPClient httpClient;
    String data = "";
    String path = orderUrl + orderNumber;

    httpClient.begin(path);
    httpClient.setTimeout(30000);
    httpClient.addHeader("Content-Type", "application/json");
    httpClient.addHeader("X-API-KEY", apiKey);

    int responseCode = httpClient.GET();
    if (responseCode >= 200 && responseCode < 300)
    {
        data = httpClient.getString();
        data.trim();
    }
    else
    {
        Serial.printf("Error in get data!, response-code = %d\n", responseCode);
        sendLog("Error in get data!, response-code = " + String(responseCode));
        data = httpClient.getString();
    }
    httpClient.end();

    String result = String(responseCode) + ":" + data;
    return result;
}

// ============================================================
// MARK ORDER AS DELIVERED
// POST /api/terminals/orders/{orderNumber}/delivered
// Called after bill is successfully printed.
// ============================================================
bool markOrderDelivered(String orderNumber)
{
    HTTPClient httpClient;
    String path = orderDeliveredUrl + orderNumber + "/delivered";

    httpClient.begin(path);
    httpClient.setTimeout(15000);
    httpClient.addHeader("Content-Type", "application/json");
    httpClient.addHeader("X-API-KEY", apiKey);

    int responseCode = httpClient.POST("");

    bool success = (responseCode >= 200 && responseCode < 300);
    if (success)
    {
        Serial.println("Order marked as delivered.");
    }
    else
    {
        Serial.printf("Failed to mark order delivered. HTTP %d\n", responseCode);
        sendLog("Failed to mark delivered: " + orderNumber + " HTTP " + String(responseCode));
    }
    httpClient.end();
    return success;
}

// ============================================================
// VALIDATE API KEY
// GET /api/terminals/validate
// Checks if the stored API key is still valid on the backend.
// ============================================================
bool validateApiKey()
{
    HTTPClient httpClient;

    httpClient.begin(validateUrl);
    httpClient.setTimeout(10000);
    httpClient.addHeader("Content-Type", "application/json");
    httpClient.addHeader("X-API-KEY", apiKey);

    int responseCode = httpClient.GET();
    bool isValid = false;

    if (responseCode == 200)
    {
        String data = httpClient.getString();
        JsonDocument doc;
        DeserializationError error = deserializeJson(doc, data);
        if (!error)
        {
            String status = doc["status"].as<String>();
            isValid = (status == "VALID");
            if (isValid)
            {
                Serial.println("API Key validated successfully.");
                String termName = doc["name"].as<String>();
                if (!termName.isEmpty() && termName != "null")
                {
                    Serial.println("Terminal: " + termName);
                }
            }
        }
    }
    else
    {
        Serial.printf("API Key validation failed. HTTP %d\n", responseCode);
    }

    httpClient.end();
    return isValid;
}

// ============================================================
// OTP-BASED PAIRING
// Replaces the old Positeasy JWT token polling.
//
// Flow:
// 1. Generate 6-digit OTP and display on screen
// 2. POST {otp, deviceId} to /api/terminals/pair
// 3. Poll every 3 seconds until backend returns "PAIRED"
// 4. Extract apiKey from response and save to NVS flash
// 5. After 5 minutes, regenerate OTP and repeat
// ============================================================
void setupPairing()
{
    HTTPClient httpClient;
    Serial.println("Starting OTP-based pairing...");

    const unsigned long OTP_INTERVAL = 5 * 60 * 1000UL;     // 5 minutes per OTP
    const unsigned long API_CHECK_INTERVAL = 3000UL;          // Poll every 3 seconds

    String deviceId = getDeviceId();

    while (apiKey.isEmpty())
    {
        currentOtp = generateUniqueOTP(oldOtp);
        Serial.print("Generated OTP: ");
        Serial.println(currentOtp);
        displayStatus("OTP: " + currentOtp + "\nEnter on Admin Panel", 300);

        unsigned long otpStartTime = millis();
        unsigned long lastApiCheck = 0;

        while (millis() - otpStartTime < OTP_INTERVAL)
        {
            if (millis() - lastApiCheck >= API_CHECK_INTERVAL)
            {
                lastApiCheck = millis();

                // Build request body
                JsonDocument requestDoc;
                requestDoc["otp"] = currentOtp;
                requestDoc["deviceId"] = deviceId;

                String body;
                serializeJson(requestDoc, body);

                httpClient.begin(pairUrl);
                httpClient.setTimeout(15000);
                httpClient.addHeader("Content-Type", "application/json");

                int responseCode = httpClient.POST(body);
                if (responseCode == 200)
                {
                    String data = httpClient.getString();
                    data.trim();
                    Serial.printf("Pair response: %s\n", data.c_str());

                    JsonDocument doc;
                    DeserializationError error = deserializeJson(doc, data);
                    if (!error)
                    {
                        String status = doc["status"].as<String>();

                        if (status == "PAIRED")
                        {
                            apiKey = doc["apiKey"].as<String>();
                            Serial.print("API Key received: ");
                            Serial.println(apiKey);
                            httpClient.end();
                            saveApiKey(apiKey);
                            displayStatus("Device Paired!\nRestarting...", 1000);
                            delay(1000);
                            ESP.restart();
                            return;
                        }
                        else if (status == "WAITING")
                        {
                            // Admin hasn't linked yet — keep polling
                            Serial.println("Waiting for admin to link device...");
                        }
                        else
                        {
                            Serial.println("Unexpected pair status: " + status);
                        }
                    }
                    else
                    {
                        Serial.print("JSON parse error: ");
                        Serial.println(error.c_str());
                    }
                }
                else
                {
                    Serial.printf("Pair HTTP error: %d\n", responseCode);
                    if (responseCode == 400)
                    {
                        String errorBody = httpClient.getString();
                        Serial.println("Error body: " + errorBody);
                    }
                }
                httpClient.end();
            }
        }

        Serial.println("5 minutes passed. Generating new OTP...");
        displayStatus("Generating new OTP...", 300);
    }

    Serial.println("Pairing completed. Proceeding to main program.");
}

// ============================================================
// DEVICE LOGGING
// POST /api/device-logs
// Sends runtime logs to the Spring Boot backend.
// No Supabase headers — just plain JSON POST.
// ============================================================
void sendLog(String message)
{
    HTTPClient httpClient;
    JsonDocument doc;
    doc["device_id"] = getDeviceId();
    doc["message"] = message;

    String body;
    serializeJson(doc, body);

    httpClient.begin(logUrl);
    httpClient.setTimeout(10000);
    httpClient.addHeader("Content-Type", "application/json");

    int responseCode = httpClient.POST(body);

    if (responseCode >= 200 && responseCode < 300)
    {
        Serial.println("Successfully sent log.");
    }
    else
    {
        Serial.printf("Error in send log! Response code = %d\n", responseCode);
    }

    httpClient.end();
}
