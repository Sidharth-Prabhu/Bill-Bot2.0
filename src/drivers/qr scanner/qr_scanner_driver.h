#ifndef Qr_Scanner_H
#define Qr_Scanner_H

#include <Arduino.h>
#include <utils/constants.h>
#include <HardwareSerial.h>

void setupQrScanner();
String scanOrderId();
bool isScannerAvailable();
void clearScannerBuffer();

#endif