#include <Adafruit_MAX31856.h>
#include <SPI.h>

#define MAX_CS 15

Adafruit_MAX31856 maxthermo(MAX_CS);

void setup() {

  Serial.begin(115200);
  delay(1000);

  Serial.println("MAX31856 test");

  if (!maxthermo.begin()) {
    Serial.println("Khong tim thay MAX31856!");
    while (1);
  }

  maxthermo.setThermocoupleType(MAX31856_TCTYPE_K);
}

void loop() {

  float temp = maxthermo.readThermocoupleTemperature();
  uint8_t fault = maxthermo.readFault();

  Serial.print("Temp: ");
  Serial.print(temp);

  Serial.print(" | Fault: ");
  Serial.println(fault);

  delay(1000);
}