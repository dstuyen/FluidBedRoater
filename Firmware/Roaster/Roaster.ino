#include <SPI.h>
#include <Adafruit_MAX31856.h>

//==================================================
// PIN DEFINITIONS
//==================================================

// MAX31856

#define BT_CS 4
#define ET_CS 15

// LED onboard

#define LED_PIN 2

// SSR

#define SSR_PIN 25

// HP Fan

#define FAN_PIN 26

//==================================================
// MAX31856
//==================================================

Adafruit_MAX31856 BT(BT_CS);
Adafruit_MAX31856 ET(ET_CS);

//==================================================
// VARIABLES
//==================================================

float bt = 0;
float et = 0;

//==================================================
// TEMPERATURE OFFSETS
//==================================================

const float ET_OFFSET = 0.0;
const float BT_OFFSET = -41.0;

//==================================================
// ARTISAN VARIABLES
//==================================================

// Heat Slider (0 = Heater OFF)

int mHeatTarget = 0;

// Fan Slider

int mFan = 1;

//==================================================
// HEATER
//==================================================

bool heaterState = false;

//==================================================

double readTemp(Adafruit_MAX31856 &sensor)
{
  double t = sensor.readThermocoupleTemperature();

  if (isnan(t))
    return 0;

  return t;
}

//==================================================

void Command_READ()
{
  // Ambient, ET, BT, ch3, ch4

  Serial.print("0.00,");
  Serial.print(et,1);
  Serial.print(",");
  Serial.print(bt,1);
  Serial.println(",0.00,0.00");
}

//==================================================

void HeaterLogic()
{
  // Heater OFF nếu Heat Slider = 0

  if (mHeatTarget <= 0)
  {
    heaterState = false;
    return;
  }

  // Sensor lỗi

  if (et <= 0)
  {
    heaterState = false;
    return;
  }

  // Hysteresis ±1°C

  if (!heaterState)
  {
    if (et < (mHeatTarget - 1))
      heaterState = true;
  }
  else
  {
    if (et >= (mHeatTarget + 1))
      heaterState = false;
  }
}

//==================================================

void FanLogic()
{
  mFan = constrain(mFan,1,100);

  int pwmValue = map(mFan,1,100,0,255);

  ledcWrite(FAN_PIN,pwmValue);
}

//==================================================

void handleArtisan()
{
  if(Serial.available()<=0)
    return;

  String msg=Serial.readStringUntil('\n');

  msg.trim();

  //---------------- READ

  if(msg=="READ")
  {
    Command_READ();
  }

  //---------------- CHAN

  else if(msg.startsWith("CHAN"))
  {
    return;
  }

  //---------------- UNITS

  else if(msg.startsWith("UNITS"))
  {
    return;
  }

  //---------------- HEAT

  else if(msg.startsWith("HEAT;"))
  {
    String value=msg.substring(5);

    mHeatTarget=value.toInt();

    if(mHeatTarget<0)
      mHeatTarget=0;
  }

  //---------------- FAN

  else if(msg.startsWith("FAN;"))
  {
    String value=msg.substring(4);

    mFan=value.toInt();
  }
}

//==================================================

void setup()
{
  Serial.begin(115200);

  // LED onboard

  pinMode(LED_PIN,OUTPUT);
  digitalWrite(LED_PIN,LOW);

  // SSR

  pinMode(SSR_PIN,OUTPUT);
  digitalWrite(SSR_PIN,LOW);

  heaterState=false;

  // HP Fan

  pinMode(FAN_PIN,OUTPUT);
  ledcAttach(FAN_PIN,100,8);

  // MAX31856

  delay(1000);

  BT.begin();
  ET.begin();

  BT.setThermocoupleType(MAX31856_TCTYPE_K);
  ET.setThermocoupleType(MAX31856_TCTYPE_K);
}

//==================================================

void loop()
{
  static unsigned long t=0;

  if(millis()-t>500)
  {
    t=millis();

    bt = readTemp(BT) + BT_OFFSET;
    et = readTemp(ET) + ET_OFFSET;
  }

  // Artisan

  handleArtisan();

  // Heater

  HeaterLogic();

  // Fan

  FanLogic();

  // Outputs

  digitalWrite(LED_PIN,heaterState);
  digitalWrite(SSR_PIN,heaterState);
}
