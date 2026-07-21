#include <SPI.h>
#include <Adafruit_MAX31856.h>

//================= MAX31856 =================

#define BT_CS 4
#define ET_CS 15

Adafruit_MAX31856 BT(BT_CS);
Adafruit_MAX31856 ET(ET_CS);

float bt = 0;
float et = 0;

bool unit_F = false;

//============================================

double readTemp(Adafruit_MAX31856 &sensor)
{
  double t = sensor.readThermocoupleTemperature();

  if (isnan(t))
    return 0;

  return t;
}

//============================================

void Command_READ()
{
  // Channel0, Channel1, Channel2, Channel3, Channel4

  Serial.print("0.00,");

  // ET
  Serial.print(et, 1);

  Serial.print(",");

  // BT
  Serial.print(bt, 1);

  Serial.println(",0.00,0.00");
}

//============================================

void handleSerialCommand()
{
  if (Serial.available() <= 0)
    return;

  String msg = Serial.readStringUntil('\n');

  msg.trim();

  //--------------------- CHAN

  if (msg.indexOf("CHAN;") == 0)
  {
    Serial.print("#OK");
  }

  //--------------------- UNITS

  else if (msg.indexOf("UNITS;") == 0)
  {
    if (msg.substring(6, 7) == "F")
    {
      unit_F = true;
      Serial.println("#OK Farenheit");
    }
    else
    {
      unit_F = false;
      Serial.println("#OK Celsius");
    }
  }

  //--------------------- READ

  else if (msg.indexOf("READ") == 0)
  {
    Command_READ();
  }

  //--------------------- CÁI GÌ KHÁC READ/CHAN/UNITS

  else
  {
    // Nháy LED khi xuất hiện command mới

    digitalWrite(2, HIGH);

    delay(100);

    digitalWrite(2, LOW);
  }
}

//============================================

void setup()
{
  Serial.begin(115200);

  pinMode(2, OUTPUT);
  digitalWrite(2, LOW);

  delay(1000);

  BT.begin();
  ET.begin();

  BT.setThermocoupleType(MAX31856_TCTYPE_K);
  ET.setThermocoupleType(MAX31856_TCTYPE_K);
}

//============================================

void loop()
{
  static unsigned long t = 0;

  if (millis() - t > 500)
  {
    t = millis();

    bt = readTemp(BT);

    et = readTemp(ET);
  }

  handleSerialCommand();
}