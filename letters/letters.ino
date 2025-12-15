#include <Arduino.h>

// === Pin definitions ===
#define SER_SEG   D0
#define RCLK_SEG  D2
#define SRCLK_SEG D7

#define SER_DIG   D4
#define RCLK_DIG  D5
#define SRCLK_DIG D6

// === Segment patterns (Q1=A ... Q8=DP) ===
const uint8_t segPatterns[18] = {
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
  0b11111111, // blank
  0b00110001  // H
};

// === Shift helpers ===
void shiftOutSegments(uint8_t data) {
  shiftOut(SER_SEG, SRCLK_SEG, MSBFIRST, data);
  digitalWrite(RCLK_SEG, LOW);
  digitalWrite(RCLK_SEG, HIGH);
}

void enableDigit(int digitIndex) {
  uint8_t msb = 0;
  uint8_t lsb = 0;
  if (digitIndex < 8) lsb = 1 << digitIndex;
  else msb = 1 << (digitIndex - 8);

  shiftOut(SER_DIG, SRCLK_DIG, MSBFIRST, msb);
  shiftOut(SER_DIG, SRCLK_DIG, MSBFIRST, lsb);
  digitalWrite(RCLK_DIG, LOW);
  digitalWrite(RCLK_DIG, HIGH);
}

// === Smooth marquee ===
int message[] = {16, 17, 14, 11, 11, 16}; // blank, H, E, L, L, blank
int msgLen = sizeof(message) / sizeof(message[0]);
int scrollPos = 0;

void setup() {
  pinMode(SER_SEG, OUTPUT);
  pinMode(RCLK_SEG, OUTPUT);
  pinMode(SRCLK_SEG, OUTPUT);
  pinMode(SER_DIG, OUTPUT);
  pinMode(RCLK_DIG, OUTPUT);
  pinMode(SRCLK_DIG, OUTPUT);

  Serial.begin(115200);
  Serial.println("12-digit smooth marquee start...");
}

void loop() {
  // Fast multiplex loop for all 12 digits
  for (int d = 0; d < 12; d++) {
    enableDigit(d);

    // Compute message index for this digit
    int index = scrollPos + d - 12;
    uint8_t pattern = (index >= 0 && index < msgLen) ? segPatterns[message[index]] : segPatterns[16]; // blank

    shiftOutSegments(pattern);
    delay(100); // fast multiplexing
  }

  // Scroll by one digit every N milliseconds
  static unsigned long lastScroll = 0;
  unsigned long now = millis();
  if (now - lastScroll > 300) { // adjust scroll speed here
    scrollPos++;
    if (scrollPos > msgLen + 12) scrollPos = 0;
    lastScroll = now;
  }
}
