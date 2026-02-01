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

struct OrderItem
{
    String name;
    String counterId;
    String productId;
    String orderStatus;
    String counterName;
    int quantity;
    double price;
};

struct Counter
{
    String name;
    String id;
};

extern std::map<String, std::vector<OrderItem>> groupedOrders;
extern std::vector<String> printedProductIds;
extern std::vector<Counter> counterList;

String generateOTP();
String generateUniqueOTP(String oldOtp);
String getTimeFromISO(String isoTimestamp);
String getDateFromISO(String isoTimestamp);
unsigned long calculateTimeTaken(unsigned long startTime, unsigned long endTime);
void checkToken();
void setNewToken();
bool isInvalidId(int startIndex, int endIndex);
String getDeviceId();
void checkTestPrint(String readedId);
void handleFailedResponse(int responseCode,String data);
void handleJsonError(DeserializationError error,String data);
void handleEmptyBillNo(String billNo,int responseCode);
void fetchAndStoreCounters();
void syncTime();


void groupOrders(JsonArray orders);
void printGroupedOrders(String paymentId, String date, String time, String billNo,String storeId);

#endif