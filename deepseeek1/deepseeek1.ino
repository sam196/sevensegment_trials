#include <Arduino.h>

// === Pin definitions ===
#define SER_SEG   D0
#define RCLK_SEG  D2
#define SRCLK_SEG D7

#define SER_DIG   D4
#define RCLK_DIG  D5
#define SRCLK_DIG D6

// === Your original segment patterns ===
const uint8_t segPatterns[19] = {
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
  0b00110001, // H
  0b00010011  // W
};

// === Numbers array - will be filled with counting digits ===
int numbers[12] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

// === Shift register functions ===
void shiftOutSegments(uint8_t data) {
  for(uint8_t i = 0; i < 8; i++) {
    if (data & (1 << (7 - i))) {
      digitalWrite(SER_SEG, HIGH);
    } else {
      digitalWrite(SER_SEG, LOW);
    }
    digitalWrite(SRCLK_SEG, HIGH);
    digitalWrite(SRCLK_SEG, LOW);
  }
  digitalWrite(RCLK_SEG, HIGH);
  digitalWrite(RCLK_SEG, LOW);
}

void enableDigit(int digitIndex) {
  uint8_t msb = 0;
  uint8_t lsb = 0;
  if (digitIndex < 8) 
    lsb = 1 << digitIndex;
  else 
    msb = 1 << (digitIndex - 8);

  for(uint8_t i = 0; i < 8; i++) {
    if (msb & (1 << (7 - i))) {
      digitalWrite(SER_DIG, HIGH);
    } else {
      digitalWrite(SER_DIG, LOW);
    }
    digitalWrite(SRCLK_DIG, HIGH);
    digitalWrite(SRCLK_DIG, LOW);
  }
  
  for(uint8_t i = 0; i < 8; i++) {
    if (lsb & (1 << (7 - i))) {
      digitalWrite(SER_DIG, HIGH);
    } else {
      digitalWrite(SER_DIG, LOW);
    }
    digitalWrite(SRCLK_DIG, HIGH);
    digitalWrite(SRCLK_DIG, LOW);
  }
  
  digitalWrite(RCLK_DIG, HIGH);
  digitalWrite(RCLK_DIG, LOW);
}

// === Setup ===
void setup() {
  pinMode(SER_SEG, OUTPUT);
  pinMode(RCLK_SEG, OUTPUT);
  pinMode(SRCLK_SEG, OUTPUT);
  pinMode(SER_DIG, OUTPUT);
  pinMode(RCLK_DIG, OUTPUT);
  pinMode(SRCLK_DIG, OUTPUT);

  digitalWrite(SER_SEG, LOW);
  digitalWrite(RCLK_SEG, LOW);
  digitalWrite(SRCLK_SEG, LOW);
  digitalWrite(SER_DIG, LOW);
  digitalWrite(RCLK_DIG, LOW);
  digitalWrite(SRCLK_DIG, LOW);

  Serial.begin(115200);
  Serial.println("Counting number display started...");
}

// === Main loop - counting numbers ===
void loop() {
  static unsigned long lastCount = 0;
  static long counter = 0;
  
  // Update numbers every second
  if (millis() - lastCount > 1000) {
    counter++;
    if (counter > 999999999999) counter = 0; // 12-digit limit
    
    // Convert counter to 12 individual digits
    long temp = counter;
    for (int i = 11; i >= 0; i--) {
      numbers[i] = temp % 10;
      temp /= 10;
    }
    
    lastCount = millis();
    Serial.printf("Counting: %012ld\n", counter);
  }
  
  // Display current numbers
  for (int d = 0; d < 12; d++) {
    enableDigit(d);
    uint8_t pattern = segPatterns[numbers[d]];
    shiftOutSegments(pattern);
    delay(300);
  }
}
