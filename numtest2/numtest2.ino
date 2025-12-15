#include <Arduino.h>

// === Pin definitions ===
#define SER_SEG   D0
#define RCLK_SEG  D2
#define SRCLK_SEG D7

#define SER_DIG   D4
#define RCLK_DIG  D5
#define SRCLK_DIG D6

// === Segment patterns (Q1=A ... Q8=DP) ===
const uint8_t segPatterns[10] = {
  0b10000001, // 0
  0b11110011, // 1
  0b01001001, // 2
  0b01100001, // 3
  0b00110011, // 4
  0b00100101, // 5
  0b00000101, // 6
  0b11110001, // 7
  0b00000001, // 8
  0b00100001  // 9
};

// === Shift helpers ===
void shiftOutSegments(uint8_t data) {
  shiftOut(SER_SEG, SRCLK_SEG, MSBFIRST, data);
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

void setup() {
  pinMode(SER_SEG, OUTPUT);
  pinMode(RCLK_SEG, OUTPUT);
  pinMode(SRCLK_SEG, OUTPUT);
  pinMode(SER_DIG, OUTPUT);
  pinMode(RCLK_DIG, OUTPUT);
  pinMode(SRCLK_DIG, OUTPUT);

  Serial.begin(115200);
  Serial.println("12-digit scrolling number display start...");
}

// Scroll a number sequence across 12 digits
void loop() {
  // Example number sequence longer than 12 digits
  int numberSequence[] = {1,2,3,4,5,6,7,8,9,0,1,2,3,4,5};
  int len = sizeof(numberSequence) / sizeof(numberSequence[0]);

  for (int start = 0; start <= len - 12; start++) {
    for (int d = 0; d < 12; d++) {
      enableDigit(d);
      shiftOutSegments(segPatterns[numberSequence[start + d]]);
      delay(300);  // multiplexing speed
      clearAllDigits();
    }
  }
}
