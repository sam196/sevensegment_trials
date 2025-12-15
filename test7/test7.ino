/**
 * 12-Digit 7-Segment Display with Digit Position Remapping
 * Hardware: ESP8266 + 74HC595
 * Display: Common cathode 7-segment
 * 
 * FIXED: Corrects digit position mapping based on actual hardware behavior
 * When input is "0123456789AB", physical display shows:
 * Panel 1: 234, Panel 2: 56_, Panel 3: 1__, Panel 4: 790
 */

// ============================================================================
// PIN DEFINITIONS (KEEP ORIGINAL PINS)
// ============================================================================
#define SER_SEG   D0
#define RCLK_SEG  D2
#define SRCLK_SEG D7  

#define SER_DIG   D4
#define RCLK_DIG  D5
#define SRCLK_DIG D6

// ============================================================================
// CONFIGURATION
// ============================================================================
const uint8_t DIGIT_COUNT = 12;
const unsigned long DIGIT_REFRESH_US = 250;   // per digit refresh
const unsigned long SCROLL_INTERVAL_MS = 500; // scroll speed
const unsigned long SERIAL_BAUD_RATE = 115200;

// ============================================================================
// DIGIT POSITION REMAPPING
// This maps logical positions (0-11) to physical shift register positions
// Adjust these values based on your actual hardware behavior
// ============================================================================
const uint8_t DIGIT_MAP[12] = {
  // Logical position -> Physical position
  // Based on your description:
  // Input "0123456789" displays as:
  // Physical: _2345_6_1___790 (where _ is blank/other)
  
  6,  // Logical 0 -> Physical position 6 (shows '1' when input is '0123...')
  0,  // Logical 1 -> Physical position 0 (shows '2' when input is '0123...')  
  1,  // Logical 2 -> Physical position 1 (shows '3' when input is '0123...')
  2,  // Logical 3 -> Physical position 2 (shows '4' when input is '0123...')
  3,  // Logical 4 -> Physical position 3 (shows '5' when input is '0123...')
  4,  // Logical 5 -> Physical position 4 (shows '6' when input is '0123...')
  9,  // Logical 6 -> Physical position 9 (shows '7' when input is '0123...')
  11, // Logical 7 -> Physical position 11 (shows '0' when input is '0123...')
  10, // Logical 8 -> Physical position 10 (shows '9' when input is '0123...')
  8,  // Logical 9 -> Physical position 8 (unused in your test)
  7,  // Logical 10 -> Physical position 7 (unused in your test)
  5   // Logical 11 -> Physical position 5 (unused in your test)
};

// Alternative mapping - uncomment and adjust if above doesn't work
/*
const uint8_t DIGIT_MAP[12] = {
  // If the display is wired in a different sequence, adjust here
  // This is for when panels are wired out of order
  9, 6, 0, 1, 2, 3, 4, 5, 11, 10, 7, 8
};
*/

// ============================================================================
// SEGMENT PATTERNS (user-specified, DO NOT CHANGE)
// Bit order: DP,G,F,E,D,C,B,A
// ============================================================================
const uint8_t segPatterns[17] = {
#define SER_DIG   D4   // Digit serial data
#define RCLK_DIG  D5   // Digit latch
#define SRCLK_DIG D6   // Digit shift clock
 }
bool ACTIVE_HIGH = true; // true = transistor ON when HIGH, false = ON when LOW

void shiftOutDigits(uint16_t data) {
  digitalWrite(RCLK_DIG, LOW);
  for (int i = 15; i >= 0; i--) {
    digitalWrite(SRCLK_DIG, LOW);
    digitalWrite(SER_DIG, (data >> i) & 0x01);
    digitalWrite(SRCLK_DIG, HIGH);
  }
  digitalWrite(RCLK_DIG, HIGH);
}

void setup() {
  pinMode(SER_DIG, OUTPUT);
  pinMode(RCLK_DIG, OUTPUT);
  pinMode(SRCLK_DIG, OUTPUT);
}

void loop() {
  for (int d = 0; d < 12; d++) {
    uint16_t mask = (1 << d);
    if (!ACTIVE_HIGH) mask = ~mask;
    shiftOutDigits(mask);
    delay(200);
  }
}

};

// ============================================================================
// GLOBAL STATE
// ============================================================================
uint8_t displayValue[DIGIT_COUNT] = {16}; // Initialize with blanks
uint8_t currentDigit = 0;

String scrollBuffer = "";   
int scrollIndex = 0;        
unsigned long lastDigitRefresh = 0;
unsigned long lastScroll = 0;

// Debug mode flag
bool debugMode = false;

// ============================================================================
// FUNCTION PROTOTYPES
// ============================================================================
void shiftOutChain(uint32_t data, uint8_t bits, uint8_t serPin, uint8_t srclkPin, uint8_t rclkPin);
void displayDigit(uint8_t digitIndex, uint8_t value);
void refreshNextDigit();
void processSerialInput();
void updateDisplayFromInput(String input);
void updateScrollWindow();
int charToSegIndex(char c);
void testDigitMapping();
void printCurrentDisplay();

// ============================================================================
// SETUP
// ============================================================================
void setup() {
  Serial.begin(SERIAL_BAUD_RATE);
  Serial.println(F("\n==========================================="));
  Serial.println(F("12-Digit 7-Segment Display (With Remapping)"));
  Serial.println(F("Commands:"));
  Serial.println(F("  Text/numbers: Display on screen"));
  Serial.println(F("  TEST: Test digit mapping"));
  Serial.println(F("  DEBUG: Toggle debug mode"));
  Serial.println(F("  CLEAR: Clear display"));
  Serial.println(F("===========================================\n"));

  pinMode(SER_SEG, OUTPUT);
  pinMode(RCLK_SEG, OUTPUT);
  pinMode(SRCLK_SEG, OUTPUT);

  pinMode(SER_DIG, OUTPUT);
  pinMode(RCLK_DIG, OUTPUT);
  pinMode(SRCLK_DIG, OUTPUT);

  // Clear display
  for (uint8_t i = 0; i < DIGIT_COUNT; i++) {
    displayValue[i] = 16; // blank
  }

  lastDigitRefresh = micros();
  lastScroll = millis();
  
  // Run initial test to verify mapping
  Serial.println(F("Testing digit mapping..."));
  delay(500);
  testDigitMapping();
}

// ============================================================================
// MAIN LOOP
// ============================================================================
void loop() {
  processSerialInput();
  refreshNextDigit();

  if (scrollBuffer.length() > DIGIT_COUNT) {
    unsigned long now = millis();
    if (now - lastScroll >= SCROLL_INTERVAL_MS) {
      scrollIndex++;
      if (scrollIndex > scrollBuffer.length()) scrollIndex = 0;
      updateScrollWindow();
      lastScroll = now;
    }
  }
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

// Display a single digit with remapping
void displayDigit(uint8_t logicalIndex, uint8_t value) {
  // Apply remapping: convert logical position to physical position
  uint8_t physicalIndex = DIGIT_MAP[logicalIndex];
  
  if (debugMode) {
    Serial.print(F("Displaying value "));
    Serial.print(value);
    Serial.print(F(" at logical pos "));
    Serial.print(logicalIndex);
    Serial.print(F(" -> physical pos "));
    Serial.println(physicalIndex);
  }
  
  // Send segment pattern
  shiftOutChain(segPatterns[value], 8, SER_SEG, SRCLK_SEG, RCLK_SEG);

  // Send digit selection using PHYSICAL position
  uint16_t digitMask = ~(1 << physicalIndex);
  shiftOutChain(digitMask, 16, SER_DIG, SRCLK_DIG, RCLK_DIG);
}

// Refresh multiplexing
void refreshNextDigit() {
  unsigned long now = micros();
  if (now - lastDigitRefresh >= DIGIT_REFRESH_US) {
    displayDigit(currentDigit, displayValue[currentDigit]);
    currentDigit++;
    if (currentDigit >= DIGIT_COUNT) currentDigit = 0;
    lastDigitRefresh = now;
  }
}

// Serial input processing
void processSerialInput() {
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    input.trim();
    
    if (input.length() == 0) return;
    
    // Convert to uppercase for command checking
    String upperInput = input;
    upperInput.toUpperCase();
    
    // Check for commands
    if (upperInput == "TEST") {
      testDigitMapping();
    } else if (upperInput == "DEBUG") {
      debugMode = !debugMode;
      Serial.print(F("Debug mode: "));
      Serial.println(debugMode ? "ON" : "OFF");
    } else if (upperInput == "CLEAR") {
      for (uint8_t i = 0; i < DIGIT_COUNT; i++) {
        displayValue[i] = 16; // blank
      }
      scrollBuffer = "";
      Serial.println(F("Display cleared"));
    } else {
      updateDisplayFromInput(input);
    }
  }
}

// Update display buffer from string
void updateDisplayFromInput(String input) {
  scrollBuffer = input;
  scrollIndex = 0;

  if (scrollBuffer.length() <= DIGIT_COUNT) {
    // Clear display first
    for (uint8_t i = 0; i < DIGIT_COUNT; i++) displayValue[i] = 16;

    // Right-align the text
    uint8_t startPos = DIGIT_COUNT - scrollBuffer.length();
    for (uint8_t i = 0; i < scrollBuffer.length(); i++) {
      int idx = charToSegIndex(scrollBuffer.charAt(i));
      if (idx >= 0) displayValue[startPos + i] = idx;
    }
  } else {
    updateScrollWindow();
  }

  Serial.print(F("Displaying: "));
  Serial.println(scrollBuffer);
  
  if (debugMode) {
    printCurrentDisplay();
  }
}

// Scroll window update
void updateScrollWindow() {
  for (uint8_t i = 0; i < DIGIT_COUNT; i++) displayValue[i] = 16;

  for (uint8_t i = 0; i < DIGIT_COUNT; i++) {
    int bufIndex = scrollIndex + i;
    if (bufIndex < scrollBuffer.length()) {
      int idx = charToSegIndex(scrollBuffer.charAt(bufIndex));
      if (idx >= 0) displayValue[i] = idx;
    }
  }
}

// Convert char to index in segPatterns
int charToSegIndex(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
  if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
  if (c == ' ') return 16; // blank
  return -1;
}

// Test digit mapping - displays each position sequentially
void testDigitMapping() {
  Serial.println(F("\n=== DIGIT MAPPING TEST ==="));
  Serial.println(F("Displaying 0-9,A,B on positions 0-11..."));
  Serial.println(F("Watch your physical display to see where each appears"));
  
  // First, show all positions with their index
  for (uint8_t i = 0; i < DIGIT_COUNT; i++) {
    // Clear display
    for (uint8_t j = 0; j < DIGIT_COUNT; j++) {
      displayValue[j] = 16; // blank
    }
    
    // Show the hex digit for this position
    if (i < 10) {
      displayValue[i] = i; // 0-9
    } else {
      displayValue[i] = 10 + (i - 10); // A, B
    }
    
    Serial.print(F("Position "));
    Serial.print(i);
    Serial.print(F(" showing: "));
    if (i < 10) {
      Serial.println(i);
    } else {
      Serial.println((char)('A' + (i - 10)));
    }
    
    delay(500); // Hold for half second
  }
  
  // Now show all at once
  Serial.println(F("\nShowing all positions: 0123456789AB"));
  for (uint8_t i = 0; i < DIGIT_COUNT; i++) {
    if (i < 10) {
      displayValue[i] = i; // 0-9
    } else {
      displayValue[i] = 10 + (i - 10); // A, B
    }
  }
  
  delay(2000);
  
  // Clear
  for (uint8_t i = 0; i < DIGIT_COUNT; i++) {
    displayValue[i] = 16; // blank
  }
  
  Serial.println(F("Test complete. If digits appear in wrong positions,"));
  Serial.println(F("adjust the DIGIT_MAP array in the code.\n"));
}

// Debug: print current display buffer
void printCurrentDisplay() {
  Serial.print(F("Display buffer: ["));
  for (uint8_t i = 0; i < DIGIT_COUNT; i++) {
    if (displayValue[i] < 10) {
      Serial.print(displayValue[i]);
    } else if (displayValue[i] < 16) {
      Serial.print((char)('A' + (displayValue[i] - 10)));
    } else {
      Serial.print('_');
    }
    if (i < DIGIT_COUNT - 1) Serial.print(',');
  }
  Serial.println(']');
}
