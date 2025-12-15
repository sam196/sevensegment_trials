// Digit single-bit slow sweep (LSB-first)
#define SER_DIG   D4
#define SRCLK_DIG D6
#define RCLK_DIG  D5

void send16(uint16_t v) {
  digitalWrite(RCLK_DIG, LOW);
  shiftOut(SER_DIG, SRCLK_DIG, MSBFIRST, (uint8_t)(v >> 8));
  shiftOut(SER_DIG, SRCLK_DIG, MSBFIRST, (uint8_t)(v & 0xFF));
  digitalWrite(RCLK_DIG, HIGH);
}

void setup() {
  pinMode(SER_DIG, OUTPUT);
  pinMode(SRCLK_DIG, OUTPUT);
  pinMode(RCLK_DIG, OUTPUT);
}

void loop() {
  for (int i = 0; i < 16; ++i) {
    uint16_t mask = (uint16_t)(1u << i);
    send16(mask);
    delay(600);
  }
  delay(400);
}
