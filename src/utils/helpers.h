#ifndef Helpers_H
#define Helpers_H

#include <Arduino.h>
#include "esp_system.h"
#include <ArduinoJson.h>
#include <drivers/printers/printer_driver.h>
#include <data/local_data/local_storage.h>
#include <data/database/database.h>
#include <utils/dynamics.h>
#include <map>
#include <vector>

// Order item structure — matches Spring Boot backend response
struct OrderItem
{
    String name;         // productName from backend
    int stallId;         // stallId (replaces old counterId)
    long productId;      // product database ID
    String stallName;    // stallName (replaces old counterName)
    int quantity;
    double price;        // price in rupees (no /100 conversion needed)
};

// OTP generation
String generateOTP();
String generateUniqueOTP(String oldOtp);

// Timestamp parsing
String getTimeFromISO(String isoTimestamp);
String getDateFromISO(String isoTimestamp);

// Timing
unsigned long calculateTimeTaken(unsigned long startTime, unsigned long endTime);

// API key checking / re-pairing
void checkApiKey();
void requestNewPairing();

// Device identification
String getDeviceId();

// Error handling
void handleFailedResponse(int responseCode, String data);
void handleJsonError(DeserializationError error, String data);
void handleEmptyBillNo(String billNo, int responseCode);

// Order grouping (group items by stall for separate counter prints)
extern std::map<int, std::vector<OrderItem>> groupedOrders;
void groupOrders(JsonArray orders);
bool printGroupedOrders(String orderNumber, String date, String time, String billNo, String userName = "");

#endif