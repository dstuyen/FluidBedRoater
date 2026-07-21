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
const float BT_OFFSET = -0.0;

//==================================================
// ARTISAN VARIABLES
//==================================================

// Heat Slider (0 = Heater OFF)

int mHeatTarget = 0;

// Fan Slider

int mFan = 1;


//==================================================
// ROAST STATE
//==================================================

enum RoastState
{
  IDLE,
  READY,
  PREHEAT,
  ROAST,
  COOLING
};

RoastState roastState = READY;

//==================================================
// HEATER
//==================================================

bool heaterRequest = false;
bool heaterOutput = false;

bool etFault=false;
bool btFault=false;

//==================================================

double readTemp(Adafruit_MAX31856 &sensor)
{
  double t = sensor.readThermocoupleTemperature();

  if (isnan(t))
    return 0;

  return t;
}

//==================================================



//==================================================

const char* stateName()
{
  switch(roastState)
  {
    case IDLE: return "IDLE";
    case READY: return "READY";
    case PREHEAT: return "PREHEAT";
    case ROAST: return "ROAST";
    case COOLING: return "COOLING";
  }
  return "?";
}

void setState(RoastState s)
{
  if(roastState!=s)
  {
    roastState=s;
    Serial.print("STATE=");
    Serial.println(stateName());
  }
}

void readMAX31856()
{
  static unsigned long lastRead = 0;

  if (millis() - lastRead < 500)
    return;

  lastRead = millis();

  bt = readTemp(BT) + BT_OFFSET;
  et = readTemp(ET) + ET_OFFSET;
}

//==================================================

void processSerial()
{
  // Reserved for future debug commands
}

//==================================================

void applyHeaterOutput()
{
  heaterOutput = heaterRequest;
  digitalWrite(LED_PIN, heaterOutput);
  digitalWrite(SSR_PIN, heaterOutput);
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


void stateControl()
{
  if(roastState==READY && mHeatTarget>0)
  {
    setState(PREHEAT);
  }
}

void heaterControl()
{
  if(roastState==IDLE || roastState==COOLING)
  {
    heaterRequest=false;
    return;
  }

  if(etFault || btFault)
  {
    heaterRequest=false;
    return;
  }

  // Heater OFF nếu Heat Slider = 0

  if (mHeatTarget <= 0)
  {
    heaterRequest = false;
    return;
  }

  // Sensor lỗi

  if (et <= 0)
  {
    heaterRequest = false;
    return;
  }

  // Hysteresis ±1°C

  if (!heaterRequest)
  {
    if (et < (mHeatTarget - 1))
      heaterRequest = true;
  }
  else
  {
    if (et >= (mHeatTarget + 1))
      heaterRequest = false;
  }
}


//==================================================

void checkFaults()
{
  uint8_t f;

  etFault = false;
  f = ET.readFault();
  if(f)
  {
    etFault = true;
    Serial.print("ET Fault: ");
    if(f & MAX31856_FAULT_CJRANGE) Serial.print("CJ_RANGE ");
    if(f & MAX31856_FAULT_TCRANGE) Serial.print("TC_RANGE ");
    if(f & MAX31856_FAULT_CJHIGH)  Serial.print("CJ_HIGH ");
    if(f & MAX31856_FAULT_CJLOW)   Serial.print("CJ_LOW ");
    if(f & MAX31856_FAULT_TCHIGH)  Serial.print("TC_HIGH ");
    if(f & MAX31856_FAULT_TCLOW)   Serial.print("TC_LOW ");
    if(f & MAX31856_FAULT_OVUV)    Serial.print("OVUV ");
    if(f & MAX31856_FAULT_OPEN)    Serial.print("OPEN ");
    Serial.println();
  }

  btFault = false;
  f = BT.readFault();
  if(f)
  {
    btFault = true;
    Serial.print("BT Fault: ");
    if(f & MAX31856_FAULT_CJRANGE) Serial.print("CJ_RANGE ");
    if(f & MAX31856_FAULT_TCRANGE) Serial.print("TC_RANGE ");
    if(f & MAX31856_FAULT_CJHIGH)  Serial.print("CJ_HIGH ");
    if(f & MAX31856_FAULT_CJLOW)   Serial.print("CJ_LOW ");
    if(f & MAX31856_FAULT_TCHIGH)  Serial.print("TC_HIGH ");
    if(f & MAX31856_FAULT_TCLOW)   Serial.print("TC_LOW ");
    if(f & MAX31856_FAULT_OVUV)    Serial.print("OVUV ");
    if(f & MAX31856_FAULT_OPEN)    Serial.print("OPEN ");
    Serial.println();
  }
}

//==================================================

void fanControl()
{
  mFan = constrain(mFan,1,100);

  int pwmValue = map(mFan,1,100,0,255);

  ledcWrite(FAN_PIN,pwmValue);
}

//==================================================

void processArtisan()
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

  //---------------- ROAST EVENTS

  else if(msg=="ON")
  {
    setState(READY);
  }
  else if(msg=="OFF")
  {
    setState(IDLE);
    mHeatTarget=0;
  }
  else if(msg=="CHARGE")
  {
    setState(ROAST);
  }
  else if(msg=="DROP")
  {
    setState(COOLING);
    mHeatTarget=0;
  }
  else if(msg=="COOL END")
  {
    setState(READY);
  }
  else if(msg=="RESET")
  {
    setState(READY);
    mHeatTarget=0;
    mFan=1;
  }

  //---------------- HEAT

  else if(msg.startsWith("HEAT;"))
  {
    String value=msg.substring(5);

    mHeatTarget=value.toInt();

    if(mHeatTarget<0)
      mHeatTarget=0;

    if(roastState==READY && mHeatTarget>0)
      setState(PREHEAT);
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

  heaterRequest=false;

  // HP Fan

  pinMode(FAN_PIN,OUTPUT);
  ledcAttach(FAN_PIN,100,8);

  // MAX31856

  delay(1000);

  BT.begin();
  ET.begin();

  BT.setThermocoupleType(MAX31856_TCTYPE_K);
  ET.setThermocoupleType(MAX31856_TCTYPE_K);

  BT.setNoiseFilter(MAX31856_NOISE_FILTER_50HZ);
  ET.setNoiseFilter(MAX31856_NOISE_FILTER_50HZ);

  BT.setConversionMode(MAX31856_CONTINUOUS);
  ET.setConversionMode(MAX31856_CONTINUOUS);
}

//==================================================

void loop()
{
  readMAX31856();

  processSerial();

  processArtisan();

  stateControl();

  heaterControl();

  fanControl();

  applyHeaterOutput();
}

