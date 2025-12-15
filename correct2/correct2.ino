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
const uint8_t SEGMENT_MAP[17] = {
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
  0b10001000, // A
  0b10000011, // b
  0b11000110, // C
  0b10100001, // d
  0b10000110, // E
  0b10001110, // F
  0b11111111  // blank (16)
};

// Special characters
#define CHAR_BLANK 16
#define CHAR_MINUS 17
#define CHAR_DEGREE 18

const uint8_t SEGMENT_SPECIAL[3] = {
  0b11111111, // blank (all OFF)
  0b10111111, // minus sign (-)
  0b10011100  // degree symbol (°)
};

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
void setPhoneNumber(const char* number);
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
  Serial.println("\n=== 12-Digit 7-Segment Phone Display ===");
  Serial.println("Display Type: COMMON ANODE");
  Serial.println("Hardware: 3 × 74HC595 + 12 × PNP Transistors");
  Serial.println("Architecture: Optimized Multiplexing\n");
  
  // Clear display buffer
  clearDisplay();
  
  // Force initial update to clear any ghost digits
  writeToRegisters(0xFF, 0xFFFF); // All segments OFF, all digits OFF
  delay(50);
  
  // Startup animation
  startupAnimation();
  
  // Display example phone number
  setPhoneNumber("0741842196");
  Serial.println("Ready! Displaying: 0741842196");
  Serial.println("\nCommands:");
  Serial.println("  + : Increase brightness");
  Serial.println("  - : Decrease brightness");
}

// ============================================
// MAIN LOOP
// ============================================
void loop() {
  // Handle display refresh (non-blocking)
  updateDisplay();
  
  // Example: Change phone numbers every 5 seconds
  static unsigned long lastChange = 0;
  static uint8_t phoneIndex = 0;
  
  if (millis() - lastChange > 1000) {
    lastChange = millis();
    
    const char* phones[] = {
      "0741842196"  // With formatting (will be filtered)
    };
    
    phoneIndex = (phoneIndex + 1) % 1;
    setPhoneNumber(phones[phoneIndex]);
    
    Serial.print("Displaying: ");
    Serial.println(phones[phoneIndex]);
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
  
  // Calculate on-time for PWM brightness control
  uint16_t onTime = (REFRESH_INTERVAL * 1000UL * brightness) / 100;
  
  if (now - lastRefresh >= REFRESH_INTERVAL * 1000UL) {
    lastRefresh = now;
    
    // FIX: Shift digit position by 1 to correct the rotation
    // Map buffer position to physical digit with offset
    uint8_t physicalDigit = (currentDigit + 1) % NUM_DIGITS;
    
    // Get segment pattern for current digit
    uint8_t segments = SEGMENT_MAP[displayBuffer[currentDigit]];
    
    // Create digit selection bitmask
    // For Common Anode with PNP: 0 = ON, 1 = OFF
    // So we INVERT the bit: ~(1 << physicalDigit)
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
 * Display a phone number (handles various formats)
 */
void setPhoneNumber(const char* number) {
  clearDisplay();
  
  int bufferPos = 0;
  int len = strlen(number);
  
  // Parse and filter digits
  for (int i = 0; i < len && bufferPos < NUM_DIGITS; i++) {
    char c = number[i];
    
    // Skip formatting characters but keep digits
    if (c >= '0' && c <= '9') {
      displayBuffer[bufferPos++] = c - '0';
    }
    else if (c == '+' || c == '-' || c == ' ' || c == '(' || c == ')') {
      // Skip formatting, don't display
      continue;
    }
  }
  
  // If fewer than 12 digits, left-align
  // Alternatively, could right-align or center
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
  if (c >= '0' && c <= '9') {
    return c - '0';
  }
  else if (c >= 'A' && c <= 'F') {
    return c - 'A' + 10;
  }
  else if (c >= 'a' && c <= 'f') {
    return c - 'a' + 10;
  }
  return CHAR_BLANK;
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
 * Display raw pattern on specific digit
 */
void setDigitRaw(uint8_t digit, uint8_t pattern) {
  if (digit < NUM_DIGITS) {
    displayBuffer[digit] = pattern;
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
 * Count from 0 to 9 on all digits
 */
void testCount() {
  for (int n = 0; n <= 9; n++) {
    for (int i = 0; i < NUM_DIGITS; i++) {
      displayBuffer[i] = n;
    }
    delay(500);
  }
}

/**
 * Startup animation - LED chase
 */
void startupAnimation() {
  // Chase animation
  for (int i = 0; i < NUM_DIGITS; i++) {
    clearDisplay();
    displayBuffer[i] = 8;
    delay(50);
  }
  
  // Fade out
  clearDisplay();
  delay(200);
  
  // Show dashes
  for (int i = 0; i < NUM_DIGITS; i++) {
    displayBuffer[i] = CHAR_MINUS;
  }
  delay(300);
  
  clearDisplay();
}

/**
 * Display error code
 */
void displayError(const char* code) {
  clearDisplay();
  
  // Show "E" followed by error code
  displayBuffer[0] = 14;  // 'E'
  
  for (int i = 0; i < 3 && code[i] != '\0'; i++) {
    displayBuffer[i + 1] = charToPattern(code[i]);
  }
}

/**
 * Format and display phone number with separators
 * Format: XXX-XXX-XXX-XXX (uses blank spaces as separators)
 */
void displayFormattedPhone(const char* number) {
  clearDisplay();
  
  // Format: XXX XXX XXX XXX (3-3-3-3)
  int digitCount = 0;
  int bufferPos = 0;
  
  for (int i = 0; number[i] != '\0' && bufferPos < NUM_DIGITS; i++) {
    if (number[i] >= '0' && number[i] <= '9') {
      displayBuffer[bufferPos++] = number[i] - '0';
      digitCount++;
      
      // Add blank space after every 3 digits (except last group)
      if (digitCount % 3 == 0 && digitCount < 12 && bufferPos < NUM_DIGITS) {
        // Skip blank to save space, or add if you have extra digits
        // displayBuffer[bufferPos++] = CHAR_BLANK;
      }
    }
  }
}

// ============================================
// ADVANCED FEATURES
// ============================================

/**
 * Blink specific digit
 */
void blinkDigit(uint8_t digit, uint8_t times, uint16_t delayMs) {
  if (digit >= NUM_DIGITS) return;
  
  uint8_t originalValue = displayBuffer[digit];
  
  for (uint8_t i = 0; i < times; i++) {
    displayBuffer[digit] = CHAR_BLANK;
    delay(delayMs);
    displayBuffer[digit] = originalValue;
    delay(delayMs);
  }
}

/**
 * Display temperature (if you add sensors later)
 */
void displayTemperature(float temp) {
  char buffer[8];
  snprintf(buffer, sizeof(buffer), "%3.1f", temp);
  
  clearDisplay();
  
  // Right-align temperature
  int startPos = NUM_DIGITS - 5;  // "XX.XC" = 5 chars
  
  for (int i = 0; i < 4 && buffer[i] != '\0'; i++) {
    if (buffer[i] == '.') {
      // Add decimal point to previous digit
      continue;
    }
    displayBuffer[startPos++] = charToPattern(buffer[i]);
  }
  
  displayBuffer[startPos++] = 12;  // 'C'
}

/**
 * Test individual digit (for troubleshooting)
 */
void testSingleDigit(uint8_t digit) {
  if (digit >= NUM_DIGITS) {
    Serial.println("Invalid digit!");
    return;
  }
  
  Serial.print("Testing digit ");
  Serial.println(digit);
  
  clearDisplay();
  
  // Display all numbers 0-9 on this digit
  for (int n = 0; n <= 9; n++) {
    displayBuffer[digit] = n;
    delay(500);
  }
  
  clearDisplay();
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
 * Countdown display
 */
void countdown(uint16_t seconds) {
  for (int s = seconds; s >= 0; s--) {
    clearDisplay();
    
    // Display seconds (right-aligned)
    int pos = NUM_DIGITS - 1;
    int temp = s;
    
    if (temp == 0) {
      displayBuffer[pos] = 0;
    } else {
      while (temp > 0 && pos >= 0) {
        displayBuffer[pos--] = temp % 10;
        temp /= 10;
      }
    }
    
    delay(1000);
  }
  
  // Flash all segments
  for (int i = 0; i < 5; i++) {
    testAllSegments();
    delay(200);
    clearDisplay();
    delay(200);
  }
}

/**
 * Display time in HH:MM:SS format
 */
void displayTime(uint8_t hours, uint8_t minutes, uint8_t seconds) {
  clearDisplay();
  
  // HH:MM:SS = 8 characters (excluding colons)
  // Start position (center-aligned)
  int pos = 2;
  
  displayBuffer[pos++] = hours / 10;
  displayBuffer[pos++] = hours % 10;
  
  pos++;  // Skip colon position
  
  displayBuffer[pos++] = minutes / 10;
  displayBuffer[pos++] = minutes % 10;
  
  pos++;  // Skip colon position
  
  displayBuffer[pos++] = seconds / 10;
  displayBuffer[pos++] = seconds % 10;
}

/**
 * Animate loading bar
 */
void loadingAnimation(uint16_t durationMs) {
  unsigned long startTime = millis();
  uint16_t stepDelay = durationMs / NUM_DIGITS;
  
  clearDisplay();
  
  for (int i = 0; i < NUM_DIGITS; i++) {
    displayBuffer[i] = CHAR_MINUS;
    delay(stepDelay);
  }
  
  // Flash complete
  for (int i = 0; i < 3; i++) {
    testAllSegments();
    delay(100);
    clearDisplay();
    delay(100);
  }
}

/**
 * Display hex value
 */
void displayHex(uint32_t value) {
  clearDisplay();
  
  // Display up to 12 hex digits
  for (int i = NUM_DIGITS - 1; i >= 0; i--) {
    displayBuffer[i] = value & 0xF;
    value >>= 4;
    if (value == 0) break;
  }
}

/**
 * Snake animation
 */
void snakeAnimation(uint8_t length, uint16_t speed) {
  for (int start = 0; start < NUM_DIGITS + length; start++) {
    clearDisplay();
    
    for (int i = 0; i < length; i++) {
      int pos = start - i;
      if (pos >= 0 && pos < NUM_DIGITS) {
        displayBuffer[pos] = CHAR_MINUS;
      }
    }
    
    delay(speed);
  }
}

// ============================================
// DEBUGGING FUNCTIONS
// ============================================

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

/**
 * Test segment patterns
 */
void testSegmentPatterns() {
  Serial.println("\nTesting segment patterns (Common Anode):");
  Serial.println("Digit | Binary Pattern | Hex");
  Serial.println("------|----------------|-----");
  
  for (int i = 0; i < 16; i++) {
    Serial.print("  ");
    Serial.print(i, HEX);
    Serial.print("   | ");
    
    for (int b = 7; b >= 0; b--) {
      Serial.print((SEGMENT_MAP[i] >> b) & 1);
    }
    
    Serial.print("b      | 0x");
    Serial.println(SEGMENT_MAP[i], HEX);
  }
  
  Serial.println("\nRemember: Common Anode uses inverted logic (0=ON, 1=OFF)");
}

/**
 * Hardware diagnostic
 */
void runDiagnostics() {
  Serial.println("\n=== HARDWARE DIAGNOSTICS ===\n");
  
  // Test 1: All segments off
  Serial.println("Test 1: All segments OFF (all displays blank)");
  clearDisplay();
  delay(2000);
  
  // Test 2: All segments on
  Serial.println("Test 2: All segments ON (display '8' everywhere)");
  testAllSegments();
  delay(2000);
  
  // Test 3: Sequential digit test
  Serial.println("Test 3: Testing each digit individually");
  testAllDigits();
  
  // Test 4: Count test
  Serial.println("Test 4: Counting 0-9");
  testCount();
  
  // Test 5: Pattern test
  Serial.println("Test 5: Hex pattern (0-F)");
  for (int n = 0; n < 16; n++) {
    for (int i = 0; i < NUM_DIGITS; i++) {
      displayBuffer[i] = n;
    }
    delay(300);
  }
  
  clearDisplay();
  Serial.println("\n=== DIAGNOSTICS COMPLETE ===\n");
}
