/*
 * Gesture car, vehicle
 * Drives an L298N from radio commands and stops when the signal is lost.
 */
#include <SoftwareSerial.h>
#include "link.h"

const byte IN1 = 4, IN2 = 5, IN3 = 6, IN4 = 7;
const byte ENA = 9, ENB = 10;  // optional: remove the L298N jumpers to get speed control
const unsigned long SIGNAL_LOST_MS = 500;

SoftwareSerial radio(2, 3);  // RX on pin 2 from the receiver's DATA pin, TX unused
LinkReader reader;
unsigned long lastCommand = 0;
char direction = 'S';

// Each side is 1 (forward), -1 (backward) or 0 (stop).
void drive(int left, int right, byte speed) {
  digitalWrite(IN1, left > 0);
  digitalWrite(IN2, left < 0);
  digitalWrite(IN3, right > 0);
  digitalWrite(IN4, right < 0);
  analogWrite(ENA, left ? speed : 0);
  analogWrite(ENB, right ? speed : 0);
}

void apply(const DriveCommand &command) {
  if (command.direction != direction) Serial.println(command.direction);
  direction = command.direction;
  switch (direction) {
    case 'F': drive(1, 1, command.speed); break;
    case 'B': drive(-1, -1, command.speed); break;
    case 'L': drive(-1, 1, command.speed); break;
    case 'R': drive(1, -1, command.speed); break;
    default: drive(0, 0, 0);
  }
}

void setup() {
  Serial.begin(9600);
  radio.begin(LINK_BAUD);
  const byte outputs[] = {IN1, IN2, IN3, IN4, ENA, ENB};
  for (byte pin : outputs) pinMode(pin, OUTPUT);
  drive(0, 0, 0);
}

void loop() {
  DriveCommand command;
  while (radio.available()) {
    if (reader.read(radio.read(), command)) {
      lastCommand = millis();
      apply(command);
    }
  }
  if (direction != 'S' && millis() - lastCommand > SIGNAL_LOST_MS) {
    Serial.println(F("Signal lost. Stopped."));
    apply({'S', 0});
  }
}
