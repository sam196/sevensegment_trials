#define SER_SEG   D1
#define RCLK_SEG  D2
#define SRCLK_SEG D3

#define SER_DIG   D4
#define RCLK_DIG  D5
#define SRCLK_DIG D6

// Segment pattern for "8" (all segments ON, common-anode = active LOW)
const uint32_t seg8 = 0x00000000UL;  // 32 bits, all LOW = all segments ON

void shiftOutChain(uint32_t data, uint8_t bits, int SER, int SRCLK, int RCLK) {
  digitalWrite(RCLK, LOW);
  for (int i = bits - 1; i >= 0; i--) {
    digitalWrite(SRCLK, LOW);
    digitalWrite(SER, (data >> i) & 0x01);
    digitalWrite(SRCLK, HIGH);
  }
  digitalWrite(RCLK, HIGH);
}

void setup() {
  pinMode(SER_SEG, OUTPUT);
  pinMode(RCLK_SEG, OUTPUT);
  pinMode(SRCLK_SEG, OUTPUT);
  pinMode(SER_DIG, OUTPUT);
  pinMode(RCLK_DIG, OUTPUT);
  pinMode(SRCLK_DIG, OUTPUT);
}

void loop() {
  for (int d = 0; d < 12; d++) {
    // --- SEGMENTS ---
    shiftOutChain(seg8, 32, SER_SEG, SRCLK_SEG, RCLK_SEG);

    // --- DIGITS ---
    // all OFF
    uint16_t digitMask = 0xFFFF;    
    // only one ON (active LOW)
    digitMask &= ~(1 << d);        
    // keep only lower 16 bits (important!)
    digitMask &= 0xFFFF;           
    shiftOutChain(digitMask, 16, SER_DIG, SRCLK_DIG, RCLK_DIG);

    delay(300);
  }
}
