#include <Arduino.h>

// === Pin definitions ===
#define SER_SEG   D0
#define RCLK_SEG  D2
#define SRCLK_SEG D7

#define SER_DIG   D4
#define RCLK_DIG  D5
#define SRCLK_DIG D6

// === Segment patterns (Q1=A ... Q8=DP) ===
const uint8_t segPatterns[17] = {
  0b10000001, // 0
  0b11110011, // 1
  0b01001001, // 2
  0b01100001, // 3
  0b00110011, // 4
  0b00100101, // 5
  0b00000101, // 6
  0b11110001, // 7
  0b00000001, // 8
  0b00100001, // 9
  0b00010001, // A
  0b00000111, // b
  0b10001101, // C
  0b01000011, // d
  0b00001101, // E
  0b00011101, // F
  0b11111111  // blank
};

// === Shift helpers ===
void shiftOutSegments(uint8_t data) {
  shiftOut(SER_SEG, SRCLK_SEG, MSBFIRST, data); // Q1=A
  digitalWrite(RCLK_SEG, LOW);
  digitalWrite(RCLK_SEG, HIGH);
}

void clearAllDigits() {
  shiftOut(SER_DIG, SRCLK_DIG, MSBFIRST, 0x00); // MSB
  shiftOut(SER_DIG, SRCLK_DIG, MSBFIRST, 0x00); // LSB
  digitalWrite(RCLK_DIG, LOW);
  digitalWrite(RCLK_DIG, HIGH);
}

// Enable single digit (0–11)
void enableDigit(int digitIndex) {
  if (digitIndex < 0 || digitIndex > 11) return;

  uint8_t msb = 0;
  uint8_t lsb = 0;

  if (digitIndex < 8) lsb = 1 << digitIndex;
  else msb = 1 << (digitIndex - 8);

  shiftOut(SER_DIG, SRCLK_DIG, MSBFIRST, msb);
  shiftOut(SER_DIG, SRCLK_DIG, MSBFIRST, lsb);
  digitalWrite(RCLK_DIG, LOW);
  digitalWrite(RCLK_DIG, HIGH);
}

// Enable full panel (0–3), 3 digits each
void enablePanel(int panelIndex) {
  if (panelIndex < 0 || panelIndex > 3) return;

  uint8_t msb = 0;
  uint8_t lsb = 0;

  for (int i = 0; i < 3; i++) {
    int digit = panelIndex * 3 + i;
    if (digit < 8) lsb |= 1 << digit;
    else msb |= 1 << (digit - 8);
  }

  shiftOut(SER_DIG, SRCLK_DIG, MSBFIRST, msb);
  shiftOut(SER_DIG, SRCLK_DIG, MSBFIRST, lsb);
  digitalWrite(RCLK_DIG, LOW);
  digitalWrite(RCLK_DIG, HIGH);
}

void setup() {
  pinMode(SER_SEG, OUTPUT);
  pinMode(RCLK_SEG, OUTPUT);
  pinMode(SRCLK_SEG, OUTPUT);
  pinMode(SER_DIG, OUTPUT);
  pinMode(RCLK_DIG, OUTPUT);
  pinMode(SRCLK_DIG, OUTPUT);

  Serial.begin(115200);
  Serial.println("7-seg Full 12-digit Panel Cycle Tester Start...");
}

void loop() {
  // --- Digit-by-digit cycling 0–F ---
  Serial.println("Digit-by-digit cycle 0–F");
  for (int d = 0; d < 12; d++) {
    enableDigit(d);
    for (int n = 0; n < 16; n++) { // 0–F
      shiftOutSegments(segPatterns[n]);
      Serial.print("Digit "); Serial.print(d);
      Serial.print(" = "); Serial.println(n, HEX);
      delay(300);
    }
    clearAllDigits();
  }

  // --- Panel-by-panel cycling 0–F ---
  Serial.println("Panel-by-panel cycle 0–F");
  for (int p = 0; p < 4; p++) {
    enablePanel(p);
    for (int n = 0; n < 16; n++) { // 0–F
      shiftOutSegments(segPatterns[n]);
      Serial.print("Panel "); Serial.print(p);
      Serial.print(" = "); Serial.println(n, HEX);
      delay(500);
    }
    clearAllDigits();
  }
}
