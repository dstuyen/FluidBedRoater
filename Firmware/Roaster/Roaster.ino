#include <Adafruit_MAX31856.h>
#include <SPI.h>

// ET
#define ET_CS 15

// BT
#define BT_CS 4

Adafruit_MAX31856 ET(ET_CS);
Adafruit_MAX31856 BT(BT_CS);

void setup() {

  Serial.begin(115200);
  delay(1000);

  Serial.println("Dual MAX31856 Test");

  if (!ET.begin()) {
    Serial.println("Khong tim thay ET MAX31856");
    while (1);
  }

  if (!BT.begin()) {
    Serial.println("Khong tim thay BT MAX31856");
    while (1);
  }

  ET.setThermocoupleType(MAX31856_TCTYPE_K);
  BT.setThermocoupleType(MAX31856_TCTYPE_K);
}

void loop() {

  float et = ET.readThermocoupleTemperature();
  float bt = BT.readThermocoupleTemperature();

  uint8_t etFault = ET.readFault();
  uint8_t btFault = BT.readFault();

  Serial.print("ET: ");
  Serial.print(et, 1);
  Serial.print(" C");

  Serial.print(" | BT: ");
  Serial.print(bt, 1);
  Serial.print(" C");

  Serial.print(" | ET Fault: ");
  Serial.print(etFault);

  Serial.print(" | BT Fault: ");
  Serial.println(btFault);

  delay(1000);
}