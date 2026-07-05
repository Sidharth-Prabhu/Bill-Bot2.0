#ifndef Printer_Driver_H
#define Printer_Driver_H

#include <Arduino.h>
#include <HardwareSerial.h>
#include <utils/constants.h>

void setupPrinter();
void printLogo();

void printHeader(String date, String time, String billNo, String counterName, String userName = "");

void printItem(String name, int quantity, double price, double total);

void printFooter(double grandTotal, int itemCount, int quantityCount);

bool noPaper();

void printDemoTest();

#endif