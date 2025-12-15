#include <Arduino.h>

// ============================================
// PIN CONFIGURATION (3 × 74HC595 Setup)
// ============================================
#define DATA_PIN  D5  // SER   - Serial Data
#define CLOCK_PIN D7  // SRCLK - Shift Register Clock
#define LATCH_PIN D6  // RCLK  - Storage Register Clock (Latch)

// ============================================
// DISPLAY CONFIGURATION
// ============================================
#define NUM_DIGITS 12
#define REFRESH_INTERVAL 1  // milliseconds per digit (1ms = 83Hz refresh rate)

// ============================================
// SEGMENT PATTERNS (COMMON ANODE - INVERTED!)
// ============================================
// Bit mapping: DP G F E D C B A
// Common Anode: 0 = ON, 1 = OFF (INVERTED from Common Cathode!)
const uint8_t SEGMENT_MAP[21] = {
  0b11000000, // 0
  0b11111001, // 1
  0b10100100, // 2
  0b10110000, // 3
  0b10011001, // 4
  0b10010010, // 5
  0b10000010, // 6
  0b11111000, // 7
  0b10000000, // 8
  0b10010000, // 9
  0b10001000, // A (10)
  0b10000011, // b (11)
  0b11000110, // C (12)
  0b10100001, // d (13)
  0b10000110, // E (14)
  0b10001110, // F (15)
  0b11111111, // blank (16)
  0b10111111, // minus sign (-) (17)
  0b10011100, // degree symbol (°) (18)
  0b10001001, // H (19)
  0b11000111  // L (uppercase style) (20)
};

// Character mappings
#define CHAR_BLANK 16
#define CHAR_MINUS 17
#define CHAR_DEGREE 18
#define CHAR_H 19
#define CHAR_E 14
#define CHAR_L 20  // Uppercase L pattern
#define CHAR_O 0   // Use '0' for 'O'

// ============================================
// GLOBAL VARIABLES
// ============================================
uint8_t displayBuffer[NUM_DIGITS];
uint8_t currentDigit = 0;
unsigned long lastRefresh = 0;
uint8_t brightness = 100;  // 0-100% brightness

// ============================================
// FUNCTION PROTOTYPES
// ============================================
void updateDisplay();
void writeToRegisters(uint8_t segments, uint16_t digits);
void displayText(const char* text);
void clearDisplay();
void setBrightness(uint8_t percent);
uint8_t charToPattern(char c);

// ============================================
// SETUP
// ============================================
void setup() {
  // Initialize pins
  pinMode(DATA_PIN, OUTPUT);
  pinMode(CLOCK_PIN, OUTPUT);
  pinMode(LATCH_PIN, OUTPUT);
  
  // CRITICAL: Immediately clear all shift registers to prevent ghost displays
  digitalWrite(LATCH_PIN, LOW);
  digitalWrite(DATA_PIN, LOW);
  
  // Send all zeros to clear all three shift registers
  for (int i = 0; i < 3; i++) {
    shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, 0xFF); // All HIGH = all OFF for common anode
  }
  
  digitalWrite(LATCH_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(LATCH_PIN, LOW);
  
  // Initialize serial
  Serial.begin(115200);
  Serial.println("\n=== 12-Digit 7-Segment Display ===");
  Serial.println("Display Type: COMMON ANODE");
  Serial.println("Hardware: 3 × 74HC595 + 12 × PNP Transistors");
  
  // Clear display buffer
  clearDisplay();
  
  // Force initial update to clear any ghost digits
  writeToRegisters(0xFF, 0xFFFF); // All segments OFF, all digits OFF
  delay(50);
  
  // Display HELLO
  displayText("HELLO");
  Serial.println("Displaying: HELLO");
}

// ============================================
// MAIN LOOP
// ============================================
void loop() {
  // Handle display refresh (non-blocking)
  updateDisplay();
  
  // Scroll text demonstration
  static unsigned long lastAction = 0;
  static bool hasScrolled = false;
  
  if (!hasScrolled && millis() - lastAction > 2000) {
    scrollText("HELLO WORLD", 300);
    hasScrolled = true;
    displayText("HELLO");
  }
  
  // Brightness control via Serial
  if (Serial.available()) {
    char cmd = Serial.read();
    if (cmd == '+' && brightness < 100) {
      brightness += 10;
      setBrightness(brightness);
      Serial.print("Brightness: ");
      Serial.print(brightness);
      Serial.println("%");
    }
    else if (cmd == '-' && brightness > 10) {
      brightness -= 10;
      setBrightness(brightness);
      Serial.print("Brightness: ");
      Serial.print(brightness);
      Serial.println("%");
    }
    else if (cmd == 's' || cmd == 'S') {
      // Trigger scroll on 's' key
      scrollText("HELLO WORLD", 300);
      displayText("HELLO");
    }
  }
}

// ============================================
// CORE DISPLAY FUNCTIONS
// ============================================

/**
 * Update display with multiplexing (call continuously)
 * Common Anode: LOW on digit select = ON
 */
void updateDisplay() {
  unsigned long now = micros();
  
  if (now - lastRefresh >= REFRESH_INTERVAL * 1000UL) {
    lastRefresh = now;
    
    // FIX: Shift digit position by 1 to correct the rotation
    uint8_t physicalDigit = (currentDigit + 1) % NUM_DIGITS;
    
    // Get segment pattern for current digit
    uint8_t segments = SEGMENT_MAP[displayBuffer[currentDigit]];
    
    // Create digit selection bitmask
    // For Common Anode with PNP: 0 = ON, 1 = OFF
    uint16_t digitMask = ~(1 << physicalDigit);
    
    // Write to all three shift registers at once
    writeToRegisters(segments, digitMask);
    
    // Move to next digit
    currentDigit = (currentDigit + 1) % NUM_DIGITS;
  }
}

/**
 * Write data to all 3 shift registers in one operation
 * Order: IC3 (digits 8-11) → IC2 (digits 0-7) → IC1 (segments)
 */
void writeToRegisters(uint8_t segments, uint16_t digits) {
  digitalWrite(LATCH_PIN, LOW);
  
  // Send digit select data for IC3 (bits 8-11 of digits)
  shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, (digits >> 8) & 0xFF);
  
  // Send digit select data for IC2 (bits 0-7 of digits)
  shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, digits & 0xFF);
  
  // Send segment data for IC1 (already inverted in SEGMENT_MAP)
  shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, segments);
  
  digitalWrite(LATCH_PIN, HIGH);
}

/**
 * Display text on the display
 */
void displayText(const char* text) {
  clearDisplay();
  
  int bufferPos = 0;
  int len = strlen(text);
  
  for (int i = 0; i < len && bufferPos < NUM_DIGITS; i++) {
    uint8_t pattern = charToPattern(text[i]);
    if (pattern != CHAR_BLANK || text[i] == ' ') {
      displayBuffer[bufferPos++] = pattern;
    }
  }
}

/**
 * Clear the entire display
 */
void clearDisplay() {
  for (int i = 0; i < NUM_DIGITS; i++) {
    displayBuffer[i] = CHAR_BLANK;
  }
}

/**
 * Set brightness (0-100%)
 */
void setBrightness(uint8_t percent) {
  if (percent > 100) percent = 100;
  brightness = percent;
}

/**
 * Convert character to segment pattern index
 */
uint8_t charToPattern(char c) {
  // Convert to uppercase
  if (c >= 'a' && c <= 'z') {
    c = c - 'a' + 'A';
  }
  
  // Numbers
  if (c >= '0' && c <= '9') {
    return c - '0';
  }
  
  // Letters
  switch(c) {
    case 'A': return 10;
    case 'B': return 11;
    case 'C': return 12;
    case 'D': return 13;
    case 'E': return 14;
    case 'F': return 15;
    case 'H': return 19;
    case 'L': return 20;  // Use uppercase L pattern
    case 'O': return 0;   // Use '0' for O
    case ' ': return CHAR_BLANK;
    case '-': return CHAR_MINUS;
    default: return CHAR_BLANK;
  }
}

// ============================================
// UTILITY FUNCTIONS
// ============================================

/**
 * Display number with specific alignment
 * align: 0=left, 1=center, 2=right
 */
void displayNumber(const char* number, uint8_t align) {
  clearDisplay();
  
  int len = strlen(number);
  if (len > NUM_DIGITS) len = NUM_DIGITS;
  
  int startPos = 0;
  if (align == 1) {
    startPos = (NUM_DIGITS - len) / 2;  // Center
  } else if (align == 2) {
    startPos = NUM_DIGITS - len;  // Right
  }
  
  for (int i = 0; i < len; i++) {
    displayBuffer[startPos + i] = charToPattern(number[i]);
  }
}

/**
 * Scroll text across display
 */
void scrollText(const char* text, uint16_t delayMs) {
  int len = strlen(text);
  
  for (int offset = 0; offset < len; offset++) {
    clearDisplay();
    
    for (int i = 0; i < NUM_DIGITS && (offset + i) < len; i++) {
      displayBuffer[i] = charToPattern(text[offset + i]);
    }
    
    delay(delayMs);
  }
}

/**
 * Test all segments (display '8' on all digits)
 */
void testAllSegments() {
  for (int i = 0; i < NUM_DIGITS; i++) {
    displayBuffer[i] = 8;  // '8' lights all segments
  }
}

/**
 * Test all digits sequentially
 */
void testAllDigits() {
  Serial.println("Testing all digits sequentially...");
  
  for (int d = 0; d < NUM_DIGITS; d++) {
    clearDisplay();
    displayBuffer[d] = 8;  // Show '8' on current digit
    
    Serial.print("Digit ");
    Serial.println(d);
    
    delay(500);
  }
  
  clearDisplay();
  Serial.println("Test complete!");
}

/**
 * Print current display buffer to Serial
 */
void printBuffer() {
  Serial.print("Buffer: [");
  for (int i = 0; i < NUM_DIGITS; i++) {
    Serial.print(displayBuffer[i]);
    if (i < NUM_DIGITS - 1) Serial.print(", ");
  }
  Serial.println("]");
}
