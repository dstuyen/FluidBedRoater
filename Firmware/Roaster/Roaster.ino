#define SSR_PIN 25

int power = 30; // % công suất (0–100)

void setup() {
  pinMode(SSR_PIN, OUTPUT);
}

void loop() {
  int cycle = 2000; // chu kỳ 2 giây

  int onTime  = cycle * power / 100;
  int offTime = cycle - onTime;

  digitalWrite(SSR_PIN, HIGH);
  delay(onTime);

  digitalWrite(SSR_PIN, LOW);
  delay(offTime);
}