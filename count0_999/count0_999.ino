#include <Arduino.h>

// 74HC595 control pins
#define DATA_PIN  D1   // GPIO13
#define CLOCK_PIN D2   // GPIO14
#define LATCH_PIN D3   // GPIO5

// Digit anode control pins (via PNP/NPN transistors)
#define DIGIT1    D2   // GPIO4   (Hundreds)
#define DIGIT2    D6   // GPIO12  (Tens)
#define DIGIT3    D0   // GPIO16  (Ones)

// ==============================
// Segment lookup table
// Common Anode: 0 = ON, 1 = OFF
// bit order = dp g f e d c b a  (Q7..Q0 from 74HC595)
// ==============================
const byte digitCode[10] = {
  0b11000000, // 0
  0b11111001, // 1
  0b10100100, // 2
  0b10110000, // 3
  0b10011001, // 4
  0b10010010, // 5
  0b10000010, // 6
  0b11111000, // 7
  0b10000000, // 8
  0b10010000  // 9
};

int number = 0;  // number to display

// ==============================
// Send one byte to 74HC595
// ==============================
void shiftOutData(byte data) {
  digitalWrite(LATCH_PIN, LOW);
  shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, data);
  digitalWrite(LATCH_PIN, HIGH);
}

// ==============================
// Display one digit
// ==============================
void displayDigit(int digit, int value) {
  // Turn off all digits first
  digitalWrite(DIGIT1, HIGH);
  digitalWrite(DIGIT2, HIGH);
  digitalWrite(DIGIT3, HIGH);

  // Send segment data
  shiftOutData(digitCode[value]);

  // Enable chosen digit (LOW turns transistor ON for CA)
  switch (digit) {
    case 0: digitalWrite(DIGIT1, LOW); break; // Hundreds
    case 1: digitalWrite(DIGIT2, LOW); break; // Tens
    case 2: digitalWrite(DIGIT3, LOW); break; // Ones
  }
}

// ==============================
// Setup
// ==============================
void setup() {
  pinMode(DATA_PIN, OUTPUT);
  pinMode(CLOCK_PIN, OUTPUT);
  pinMode(LATCH_PIN, OUTPUT);

  pinMode(DIGIT1, OUTPUT);
  pinMode(DIGIT2, OUTPUT);
  pinMode(DIGIT3, OUTPUT);

  // Default OFF (HIGH for PNP / LOW for NPN depending on wiring)
  digitalWrite(DIGIT1, HIGH);
  digitalWrite(DIGIT2, HIGH);
  digitalWrite(DIGIT3, HIGH);
}

// ==============================
// Loop
// ==============================
void loop() {
  // Split number into digits
  int hundreds = (number / 100) % 10;
  int tens     = (number / 10) % 10;
  int ones     = number % 10;

  // Multiplexing (fast cycle)
  displayDigit(0, hundreds);
  delay(3);
  displayDigit(1, tens);
  delay(3);
  displayDigit(2, ones);
  delay(3);

  // Increment number every 1s
  static unsigned long last = millis();
  if (millis() - last >= 1000) {
    last = millis();
    number++;
    if (number > 999) number = 0;
  }
}
