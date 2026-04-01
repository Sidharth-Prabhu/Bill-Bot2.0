#include "helpers.h"

std::map<String, std::vector<OrderItem>> groupedOrders;
std::vector<Counter> counterList;

String getCounterName(String counterId)
{
    for (auto counter : counterList)
    {
        if (counterId == counter.id)
        {
            return counter.name;
        }
    }
    return "NULL";
}

void fetchAndStoreCounters()
{
    String counterData = getCounters();
    JsonDocument doc;
    deserializeJson(doc, counterData);

    JsonArray counters = doc["data"];

    for (auto counterData : counters)
    {
        Counter counter;
        counter.id = (const char *)counterData["counterId"];
        counter.name = (const char *)counterData["name"];

        counterList.push_back(counter);
    }
}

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

void groupOrders(JsonArray orders)
{
    groupedOrders.clear();
    Serial.println("Grouping Orders!");

    for (JsonObject order : orders)
    {
        OrderItem item;
        item.name = (const char *)order["productInfo"]["name"];
        item.counterId = (const char *)order["counterId"];
        item.productId = (const char *)order["productId"];
        item.orderStatus = (const char *)order["orderStatus"];
        item.price = order["price"];
        item.price = item.price / 100.0;
        item.quantity = order["quantity"];
        item.counterName = getCounterName(item.counterId);

        // TODO
        if (item.orderStatus == "OPEN")
        {
            groupedOrders[item.counterId].push_back(item);
        }
    }
}

void printGroupedOrders(String paymentId, String date, String time, String billNo, String storeId)
{
    Serial.println("Printing Grouped Orders.");

    for (auto &entry : groupedOrders)
    {
        double quantityTotal = 0;
        int quantityCount = 0;
        int itemCount = 0;
        String counterId = entry.first;
        String counterName = getCounterName(counterId);

        Serial.println("Counter Name: " + counterName);
        if (entry.second.empty())
        {
            continue;
        }

        printHeader(date, time, billNo, counterName);

        for (auto &item : entry.second)
        {
            printEachItem(item, quantityCount, quantityTotal, itemCount);
        }

        printFooter(quantityTotal, itemCount, quantityCount);

        if (noPaper())
        {
            sendLog("Paper Out | Payment ID - " + paymentId + " | Counter -" + counterId);
            return;
        }
        Serial.printf("itemCount: %d\ntotalQuantity: %d\ngrandTotal: %.2f\n",
                      itemCount, quantityCount, quantityTotal);
    }
}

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

unsigned long calculateTimeTaken(unsigned long startTime, unsigned long endTime)
{
    unsigned long resultTime = endTime - startTime;
    resultTime = resultTime / 1000;
    return resultTime;
}

void checkToken()
{
    if (token.isEmpty())
    {
        Serial.println("No token found in storage. Requesting new one...");
        setupToken();
    }
    else
    {
        Serial.print("Loaded stored token: ");
        Serial.println(token);
    }
}

void setNewToken()
{
    token = "";
    // Serial.println("Token Expired. Requesting new one...");
    displayStatus("Token Expired.\nRequesting new one.", 300);
    setupToken();
    delay(1000);
    ESP.restart();
}

bool isInvalidId(String readedId)
{
    int indexCount = 0;

    for (char c : readedId)
    {
        if (c == '$')
        {
            indexCount++;
        }
    }

    if (indexCount != 2)
    {
        displayStatus("Invalid ID, Try again!", 300);
        return true;
    }
    
    
    int startIndex = readedId.indexOf('$');
    int endIndex = readedId.lastIndexOf('$');

    if (startIndex == -1 || endIndex == -1 || endIndex <= startIndex)
    {
        displayStatus("Invalid ID, Try again!", 300);
        return true;
    }
    
    return false;
}

String getDeviceId()
{
    uint64_t chipId = ESP.getEfuseMac();
    char id[17];
    snprintf(id, sizeof(id), "%012llX", chipId);
    String deviceId = String(id);
    Serial.println("Esp 32 - " + deviceId);
    return String("Esp 32 - " + deviceId);
}

void checkTestPrint(String readedId)
{
    if (readedId == "TEST-PRINT")
    {
        displayStatus("Printing Demo Bill.", 100);
        printDemoTest();
        return;
    }
}

void handleFailedResponse(int responseCode, String data)
{
    if (responseCode < 0)
    {
        // Serial.println("Failed to fetch data.Server busy or Wi-Fidown.Try again later.");
        sendLog("Negative response code - " + String(responseCode));
        displayStatus("WiFi has no internet.\nTry again.", 500);
        return;
    }

    if (responseCode == 401)
    {
        sendLog("Token Expired: " + String(responseCode));
        setNewToken();
        return;
    }

    if (!(responseCode >= 200 && responseCode < 300))
    {
        Serial.print("Response Code: ");
        Serial.println(responseCode);
        Serial.print("Fetched Data: ");
        Serial.println(data);
        String code = String(responseCode);

        if (responseCode == 400)
        {
            JsonDocument doc;
            DeserializationError error = deserializeJson(doc, data);

            String errorCode = doc["code"];
            String errorMessage = doc["message"];
            bool isOtherDeviceProcessing = errorMessage.indexOf("Multiple actions") > -1;
            bool isBillAlreadyPrinted = errorMessage.indexOf("Order already served") > -1;

            if (errorCode == "ERR_PBEE_0017" or isBillAlreadyPrinted)
            {
                displayStatus("Your bill is Already Printed.", 500);
                return;
            }

            if (errorCode == "ERR_PBEE_0016" || isOtherDeviceProcessing)
            {
                displayStatus("Other Device processing\n your order.", 500);
                return;
            }
        }

        sendLog("Something went wrong: " + code);
        displayStatus("Something went wrong.\nTry again." + code, 300);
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
