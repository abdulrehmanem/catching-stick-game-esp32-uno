#include <Arduino.h>
#include <Wire.h>

#define SLAVE_ADDR 0x08  // Arduino Uno I2C address

// Button & relay
const int startButtonPin = 27;
const int startRelayPin  = 26;

// Shift register pins
const int dataPin  = 33;  // DS
const int clockPin = 32;  // SHCP
const int latchPin = 25;  // STCP

// Digit to segment mapping (common anode, 0bDPgfedcba)
const byte digitMap[10] = {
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

// ---------------- State Machine ----------------
enum State { IDLE, COUNTDOWN, WAITING, FINISHED, TIMEOUT };
State currentState = IDLE;

unsigned long stateStartTime = 0;
unsigned long lastCheckTime = 0;
int countdownNumber = 0;

String receivedData = "";

// ---------------- Functions ----------------
void reply_of_slave() {
  receivedData = "";
  Wire.requestFrom(SLAVE_ADDR, 10);  // 🔑 request exactly 10 bytes

  while (Wire.available()) {
    char c = Wire.read();
    receivedData += c;
  }

  receivedData.trim(); // remove spaces

  if (receivedData.length() > 0) {
    Serial.print("Received from Uno: ");
    Serial.println(receivedData);
  }
}

void command_to_slave(const String &sendData) {
  Wire.beginTransmission(SLAVE_ADDR);
  Wire.write(sendData.c_str());
  Wire.endTransmission();

  Serial.print("Sending to Uno: ");
  Serial.println(sendData);
}

void showDigit(int num) {
  digitalWrite(latchPin, LOW);
  shiftOut(dataPin, clockPin, MSBFIRST, digitMap[num]);
  digitalWrite(latchPin, HIGH);
}

void clearDisplay() {
  digitalWrite(latchPin, LOW);
  shiftOut(dataPin, clockPin, MSBFIRST, 0b00000000);
  digitalWrite(latchPin, HIGH);
}

// ---------------- Setup ----------------
void setup() {
  Wire.begin(21, 22);   // ESP32 SDA=21, SCL=22
  Serial.begin(9600);

  pinMode(startButtonPin, INPUT_PULLUP);
  pinMode(startRelayPin, OUTPUT);
  digitalWrite(startRelayPin, HIGH); // Relay OFF initially

  pinMode(dataPin, OUTPUT);
  pinMode(clockPin, OUTPUT);
  pinMode(latchPin, OUTPUT);

  showDigit(0);  // Show 0 at startup
  Serial.println("ESP32 Master ready.");
}

// ---------------- Main Loop ----------------
void loop() {
  switch (currentState) {
    case IDLE:
      if (digitalRead(startButtonPin) == LOW) {
        Serial.println("Button pressed");
        delay(50); // debounce

        digitalWrite(startRelayPin, LOW); // Relay ON
        countdownNumber = 3;
        showDigit(countdownNumber);
        stateStartTime = millis();
        currentState = COUNTDOWN;
      }
      break;

    case COUNTDOWN:
      if (millis() - stateStartTime >= 1000) {
        stateStartTime = millis();
        countdownNumber--;

        if (countdownNumber >= 0) {
          showDigit(countdownNumber);
        }

        if (countdownNumber < 0) {
          clearDisplay();
          command_to_slave("start!>>?"); // Tell Uno to start
          stateStartTime = millis();
          lastCheckTime = 0;
          currentState = WAITING;
        }
      }
      break;

    case WAITING:
      // Poll UNO every 200ms
      if (millis() - lastCheckTime >= 200) {
        lastCheckTime = millis();
        reply_of_slave();

        if (receivedData.equals("finish@<<!")) {
          Serial.println("✅ Sequence complete!");
          receivedData = "";
          currentState = FINISHED;
        }
      }

      // Timeout after 32 seconds
      if (millis() - stateStartTime > 32000) {
        Serial.println("⏱ Timeout: No finish from UNO.");
        receivedData = "";
        currentState = TIMEOUT;
      }
      break;

    case FINISHED:
    case TIMEOUT:
      if (digitalRead(startButtonPin) == HIGH) {
        digitalWrite(startRelayPin, HIGH); // Relay OFF
        showDigit(0);
        currentState = IDLE;
      }
      break;
  }
}