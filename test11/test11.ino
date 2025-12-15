// Digit-chain diagnostic for ESP8266 + 2×74HC595
// Lights one digit line at a time so you can see which transistor is wired.

#define SER_DIG   D4
#define RCLK_DIG  D5
#define SRCLK_DIG D6

#define SER_SEG   D0
#define RCLK_SEG  D2
#define SRCLK_SEG D7

int N_DIGITS = 12;   // your display has 12 digit positions
int N_SEG_CHIPS = 2; // or more depending on build

// Send same pattern to all segment chips (here: all segments ON → "8")
void sendSegmentsRepeated(uint8_t pattern, int chips) {
  digitalWrite(RCLK_SEG, LOW);
  for (int i = 0; i < chips; i++) {
    shiftOut(SER_SEG, SRCLK_SEG, LSBFIRST, pattern);
  }
  digitalWrite(RCLK_SEG, HIGH);
}

// Send 16-bit mask to digit chain (but we only use 12 bits)
void send16(uint16_t v) {
  digitalWrite(RCLK_DIG, LOW);
  shiftOut(SER_DIG, SRCLK_DIG, MSBFIRST, (uint8_t)(v >> 8));
  shiftOut(SER_DIG, SRCLK_DIG, MSBFIRST, (uint8_t)(v & 0xFF));
  digitalWrite(RCLK_DIG, HIGH);
}

void setup() {
  pinMode(SER_DIG, OUTPUT);
  pinMode(RCLK_DIG, OUTPUT);
  pinMode(SRCLK_DIG, OUTPUT);
  pinMode(SER_SEG, OUTPUT);
  pinMode(RCLK_SEG, OUTPUT);
  pinMode(SRCLK_SEG, OUTPUT);

  Serial.begin(115200);
  Serial.println("Digit chain diagnostic (12 digits only)");

  // turn all segments ON so digits are visible
  sendSegmentsRepeated(0x00, N_SEG_CHIPS);  // ACTIVE_HIGH test
}

void loop() {
  for (int d = 0; d < N_DIGITS; d++) {
    uint16_t mask = (uint16_t)(1u << d);
    send16(mask);
    Serial.print("Lighting digit index: ");
    Serial.println(d);
    delay(1000);  // 1s per digit
  }
}
