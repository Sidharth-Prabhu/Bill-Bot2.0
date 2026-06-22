#include "qr_scanner_driver.h"

HardwareSerial scanner(1);

void setupQrScanner()
{
    scanner.begin(115200, SERIAL_8N1, 16, 17);
}

String scanOrderId()
{
    String orderId = scanner.readStringUntil('\n');
    return orderId;
}

bool isScannerAvailable()
{
    return scanner.available() > 0;
}

void clearScannerBuffer()
{
    while (scanner.available() > 0)
    {
        scanner.read();
    }
}
