#define SSR_PIN 25

void pulse(int onMs, int offMs) {
  digitalWrite(SSR_PIN, HIGH);
  delay(onMs);
  digitalWrite(SSR_PIN, LOW);
  delay(offMs);
}

void setup() {
  pinMode(SSR_PIN, OUTPUT);
}

void loop() {
  // ====== Intro nhẹ ======
  for (int i = 0; i < 4; i++) {
    pulse(100, 400);
  }

  // ====== Build up ======
  for (int i = 0; i < 8; i++) {
    pulse(80, 120);
  }

  // ====== Drop (đập mạnh) ======
  for (int i = 0; i < 16; i++) {
    pulse(50, 50);
  }

  // ====== Kick slow (boom boom) ======
  for (int i = 0; i < 6; i++) {
    pulse(200, 300);
  }

  // ====== Break ======
  delay(500);
}