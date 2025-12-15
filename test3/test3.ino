#define SER_SEG   D1
#define RCLK_SEG  D2
#define SRCLK_SEG D3
#define SER_DIG   D4
#define RCLK_DIG  D5
#define SRCLK_DIG D6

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

void shiftOutChain(uint32_t data, uint8_t bits, int SER, int SRCLK, int RCLK) {
  digitalWrite(RCLK, LOW);
  for (int i = bits - 1; i >= 0; i--) {
    digitalWrite(SRCLK, LOW);
    digitalWrite(SER, (data >> i) & 0x01);
    digitalWrite(SRCLK, HIGH);
  }
  digitalWrite(RCLK, HIGH);
}

// Multiplexing variables
int currentDigit = 0;
int currentNumber = 1;
unsigned long lastNumberChange = 0;
const unsigned long numberInterval = 1000; // 1 second per number
unsigned long lastRefresh = 0;
const unsigned long refreshInterval = 250; // 250 µs per digit

void setup() {
  pinMode(SER_SEG, OUTPUT);
  pinMode(RCLK_SEG, OUTPUT);
  pinMode(SRCLK_SEG, OUTPUT);
  pinMode(SER_DIG, OUTPUT);
  pinMode(RCLK_DIG, OUTPUT);
  pinMode(SRCLK_DIG, OUTPUT);
}

void loop() {
  unsigned long now = micros();

  // Change number every 1 second
  if (millis() - lastNumberChange >= numberInterval) {
    currentNumber++;
    if (currentNumber > 9) currentNumber = 1;
    lastNumberChange = millis();
  }

  // Refresh digit every refreshInterval µs
  if (now - lastRefresh >= refreshInterval) {
    lastRefresh = now;

    // Display current number on the current digit
    shiftOutChain(segPatterns[currentNumber], 8, SER_SEG, SRCLK_SEG, RCLK_SEG);
    shiftOutChain(~(1UL << currentDigit), 16, SER_DIG, SRCLK_DIG, RCLK_DIG);

    // Move to next digit
    currentDigit++;
    if (currentDigit >= 48) currentDigit = 0;
  }
}
