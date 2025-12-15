#define DATA_PIN  D7
#define CLOCK_PIN D5
#define LATCH_PIN D1

// Number of 74HC595s in chain
#define NUM_SHIFT_REGS 6   // 1 for segments + 5 for digit selection
#define NUM_DIGITS    12   // for now, 12 digits

// Segment bit patterns (as before)
const uint8_t SEG_PAT[10] = {
  0b00111111, // 0
  0b00000110, // 1
  0b01011011, // 2
  0b01001111, // 3
  0b01100110, // 4
  0b01101101, // 5
  0b01111101, // 6
  0b00000111, // 7
  0b01111111, // 8
  0b01101111  // 9
};

void shiftOutAll(uint8_t bytes[]) {
  digitalWrite(LATCH_PIN, LOW);
  for (int i = NUM_SHIFT_REGS-1; i >= 0; i--) {
    shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, bytes[i]);
  }
  digitalWrite(LATCH_PIN, HIGH);
}

void displayDigit(int digitIndex, int value) {
  uint8_t data[NUM_SHIFT_REGS] = {0};

  // segments (U1 is byte 0 here, but shifted last)
  data[0] = ~SEG_PAT[value];   // invert for CA

  // digit select (U2..U6 are bytes 1..5)
  int reg = (digitIndex / 8) + 1;     // which shift register (1..5)
  int bit = digitIndex % 8;
  data[reg] = ~(1 << bit);    // active LOW for PNP

  shiftOutAll(data);
}

void loop() {
  static int number = 123456789;
  char buf[16];
  snprintf(buf, sizeof(buf), "%012d", number); // 12 digits padded

  for (int i=0; i<NUM_DIGITS; i++) {
    int digitVal = buf[i] - '0';
    displayDigit(i, digitVal);
    delayMicroseconds(2000);
  }
}
