const int fanPWM = 26;

// Bảng dữ liệu đo thực tế
const int fanPercent[] = {
  10,15,20,25,30,35,40,45,50,55,
  60,65,70,75,80,85,90,95,100
};

const float fanCurrent[] = {
  5.0,6.0,7.4,7.8,8.7,9.2,10.5,11.0,12.0,12.7,
  13.7,14.8,15.9,16.5,17.3,17.6,17.7,17.7,17.7
};

float estimateCurrent(int percent)
{
  if(percent <= 10) return 5.0;
  if(percent >= 100) return 17.7;

  for(int i=0; i<18; i++)
  {
    if(percent >= fanPercent[i] &&
       percent <= fanPercent[i+1])
    {
      float x1 = fanPercent[i];
      float x2 = fanPercent[i+1];

      float y1 = fanCurrent[i];
      float y2 = fanCurrent[i+1];

      return y1 + (percent - x1) * (y2 - y1) / (x2 - x1);
    }
  }

  return 0;
}

void setFanPercent(int percent)
{
  percent = constrain(percent, 1, 100);

  int pwmValue = map(percent, 1, 100, 0, 255);

  ledcWrite(fanPWM, pwmValue);

  Serial.println("--------------------------------");

  Serial.print("Fan = ");
  Serial.print(percent);
  Serial.println("%");

  Serial.print("PWM = ");
  Serial.println(pwmValue);

  Serial.print("Expected Current = ");
  Serial.print(estimateCurrent(percent), 1);
  Serial.println(" A");

  Serial.println("--------------------------------");
}

void setup()
{
  Serial.begin(115200);

  pinMode(fanPWM, OUTPUT);

  // ESP32 Core mới
  ledcAttach(fanPWM, 100, 8);

  Serial.println();
  Serial.println("==== HP BLOWER CONTROL ====");
  Serial.println("Nhap gia tri 1 -> 100");
  Serial.println();
}

void loop()
{
  if(Serial.available())
  {
    int value = Serial.parseInt();

    if(value >= 1 && value <= 100)
    {
      setFanPercent(value);
    }
    else
    {
      Serial.println("Nhap gia tri tu 1 -> 100");
    }

    while(Serial.available())
      Serial.read();
  }
}