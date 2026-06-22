#include "bill_bot_system.h"

void setupSystem()
{
    Serial.begin(9600);
    Serial.println("Serial Initialized!");

    setupDisplay();
    setupQrScanner();
    setupPrinter();

    // TODO
    // currentVersion = "1.2.6";
    currentVersion = readFirmwareVersion();
    token = readToken();

    setupWifi();
    // checkFirmwareUpdate();
    sendLog("Firmware Version: " + currentVersion);

    checkToken();
    displayStatus("Loading...", 100);
    // fetchAndStoreCounters();

    Serial.println("System Started!");
}

void manageSystem()
{
    handleDisplay();

    if (!isWifiConnected())
    {
        displayStatus("WiFi Lost...", 300);
        openConfigPortal("Wi-Fi lost at runtime. Opening portal...", true);
    }

    if (noPaper())
    {
        displayStatus("Sorry,Paper not Available!", 100);
        return;
    }

    String readedId;
    displayStatus("Ready to Scan!", 100);

    // TODO
    if (isScannerAvailable())
    {
        // TODO
        readedId = scanOrderId();
        // readedId = Serial.readStringUntil('\n');

        if (readedId.isEmpty())
            return;

        displayStatus("Qr Scanned.\nPlease wait.", 100);
        unsigned long startTime = millis();

        readedId.trim();
        Serial.println(readedId);

        if (readedId == "TEST-PRINT")
        {
            displayStatus("Printing Demo Bill.", 100);
            printDemoTest();
            return;
        }
        
        if (isInvalidId(readedId))
            return;

        int startIndex = readedId.indexOf('$');
        int endIndex = readedId.lastIndexOf('$');

        String paymentId = readedId.substring(startIndex + 1, endIndex);
        Serial.print("Payment ID: ");
        Serial.println(paymentId);
        unsigned long fetchingStartTime = millis();

        displayStatus("Getting Order Details.\nPlease wait.", 100);

        String fetchedData;
        fetchedData = getData(paymentId);

        if (fetchedData.isEmpty())
        {
            Serial.println("Failed to fetch data.");
            sendLog("Fetched Data is Empty.");
            displayStatus("Server busy.Try again later.", 300);
            return;
        }

        int separatorIndex = fetchedData.indexOf(':');
        int responseCode = 0;
        String data = "";

        if (separatorIndex > 0)
        {
            responseCode = fetchedData.substring(0, separatorIndex).toInt();
            data = fetchedData.substring(separatorIndex + 1);
        }

        unsigned long fetchingEndTime = millis();
        unsigned long fetchingTimeTaken = calculateTimeTaken(fetchingStartTime, fetchingEndTime);

        Serial.print("Time Taken for Fetching Data: ");
        Serial.print(fetchingTimeTaken);
        Serial.println(" - seconds");

        if (responseCode >= 200 && responseCode < 300)
        {
            JsonDocument doc;
            DeserializationError error = deserializeJson(doc, data);

            if (error)
                handleJsonError(error, data);

            // Common Details
            String billNo = doc["data"]["orderId"].as<String>();
            String dateTz = doc["data"]["dateTz"].as<String>();
            String storeId = doc["data"]["storeId"].as<String>();
            String timeStr = getTimeFromISO(dateTz);
            String dateStr = getDateFromISO(dateTz);
            String status = doc["data"]["status"].as<String>();
            String paymentStatus = doc["data"]["paymentStatus"].as<String>();

            if (billNo.isEmpty())
                handleEmptyBillNo(billNo, responseCode);

            if (paymentStatus != "COMPLETED")
            {
                displayStatus("Payment Pending!", 500);
                return;
            }

            // TODO
            if (status == "COMPLETED")
            {
                displayStatus("Your Bill is Already Printed!", 500);
                return;
            }

            // TODO
            if (status == "OPEN")
            {
                displayStatus("Your Bill - " + billNo + " is Printing!", 100);

                JsonArray orderItems = doc["data"]["order"];

                groupOrders(orderItems);
                printGroupedOrders(paymentId, dateStr, timeStr, billNo, storeId);
                displayStatus("Thank You!\nYour Bill - " + billNo + " is Printed!", 100);

                unsigned long endTime = millis();
                unsigned long totalTimeTaken = calculateTimeTaken(startTime, endTime);
                Serial.print("Total Time taken: ");
                Serial.print(totalTimeTaken);
                Serial.println(" - seconds");
                return;
            }
        }
        else
        {
            handleFailedResponse(responseCode, data);
            return;
        }
    }
}
