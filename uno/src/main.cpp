#include <Arduino.h>
#include <Servo.h>
#include <Wire.h>

String receivedData = "";
bool readyToReply = false;
bool running = false;
unsigned long stepStartTime = 0;
int currentSequence = -1;
int currentStep = 0;

struct ServoAction {
  int index;
  int delayMs;
};

const int NUM_SERVOS = 8;
const int NUM_SEQUENCES = 10;
const int SEQ_LENGTH = NUM_SERVOS;

Servo servos[NUM_SERVOS];
const int servoPins[NUM_SERVOS]   = {3, 4, 5, 6, 7, 8, 9, 10};
const int buttonPins[NUM_SERVOS]  = {A0, A1, A2, A3, 11, 12, 13, 2};
int degrees[NUM_SERVOS] = {0};

ServoAction sequences[NUM_SEQUENCES][SEQ_LENGTH] = {
  { {1, 1800}, {3, 3200}, {5, 2500}, {0, 1600}, {7, 3400}, {6, 1700}, {2, 2000}, {4, 1500} },
  { {6, 2200}, {2, 1700}, {3, 3500}, {0, 2400}, {5, 1800}, {1, 2900}, {4, 1600}, {7, 2000} },
  { {5, 2000}, {1, 1500}, {6, 3000}, {2, 1900}, {3, 2500}, {0, 3300}, {4, 2400}, {7, 2300} },
  { {7, 1900}, {0, 3100}, {1, 2000}, {3, 1800}, {4, 2700}, {5, 1500}, {6, 2600}, {2, 3200} },
  { {3, 1600}, {2, 2800}, {6, 1800}, {0, 3500}, {1, 2400}, {5, 1900}, {7, 1500}, {4, 2300} },
  { {0, 2100}, {6, 1700}, {5, 2500}, {3, 3300}, {2, 1600}, {4, 1900}, {1, 2600}, {7, 3000} },
  { {4, 1500}, {1, 2800}, {3, 2100}, {6, 1900}, {2, 1700}, {7, 2400}, {5, 1600}, {0, 3500} },
  { {1, 2300}, {5, 1700}, {0, 1800}, {3, 3000}, {7, 1500}, {6, 2200}, {2, 2500}, {4, 1900} },
  { {2, 2100}, {4, 3300}, {1, 2600}, {6, 1800}, {0, 2400}, {5, 3000}, {3, 2000}, {7, 2200} },
  { {6, 1900}, {0, 1500}, {2, 3000}, {5, 1700}, {3, 2500}, {4, 3100}, {1, 1800}, {7, 2700} }
};

void receiveEvent(int bytes) {
  receivedData = "";
  while (Wire.available()) {
    char c = Wire.read();
    receivedData += c;
  }
}

void requestEvent() {
  if (readyToReply) {
    const char* reply = "finish@<<!";
    Wire.write(reply, 10);  // exactly 10 bytes
    Serial.println("Sending to ESP32: finish@<<!");
    readyToReply = false;
  } else {
    const char* empty = "          ";  // 10 spaces
    Wire.write(empty, 10);
  }
}

void setup() {
  Wire.begin(8);  // I2C slave addr
  Wire.onReceive(receiveEvent);
  Wire.onRequest(requestEvent);
  Serial.begin(9600);

  for (int i = 0; i < NUM_SERVOS; i++) {
    pinMode(buttonPins[i], INPUT_PULLUP);
    servos[i].attach(servoPins[i]);
    servos[i].write(0);
  }
  Serial.println("UNO Slave ready.");
}

void loop() {
  // Handle button presses
  for (int i = 0; i < NUM_SERVOS; i++) {
    if (digitalRead(buttonPins[i]) == LOW && degrees[i] == 0) {
      degrees[i] = 50;
      servos[i].write(50);
    }
  }

  // Start sequence if command received
  if (receivedData == "start!>>?" && !running) {
    running = true;
    receivedData = "";
    currentSequence = random(NUM_SEQUENCES);
    currentStep = 0;
    stepStartTime = millis();
    Serial.print("Running Sequence: ");
    Serial.println(currentSequence);
  }

  // Run sequence non-blocking
  if (running && currentSequence >= 0) {
    unsigned long now = millis();
    if (currentStep < SEQ_LENGTH) {
      if (now - stepStartTime >= (unsigned long)sequences[currentSequence][currentStep].delayMs) {
        int idx = sequences[currentSequence][currentStep].index;
        degrees[idx] = 0;
        servos[idx].write(0);
        Serial.print(currentStep);
        Serial.print(". Released Servo: ");
        Serial.println(idx);
        currentStep++;
        stepStartTime = now;
      }
    } else {
      // Sequence finished
      for (int i = 0; i < NUM_SERVOS; i++) {
        degrees[i] = 0;
        servos[i].write(0);
      }
      readyToReply = true;     // tell ESP32 "finish"
      running = false;
      currentSequence = -1;
      Serial.println("Sequence finished, all servos reset.");
    }
  }
}