// Segment-walking diagnostic for ESP8266 + 6×74HC595
// Cycles through 12 digits, lights one segment (a–g + DP) at a time

#define SER_DIG   D4
#define RCLK_DIG  D5
#define SRCLK_DIG D6

#define SER_SEG   D0
#define RCLK_SEG  D2
#define SRCLK_SEG D7

int N_DIGITS = 12;   // only 12 digit positions
int N_SEGMENTS = 8;  // a,b,c,d,e,f,g,dp
int N_SEG_CHIPS = 4; // 4×74HC595 for segments

// Send pattern to all segment shift registers
void sendSegmentsRepeated(uint8_t pattern, int chips) {
  digitalWrite(RCLK_SEG, LOW);
  for (int i = 0; i < chips; i++) {
    shiftOut(SER_SEG, SRCLK_SEG, LSBFIRST, pattern);
  }
  digitalWrite(RCLK_SEG, HIGH);
}

// Send digit mask to digit chain (2×74HC595 = 16 bits, but we only use 12)
void send16(uint16_t v) {
  digitalWrite(RCLK_DIG, LOW);
  shiftOut(SER_DIG, SRCLK_DIG, MSBFIRST, (uint8_t)(v >> 8));
  shiftOut(SER_DIG, SRCLK_DIG, MSBFIRST, (uint8_t)(v & 0xFF));
  digitalWrite(RCLK_DIG, HIGH);
}

void setup() {
  pinMode(SER_DIG, OUTPUT);
  pinMode(RCLK_DIG, OUTPUT);
  pinMode(SRCLK_DIG, OUTPUT);
  pinMode(SER_SEG, OUTPUT);
  pinMode(RCLK_SEG, OUTPUT);
  pinMode(SRCLK_SEG, OUTPUT);

  Serial.begin(115200);
  Serial.println("Segment-walking diagnostic (12 digits, 4×segment chips)");
}

void loop() {
  for (int d = 0; d < N_DIGITS; d++) {
    uint16_t mask = (uint16_t)(1u << d);
    send16(mask);

    for (int s = 0; s < N_SEGMENTS; s++) {
      uint8_t segPattern = ~(1u << s);  // active HIGH assumed; flip if active LOW
      sendSegmentsRepeated(segPattern, N_SEG_CHIPS);

      Serial.print("Digit ");
      Serial.print(d);
      Serial.print(" Segment ");
      Serial.println(s);

      delay(700);
    }

    sendSegmentsRepeated(0xFF, N_SEG_CHIPS); // blank all
    delay(500);
  }
}
