#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <NTPClient.h>
#include <WiFiUdp.h>

// ============================================
// PIN CONFIGURATION (3 × 74HC595 Setup)
// ============================================
#define DATA_PIN  D5  // SER   - Serial Data
#define CLOCK_PIN D7  // SRCLK - Shift Register Clock
#define LATCH_PIN D6  // RCLK  - Storage Register Clock (Latch)

// ============================================
// WIFI CONFIGURATION - CHANGE THESE!
// ============================================
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// ============================================
// DISPLAY CONFIGURATION
// ============================================
#define NUM_DIGITS 12
#define REFRESH_INTERVAL 1  // milliseconds per digit (1ms = 83Hz refresh rate)

// ============================================
// SEGMENT PATTERNS (COMMON ANODE - INVERTED!)
// ============================================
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
  0b11000111  // L (20)
};

#define CHAR_BLANK 16
#define CHAR_MINUS 17

// ============================================
// GLOBAL VARIABLES
// ============================================
uint8_t displayBuffer[NUM_DIGITS];
uint8_t currentDigit = 0;
unsigned long lastRefresh = 0;
uint8_t brightness = 100;

// NTP Client setup (UTC+3 for Kenya/Nairobi = 3 * 3600 seconds)
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", 10800, 60000); // 10800 = 3 hours in seconds

// ============================================
// FUNCTION PROTOTYPES
// ============================================
void updateDisplay();
void writeToRegisters(uint8_t segments, uint16_t digits);
void displayTime();
void displayDate();
void clearDisplay();
void setBrightness(uint8_t percent);

// ============================================
// SETUP
// ============================================
void setup() {
  // Initialize pins
  pinMode(DATA_PIN, OUTPUT);
  pinMode(CLOCK_PIN, OUTPUT);
  pinMode(LATCH_PIN, OUTPUT);
  
  // Clear shift registers
  digitalWrite(LATCH_PIN, LOW);
  digitalWrite(DATA_PIN, LOW);
  for (int i = 0; i < 3; i++) {
    shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, 0xFF);
  }
  digitalWrite(LATCH_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(LATCH_PIN, LOW);
  
  // Initialize serial
  Serial.begin(115200);
  Serial.println("\n=== 12-Digit Clock Display ===");
  
  // Clear display
  clearDisplay();
  writeToRegisters(0xFF, 0xFFFF);
  delay(50);
  
  // Connect to WiFi
  Serial.print("Connecting to WiFi");
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi Connected!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
    
    // Start NTP client
    timeClient.begin();
    timeClient.update();
    
    Serial.println("Clock synchronized!");
  } else {
    Serial.println("\nWiFi Failed - showing 00:00:00");
  }
  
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
  
  // Toggle between time and date every 5 seconds
  static unsigned long lastToggle = 0;
  static bool showTime = true;
  
  if (millis() - lastToggle >= 5000) {
    lastToggle = millis();
    showTime = !showTime;
    
    if (WiFi.status() == WL_CONNECTED) {
      timeClient.update();
    }
    
    if (showTime) {
      displayTime();
    } else {
      displayDate();
    }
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

void updateDisplay() {
  unsigned long now = micros();
  
  if (now - lastRefresh >= REFRESH_INTERVAL * 1000UL) {
    lastRefresh = now;
    
    // Shift digit position by 1 to correct rotation
    uint8_t physicalDigit = (currentDigit + 1) % NUM_DIGITS;
    
    // Get segment pattern for current digit
    uint8_t segments = SEGMENT_MAP[displayBuffer[currentDigit]];
    
    // Create digit selection bitmask
    uint16_t digitMask = ~(1 << physicalDigit);
    
    // Write to all three shift registers
    writeToRegisters(segments, digitMask);
    
    // Move to next digit
    currentDigit = (currentDigit + 1) % NUM_DIGITS;
  }
}

void writeToRegisters(uint8_t segments, uint16_t digits) {
  digitalWrite(LATCH_PIN, LOW);
  
  shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, (digits >> 8) & 0xFF);
  shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, digits & 0xFF);
  shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, segments);
  
  digitalWrite(LATCH_PIN, HIGH);
}

void displayTime() {
  clearDisplay();
  
  // Get current time
  int hours = timeClient.getHours();
  int minutes = timeClient.getMinutes();
  int seconds = timeClient.getSeconds();
  
  // Debug output
  Serial.print("Time: ");
  Serial.print(hours);
  Serial.print(":");
  Serial.print(minutes);
  Serial.print(":");
  Serial.println(seconds);
  
  // Format: HH-MM-SS
  displayBuffer[0] = hours / 10;
  displayBuffer[1] = hours % 10;
  displayBuffer[2] = CHAR_MINUS;
  
  displayBuffer[3] = minutes / 10;
  displayBuffer[4] = minutes % 10;
  displayBuffer[5] = CHAR_MINUS;
  
  displayBuffer[6] = seconds / 10;
  displayBuffer[7] = seconds % 10;
}

void displayDate() {
  clearDisplay();
  
  // Get current date (epoch time)
  unsigned long epochTime = timeClient.getEpochTime();
  
  // Debug output
  Serial.print("Epoch: ");
  Serial.println(epochTime);
  
  // Calculate date components
  int currentYear = 1970;
  int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  long days = epochTime / 86400;
  
  // Calculate year
  while (true) {
    int daysInYear = (currentYear % 4 == 0 && (currentYear % 100 != 0 || currentYear % 400 == 0)) ? 366 : 365;
    if (days >= daysInYear) {
      days -= daysInYear;
      currentYear++;
    } else {
      break;
    }
  }
  
  // Calculate month and day
  int currentMonth = 1;
  if (currentYear % 4 == 0 && (currentYear % 100 != 0 || currentYear % 400 == 0)) {
    daysInMonth[1] = 29;
  }
  
  while (days >= daysInMonth[currentMonth - 1]) {
    days -= daysInMonth[currentMonth - 1];
    currentMonth++;
  }
  int currentDay = days + 1;
  
  // Debug output
  Serial.print("Date: ");
  Serial.print(currentDay);
  Serial.print("/");
  Serial.print(currentMonth);
  Serial.print("/");
  Serial.println(currentYear);
  
  // Format: DD-MM-YYYY
  displayBuffer[0] = currentDay / 10;
  displayBuffer[1] = currentDay % 10;
  displayBuffer[2] = CHAR_MINUS;
  
  displayBuffer[3] = currentMonth / 10;
  displayBuffer[4] = currentMonth % 10;
  displayBuffer[5] = CHAR_MINUS;
  
  displayBuffer[6] = (currentYear / 1000) % 10;
  displayBuffer[7] = (currentYear / 100) % 10;
  displayBuffer[8] = (currentYear / 10) % 10;
  displayBuffer[9] = currentYear % 10;
}

void clearDisplay() {
  for (int i = 0; i < NUM_DIGITS; i++) {
    displayBuffer[i] = CHAR_BLANK;
  }
}

void setBrightness(uint8_t percent) {
  if (percent > 100) percent = 100;
  brightness = percent;
}
