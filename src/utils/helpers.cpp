#include "helpers.h"

// Grouped orders: key = stallId, value = list of items for that stall
std::map<int, std::vector<OrderItem>> groupedOrders;

// ============================================================
// ORDER GROUPING
// Groups order items by stallId for separate counter prints.
// The Spring Boot backend provides items with stallId and
// stallName directly — no separate counter lookup needed.
// ============================================================

void groupOrders(JsonArray orders)
{
    groupedOrders.clear();
    Serial.println("Grouping Orders!");

    for (JsonObject order : orders)
    {
        OrderItem item;
        item.name = order["productName"].as<String>();
        item.stallId = order["stallId"].as<int>();
        item.productId = order["productId"].as<long>();
        item.stallName = order["stallName"].as<String>();
        // Price is already in rupees from Spring Boot — no /100 conversion needed
        item.price = order["price"].as<double>();
        item.quantity = order["quantity"].as<int>();

        groupedOrders[item.stallId].push_back(item);
    }
}

// ============================================================
// PRINT EACH ITEM
// ============================================================

void printEachItem(OrderItem item, int &quantityCount, double &quantityTotal, int &itemCount)
{
    String name = item.name;
    name.toUpperCase();
    double price = item.price;
    int quantity = item.quantity;
    double total = price * quantity;
    printItem(name, quantity, price, total);

    quantityCount += quantity;
    quantityTotal += total;
    itemCount++;

    Serial.printf("Name: %s | Price: %.2f INR | Qty: %d | Total: %.2f INR\n",
                  name.c_str(), price, quantity, total);
}

// ============================================================
// PRINT GROUPED ORDERS
// Prints one receipt per stall/counter.
// After all are printed, marks the order as delivered.
// ============================================================

bool printGroupedOrders(String orderNumber, String date, String time, String billNo, String userName)
{
    Serial.println("Printing Grouped Orders.");

    if (noPaper())
    {
        Serial.println("Paper Out before starting printGroupedOrders");
        return false;
    }

    for (auto &entry : groupedOrders)
    {
        double quantityTotal = 0;
        int quantityCount = 0;
        int itemCount = 0;
        int stallId = entry.first;

        // Get stall name from the first item in this group
        String stallName = "Counter";
        if (!entry.second.empty())
        {
            stallName = entry.second[0].stallName;
            if (stallName.isEmpty() || stallName == "null")
            {
                stallName = "Counter " + String(stallId);
            }
        }

        Serial.println("Stall Name: " + stallName);
        if (entry.second.empty())
        {
            continue;
        }

        printHeader(date, time, billNo, stallName, userName);

        for (auto &item : entry.second)
        {
            printEachItem(item, quantityCount, quantityTotal, itemCount);
        }

        printFooter(quantityTotal, itemCount, quantityCount);

        if (noPaper())
        {
            sendLog("Paper Out | Order - " + orderNumber + " | Stall - " + String(stallId));
            return false;
        }
        Serial.printf("itemCount: %d\ntotalQuantity: %d\ngrandTotal: %.2f\n",
                      itemCount, quantityCount, quantityTotal);
    }

    // Mark order as delivered on the backend after successful print
    markOrderDelivered(orderNumber);
    return true;
}

// ============================================================
// OTP GENERATION
// ============================================================

String generateOTP()
{
    uint32_t r = esp_random();
    unsigned long otp = r % 1000000UL;
    char buf[7];
    snprintf(buf, sizeof(buf), "%06lu", otp);
    return String(buf);
}

String generateUniqueOTP(String oldOtp)
{
    String newOtp;
    do
    {
        newOtp = generateOTP();
    } while (newOtp == oldOtp);
    oldOtp = newOtp;
    return newOtp;
}

// ============================================================
// TIMESTAMP PARSING
// ============================================================

String getTimeFromISO(String isoTimestamp)
{
    int tIndex = isoTimestamp.indexOf('T');
    if (tIndex != -1 && isoTimestamp.length() >= tIndex + 6)
    {
        return isoTimestamp.substring(tIndex + 1, tIndex + 6);
    }
    return "";
}

String getDateFromISO(String isoTimestamp)
{
    int tIndex = isoTimestamp.indexOf('T');
    if (tIndex != -1)
    {
        return isoTimestamp.substring(0, tIndex);
    }
    return "";
}

// ============================================================
// TIMING
// ============================================================

unsigned long calculateTimeTaken(unsigned long startTime, unsigned long endTime)
{
    unsigned long resultTime = endTime - startTime;
    resultTime = resultTime / 1000;
    return resultTime;
}

// ============================================================
// API KEY MANAGEMENT
// Replaces old token checking. On boot, checks if an API key
// is stored. If not, enters OTP-based pairing mode.
// If stored, validates it against the backend.
// ============================================================

void checkApiKey()
{
    if (apiKey.isEmpty())
    {
        Serial.println("No API key found in storage. Starting pairing...");
        setupPairing();
    }
    else
    {
        Serial.print("Loaded stored API key: ");
        Serial.println(apiKey);

        // Validate the key is still recognized by the backend
        if (!validateApiKey())
        {
            Serial.println("Stored API key is invalid. Re-pairing...");
            sendLog("API Key invalid. Re-pairing required.");
            displayStatus("API Key Invalid.\nRe-pairing...", 500);
            clearApiKey();
            apiKey = "";
            setupPairing();
        }
    }
}

void requestNewPairing()
{
    apiKey = "";
    clearApiKey();
    displayStatus("API Key Revoked.\nRe-pairing...", 300);
    setupPairing();
    delay(1000);
    ESP.restart();
}

// ============================================================
// DEVICE IDENTIFICATION
// Uses ESP32 chip MAC address as unique device ID.
// ============================================================

String getDeviceId()
{
    uint64_t chipId = ESP.getEfuseMac();
    char id[17];
    snprintf(id, sizeof(id), "%012llX", chipId);
    String deviceId = String(id);
    Serial.println("Esp 32 - " + deviceId);
    return String("Esp 32 - " + deviceId);
}

// ============================================================
// ERROR HANDLERS
// Adapted for Spring Boot response codes.
// ============================================================

void handleFailedResponse(int responseCode, String data)
{
    if (responseCode < 0)
    {
        sendLog("Negative response code - " + String(responseCode));
        displayStatus("WiFi has no internet.\nTry again.", 500);
        return;
    }

    if (responseCode == 401)
    {
        // API key is invalid or revoked
        sendLog("API Key Invalid/Revoked: " + String(responseCode));
        requestNewPairing();
        return;
    }

    if (responseCode == 400)
    {
        // Order already completed/fulfilled
        JsonDocument doc;
        DeserializationError error = deserializeJson(doc, data);
        if (!error)
        {
            String message = doc["message"].as<String>();
            if (message.indexOf("already") > -1 || message.indexOf("fulfilled") > -1 || message.indexOf("COMPLETED") > -1)
            {
                displayStatus("Bill Already Printed!", 500);
                return;
            }
        }
        displayStatus("Invalid Request.\nTry again.", 500);
        return;
    }

    if (responseCode == 404)
    {
        displayStatus("Order Not Found!", 500);
        return;
    }

    if (responseCode == 410)
    {
        displayStatus("Order Expired!", 500);
        return;
    }

    if (!(responseCode >= 200 && responseCode < 300))
    {
        Serial.print("Response Code: ");
        Serial.println(responseCode);
        Serial.print("Fetched Data: ");
        Serial.println(data);
        String code = String(responseCode);
        sendLog("Something went wrong: " + code);
        displayStatus("Something went wrong.\nTry again. " + code, 300);
        return;
    }
}

void handleJsonError(DeserializationError error, String data)
{
    sendLog("Order not found! JSON Error: " + String(error.c_str()));
    displayStatus("Order not found!", 500);
    Serial.print("Order not found! JSON Error: ");
    Serial.println(error.c_str());
    Serial.println("Fetched Data: " + data);
    return;
}

void handleEmptyBillNo(String billNo, int responseCode)
{
    String code = String(responseCode);
    sendLog("Bill No Empty: " + code);
    displayStatus("Order not found!", 300);
    return;
}
