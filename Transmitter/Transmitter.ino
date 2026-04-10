/*
 * Gesture car, hand controller
 * Reads the tilt of an MPU6050 and sends a direction and speed ten times a second.
 */
#include <Wire.h>
#include <MPU6050.h>
#include <SoftwareSerial.h>
#include "link.h"

const float DEAD_ZONE_DEG = 20;   // hold it roughly level to stop
const float FULL_SPEED_DEG = 50;
const byte MIN_SPEED = 110;       // slow, but enough to turn the wheels

MPU6050 mpu;
SoftwareSerial radio(2, 3);  // RX unused, TX on pin 3 to the transmitter's DATA pin

byte speedFor(float degrees) {
  const float amount = constrain((degrees - DEAD_ZONE_DEG) / (FULL_SPEED_DEG - DEAD_ZONE_DEG), 0.0, 1.0);
  return MIN_SPEED + (byte)(amount * (255 - MIN_SPEED));
}

DriveCommand readGesture() {
  int16_t ax, ay, az;
  mpu.getAcceleration(&ax, &ay, &az);
  const float x = ax, y = ay, z = az;
  const float forward = atan2(y, sqrt(x * x + z * z)) * RAD_TO_DEG;
  const float left = atan2(x, sqrt(y * y + z * z)) * RAD_TO_DEG;

  if (max(fabs(forward), fabs(left)) < DEAD_ZONE_DEG) return {'S', 0};
  if (fabs(forward) >= fabs(left)) return {forward > 0 ? 'F' : 'B', speedFor(fabs(forward))};
  return {left > 0 ? 'L' : 'R', speedFor(fabs(left))};
}

void sendCommand(const DriveCommand &command) {
  radio.write(LINK_PREAMBLE);  // lets the receiver settle on the signal
  radio.write(LINK_PREAMBLE);
  radio.write(LINK_START);
  radio.write((uint8_t)command.direction);
  radio.write(command.speed);
  radio.write(linkChecksum(command.direction, command.speed));
}

void setup() {
  Serial.begin(9600);
  radio.begin(LINK_BAUD);
  Wire.begin();
  mpu.initialize();
  if (!mpu.testConnection()) Serial.println(F("Unexpected MPU6050 ID. Clones do this. If nothing moves, check the wiring."));
}

void loop() {
  static char lastDirection = 0;
  const DriveCommand command = readGesture();
  sendCommand(command);
  if (command.direction != lastDirection) {
    lastDirection = command.direction;
    Serial.println(command.direction);
  }
  delay(50);  // sending takes about 50 ms at 1200 baud
}
