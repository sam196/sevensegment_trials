#include <Arduino.h>

// === Pin definitions ===
#define SER_SEG   D0
#define RCLK_SEG  D2
#define SRCLK_SEG D7
#define SER_DIG   D4
#define RCLK_DIG  D5
#define SRCLK_DIG D6

// === Constants ===
#define NUM_DIGITS 12
#define REFRESH_RATE 2  // milliseconds per digit
#define BLANK_CHAR 16

// === Segment patterns (Common Cathode: 0=ON, 1=OFF) ===
// Bit order: DP G F E D C B A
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
  0b11111111  // blank (16)
};

// === Global variables ===
uint8_t displayBuffer[NUM_DIGITS];
unsigned long lastRefresh = 0;
uint8_t currentDigit = 0;

// === Function prototypes ===
void shiftOutSegments(uint8_t data);
void clearAllDigits();
void enableDigit(int digitIndex);
void refreshDisplay();
void setPhoneNumber(const char* phoneNumber);
void clearDisplay();
char charToIndex(char c);

// === Setup ===
void setup() {
  pinMode(SER_SEG, OUTPUT);
  pinMode(RCLK_SEG, OUTPUT);
  pinMode(SRCLK_SEG, OUTPUT);
  pinMode(SER_DIG, OUTPUT);
  pinMode(RCLK_DIG, OUTPUT);
  pinMode(SRCLK_DIG, OUTPUT);
  
  Serial.begin(115200);
  Serial.println("Phone Number 7-Segment Display Ready");
  
  // Initialize display buffer to blank
  clearDisplay();
  
  // Example: Display a phone number
  // Format: "254712345678" (12 digits)
  setPhoneNumber("254712345678");
}

// === Main loop ===
void loop() {
  refreshDisplay();
  
  // Example: Change phone number every 5 seconds
  static unsigned long lastChange = 0;
  static uint8_t phoneIndex = 0;
  
  if (millis() - lastChange > 500) {
    lastChange = millis();
    
    // Cycle through different phone numbers for demo
    const char* phoneNumbers[] = {
      "254712345678",
      "254798765432",
      "254711111111",
      "000000000000"
    };
    
    phoneIndex = (phoneIndex + 1) % 4;
    setPhoneNumber(phoneNumbers[phoneIndex]);
    
    Serial.print("Displaying: ");
    Serial.println(phoneNumbers[phoneIndex]);
  }
}

// === Display Functions ===

void shiftOutSegments(uint8_t data) {
  shiftOut(SER_SEG, SRCLK_SEG, MSBFIRST, data);
  digitalWrite(RCLK_SEG, LOW);
  digitalWrite(RCLK_SEG, HIGH);
}

void clearAllDigits() {
  shiftOut(SER_DIG, SRCLK_DIG, MSBFIRST, 0x00);
  shiftOut(SER_DIG, SRCLK_DIG, MSBFIRST, 0x00);
  digitalWrite(RCLK_DIG, LOW);
  digitalWrite(RCLK_DIG, HIGH);
}

void enableDigit(int digitIndex) {
  if (digitIndex < 0 || digitIndex >= NUM_DIGITS) return;
  
  uint8_t msb = 0;
  uint8_t lsb = 0;
  
  if (digitIndex < 8) {
    lsb = 1 << digitIndex;
  } else {
    msb = 1 << (digitIndex - 8);
  }
  
  shiftOut(SER_DIG, SRCLK_DIG, MSBFIRST, msb);
  shiftOut(SER_DIG, SRCLK_DIG, MSBFIRST, lsb);
  digitalWrite(RCLK_DIG, LOW);
  digitalWrite(RCLK_DIG, HIGH);
}

void refreshDisplay() {
  if (millis() - lastRefresh >= REFRESH_RATE) {
    lastRefresh = millis();
    
    // Turn off all digits first
    clearAllDigits();
    
    // Set segments for current digit
    shiftOutSegments(segPatterns[displayBuffer[currentDigit]]);
    
    // Enable current digit
    enableDigit(currentDigit);
    
    // Move to next digit
    currentDigit = (currentDigit + 1) % NUM_DIGITS;
  }
}

void setPhoneNumber(const char* phoneNumber) {
  // Clear buffer first
  for (int i = 0; i < NUM_DIGITS; i++) {
    displayBuffer[i] = BLANK_CHAR;
  }
  
  // Fill buffer with phone number digits
  int len = strlen(phoneNumber);
  int startPos = (NUM_DIGITS - len) / 2; // Center align
  
  if (len > NUM_DIGITS) {
    len = NUM_DIGITS;
    startPos = 0;
  }
  
  for (int i = 0; i < len; i++) {
    displayBuffer[startPos + i] = charToIndex(phoneNumber[i]);
  }
}

void clearDisplay() {
  for (int i = 0; i < NUM_DIGITS; i++) {
    displayBuffer[i] = BLANK_CHAR;
  }
}

char charToIndex(char c) {
  if (c >= '0' && c <= '9') {
    return c - '0';
  } else if (c >= 'A' && c <= 'F') {
    return c - 'A' + 10;
  } else if (c >= 'a' && c <= 'f') {
    return c - 'a' + 10;
  } else if (c == '-' || c == ' ') {
    return BLANK_CHAR; // Display blank for separators
  }
  return BLANK_CHAR; // Default to blank for unknown characters
}

// === Additional utility functions ===

// Display with custom alignment (0=left, 1=center, 2=right)
void setPhoneNumberAligned(const char* phoneNumber, uint8_t alignment) {
  for (int i = 0; i < NUM_DIGITS; i++) {
    displayBuffer[i] = BLANK_CHAR;
  }
  
  int len = strlen(phoneNumber);
  if (len > NUM_DIGITS) len = NUM_DIGITS;
  
  int startPos = 0;
  if (alignment == 1) {
    startPos = (NUM_DIGITS - len) / 2; // Center
  } else if (alignment == 2) {
    startPos = NUM_DIGITS - len; // Right
  }
  
  for (int i = 0; i < len; i++) {
    displayBuffer[startPos + i] = charToIndex(phoneNumber[i]);
  }
}

// Display raw pattern on specific digit
void setDigitPattern(uint8_t digit, uint8_t pattern) {
  if (digit < NUM_DIGITS) {
    displayBuffer[digit] = pattern;
  }
}

// Test pattern: all segments on
void testAllSegments() {
  for (int i = 0; i < NUM_DIGITS; i++) {
    displayBuffer[i] = 8; // Display '8' (all segments on)
  }
}
