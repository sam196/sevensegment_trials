/**
 * Multi-Digit 7-Segment Display Driver
 * 
 * Hardware: ESP8266 + 74HC595 shift registers
 * Display: Common cathode 7-segment displays (12 digits)
 * 
 * Multiplexing: 250µs per digit = 4kHz digit rate
 * Number cycling: Changes displayed number every 1 second
 */

// ============================================================================
// PIN DEFINITIONS
// ============================================================================

// Segment shift register pins
#define SER_SEG   D1  // Serial data input
#define RCLK_SEG  D2  // Register clock (latch)
#define SRCLK_SEG D3  // Shift register clock

// Digit control shift register pins
#define SER_DIG   D4  // Serial data input
#define RCLK_DIG  D5  // Register clock (latch)
#define SRCLK_DIG D6  // Shift register clock

// ============================================================================
// CONFIGURATION CONSTANTS
// ============================================================================

const uint8_t DIGIT_COUNT = 12;              // Total number of digits
const uint8_t MIN_DISPLAY_VALUE = 1;         // Minimum number to display
const uint8_t MAX_DISPLAY_VALUE = 9;         // Maximum number to display
const unsigned long NUMBER_CHANGE_MS = 1000; // How often to change number (milliseconds)
const unsigned long DIGIT_REFRESH_US = 250;  // Time per digit (microseconds)

// ============================================================================
// SEGMENT PATTERNS
// ============================================================================

// Common cathode - segments active HIGH
// Bit pattern: DP G F E D C B A
const uint8_t segPatterns[10] = {
  0b10000001, // 0: a,b,c,d,e,f
  0b11110011, // 1: b,c
  0b01001001, // 2: a,b,g,e,d
  0b01100001, // 3: a,b,g,c,d
  0b00110011, // 4: f,g,b,c
  0b00100101, // 5: a,f,g,c,d
  0b00000101, // 6: a,f,e,d,c,g
  0b11110001, // 7: a,b,c
  0b00000001, // 8: all segments
  0b00100001  // 9: a,b,c,d,f,g
};

// ============================================================================
// GLOBAL STATE VARIABLES
// ============================================================================

uint8_t currentDigit = 0;                  // Current digit being displayed (0-11)
uint8_t currentNumber = MIN_DISPLAY_VALUE; // Current number to show on all digits
unsigned long lastNumberChange = 0;        // Last time number was changed (millis)
unsigned long lastDigitRefresh = 0;        // Last time digit was refreshed (micros)

// ============================================================================
// FUNCTION PROTOTYPES
// ============================================================================

void shiftOutChain(uint32_t data, uint8_t bits, uint8_t serPin, uint8_t srclkPin, uint8_t rclkPin);
void displayDigit(uint8_t digitIndex, uint8_t value);
void updateNumberCycle();
void refreshNextDigit();

// ============================================================================
// SETUP
// ============================================================================

void setup() {
  // Configure segment shift register pins
  pinMode(SER_SEG, OUTPUT);
  pinMode(RCLK_SEG, OUTPUT);
  pinMode(SRCLK_SEG, OUTPUT);
  
  // Configure digit shift register pins
  pinMode(SER_DIG, OUTPUT);
  pinMode(RCLK_DIG, OUTPUT);
  pinMode(SRCLK_DIG, OUTPUT);
  
  // Initialize timing
  lastNumberChange = millis();
  lastDigitRefresh = micros();
}

// ============================================================================
// MAIN LOOP
// ============================================================================

void loop() {
  updateNumberCycle();
  refreshNextDigit();
}

// ============================================================================
// HELPER FUNCTIONS
// ============================================================================

void shiftOutChain(uint32_t data, uint8_t bits, uint8_t serPin, uint8_t srclkPin, uint8_t rclkPin) {
  digitalWrite(rclkPin, LOW);
  for (int8_t i = bits - 1; i >= 0; i--) {
    digitalWrite(srclkPin, LOW);
    digitalWrite(serPin, (data >> i) & 0x01);
    digitalWrite(srclkPin, HIGH);
  }
  digitalWrite(rclkPin, HIGH);
}

void displayDigit(uint8_t digitIndex, uint8_t value) {
  shiftOutChain(segPatterns[value], 8, SER_SEG, SRCLK_SEG, RCLK_SEG);
  
  // Only enable the specified digit (active HIGH)
  uint16_t digitMask = (1 << digitIndex);  // <-- FIXED: proper mask for 12 digits
  shiftOutChain(digitMask, 16, SER_DIG, SRCLK_DIG, RCLK_DIG);
}

void updateNumberCycle() {
  unsigned long now = millis();
  if (now - lastNumberChange >= NUMBER_CHANGE_MS) {
    currentNumber++;
    if (currentNumber > MAX_DISPLAY_VALUE) {
      currentNumber = MIN_DISPLAY_VALUE;
    }
    lastNumberChange = now;
  }
}

void refreshNextDigit() {
  unsigned long now = micros();
  if (now - lastDigitRefresh >= DIGIT_REFRESH_US) {
    displayDigit(currentDigit, currentNumber);
    currentDigit++;
    if (currentDigit >= DIGIT_COUNT) {
      currentDigit = 0;
    }
    lastDigitRefresh = now;
  }
}
