#define SER_SEG   D1
#define RCLK_SEG  D2
#define SRCLK_SEG D3
#define SER_DIG   D4
#define RCLK_DIG  D5
#define SRCLK_DIG D6

// Common Anode - segments active LOW
const uint8_t segPatterns[10] = {
  0b10000001, // 0: a,b,c,d,e,f
  0b11110011, // 1: b,c
  0b01001001, // 2: a,b,d,e,g
  0b01100001, // 3: a,b,c,d,g
  0b00110011, // 4: f,g,b,c
  0b00100101, // 5: a,f,g,c,d
  0b00000101, // 6: a,f,g,e,d,c
  0b11110001, // 7: a,b,c
  0b00000001, // 8: all segments
  0b00100001  // 9: a,b,c,d,f,g
};

// Function to shift out data to a chain of 74HC595s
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
  while (true) { // Infinite loop
    for (int num = 1; num <= 9; num++) {   // Numbers 1 to 9
      // Send the segment pattern for the current number
      shiftOutChain(segPatterns[num], 8, SER_SEG, SRCLK_SEG, RCLK_SEG);

      // Activate all 12 digits at once
      shiftOutChain(0x0FFF, 16, SER_DIG, SRCLK_DIG, RCLK_DIG);

      delay(1000);  // Show each number for 1 second
    }
  }
}
