// Segment-walk diagnostic for 12-digit 7-seg with 74HC595
// Lights one segment at a time so you can see wiring order.

#define SER_SEG   D0
#define RCLK_SEG  D2
#define SRCLK_SEG D7

#define SER_DIG   D4
#define RCLK_DIG  D5
#define SRCLK_DIG D6

bool ACTIVE_HIGH = true;   // true if segment=1 lights it, false if inverted
int N_DIGITS = 12;
int N_SEG_CHIPS = 2;       // try 2, 3, or 4 depending on your segment chain

// Send same byte to all segment chips
void sendSegmentsRepeated(uint8_t pattern, int chips) {
  uint8_t p = ACTIVE_HIGH ? pattern : ~pattern;
  digitalWrite(RCLK_SEG, LOW);
  for (int i = 0; i < chips; i++) {
    shiftOut(SER_SEG, SRCLK_SEG, LSBFIRST, p); // LSBFIRST for segment chain
  }
  digitalWrite(RCLK_SEG, HIGH);
}

// Send 16-bit mask to digit chain (your working method)
void send16(uint16_t v) {
  digitalWrite(RCLK_DIG, LOW);
  shiftOut(SER_DIG, SRCLK_DIG, MSBFIRST, (uint8_t)(v >> 8));
  shiftOut(SER_DIG, SRCLK_DIG, MSBFIRST, (uint8_t)(v & 0xFF));
  digitalWrite(RCLK_DIG, HIGH);
}

void digAllOff() {
  send16(0x0000);
}

void setup() {
  pinMode(SER_SEG, OUTPUT);
  pinMode(RCLK_SEG, OUTPUT);
  pinMode(SRCLK_SEG, OUTPUT);
  pinMode(SER_DIG, OUTPUT);
  pinMode(RCLK_DIG, OUTPUT);
  pinMode(SRCLK_DIG, OUTPUT);
  digAllOff();
}

void loop() {
  static int seg = 0;
  static int digit = 0;

  digAllOff();

  // Turn on current digit
  uint16_t digMask = (uint16_t)(1u << digit);
  send16(digMask);

  // Pattern: only one bit ON at position seg
  uint8_t pattern = (1 << seg);
  sendSegmentsRepeated(pattern, N_SEG_CHIPS);

  delay(800); // visible delay

  seg++;
  if (seg >= 8) { // Q1..Q8 = 8 outputs per 595
    seg = 0;
    digit++;
    if (digit >= N_DIGITS) digit = 0;
  }
}
