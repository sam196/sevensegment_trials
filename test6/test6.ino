/**
 * Multi-Digit 7-Segment Display Driver
 * 
 * Hardware: ESP8266 + 74HC595 shift registers
 * Display: Common cathode 7-segment displays (10 digits)
 * 
 * Multiplexing: 250µs per digit = 4kHz digit rate
 * User can input numbers via Serial Monitor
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

const uint8_t DIGIT_COUNT = 10;              // Total number of digits
const unsigned long DIGIT_REFRESH_US = 250;  // Time per digit (microseconds)
const unsigned long SERIAL_BAUD_RATE = 115200; // Serial communication speed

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

// Display buffer - initially shows all 0s
uint8_t displayValue[DIGIT_COUNT] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
uint8_t currentDigit = 0;                  // Current digit being displayed (0-9)
unsigned long lastDigitRefresh = 0;        // Last time digit was refreshed (micros)

// ============================================================================
// FUNCTION PROTOTYPES
// ============================================================================

void shiftOutChain(uint32_t data, uint8_t bits, uint8_t serPin, uint8_t srclkPin, uint8_t rclkPin);
void displayDigit(uint8_t digitIndex, uint8_t value);
void refreshNextDigit();
void processSerialInput();
void updateDisplayFromInput(String input);

// ============================================================================
// SETUP
// ============================================================================

void setup() {
  // Initialize serial communication
  Serial.begin(SERIAL_BAUD_RATE);
  Serial.println("7-Segment Display Ready!");
  Serial.println("Enter up to 10 digits to display:");
  
  // Configure segment shift register pins
  pinMode(SER_SEG, OUTPUT);
  pinMode(RCLK_SEG, OUTPUT);
  pinMode(SRCLK_SEG, OUTPUT);
  
  // Configure digit shift register pins
  pinMode(SER_DIG, OUTPUT);
  pinMode(RCLK_DIG, OUTPUT);
  pinMode(SRCLK_DIG, OUTPUT);
  
  // Initialize timing
  lastDigitRefresh = micros();
}

// ============================================================================
// MAIN LOOP
// ============================================================================

void loop() {
  processSerialInput();
  refreshNextDigit();
}

// ============================================================================
// HELPER FUNCTIONS
// ============================================================================

/**
 * Shift out data to a chain of shift registers
 * 
 * @param data - Data to shift out (up to 32 bits)
 * @param bits - Number of bits to shift
 * @param serPin - Serial data pin
 * @param srclkPin - Shift register clock pin
 * @param rclkPin - Register clock (latch) pin
 */
void shiftOutChain(uint32_t data, uint8_t bits, uint8_t serPin, uint8_t srclkPin, uint8_t rclkPin) {
  // Prepare to shift data
  digitalWrite(rclkPin, LOW);
  
  // Shift out bits MSB first
  for (int8_t i = bits - 1; i >= 0; i--) {
    digitalWrite(srclkPin, LOW);
    digitalWrite(serPin, (data >> i) & 0x01);
    digitalWrite(srclkPin, HIGH);
  }
  
  // Latch the data to output pins
  digitalWrite(rclkPin, HIGH);
}

/**
 * Display a specific value on a specific digit
 * 
 * @param digitIndex - Which digit to activate (0 to DIGIT_COUNT-1)
 * @param value - Number to display (0-9)
 */
void displayDigit(uint8_t digitIndex, uint8_t value) {
  // Send segment pattern for the number
  shiftOutChain(segPatterns[value], 8, SER_SEG, SRCLK_SEG, RCLK_SEG);
  
  // Enable only the specified digit (active LOW for common cathode driver)
  // Invert the bit position so only one digit is enabled
  uint32_t digitMask = ~(1UL << digitIndex);
  shiftOutChain(digitMask, 16, SER_DIG, SRCLK_DIG, RCLK_DIG);
}

/**
 * Refresh the next digit in the multiplexing sequence
 * Displays the current contents of displayValue array
 */
void refreshNextDigit() {
  unsigned long now = micros();
  
  // Check if it's time to refresh the next digit
  if (now - lastDigitRefresh >= DIGIT_REFRESH_US) {
    // Display the corresponding digit from the display buffer
    displayDigit(currentDigit, displayValue[currentDigit]);
    
    // Move to next digit
    currentDigit++;
    if (currentDigit >= DIGIT_COUNT) {
      currentDigit = 0;
    }
    
    lastDigitRefresh = now;
  }
}

/**
 * Check for and process serial input from user
 * Reads numbers typed in Serial Monitor and updates display
 */
void processSerialInput() {
  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    input.trim(); // Remove whitespace
    
    if (input.length() > 0) {
      updateDisplayFromInput(input);
    }
  }
}

/**
 * Update the display buffer with user input
 * @param input - String containing digits to display
 */
void updateDisplayFromInput(String input) {
  // Clear display buffer first
  for (uint8_t i = 0; i < DIGIT_COUNT; i++) {
    displayValue[i] = 0;
  }
  
  // Fill display buffer with input digits (right-aligned)
  uint8_t inputLength = input.length();
  if (inputLength > DIGIT_COUNT) {
    inputLength = DIGIT_COUNT; // Limit to display size
  }
  
  uint8_t startPos = DIGIT_COUNT - inputLength;
  
  for (uint8_t i = 0; i < inputLength; i++) {
    char c = input.charAt(i);
    // Only process digit characters
    if (c >= '0' && c <= '9') {
      displayValue[startPos + i] = c - '0';
    }
  }
  
  Serial.print("Displaying: ");
  Serial.println(input);
}
