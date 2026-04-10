// The radio message shared by the hand controller and the car.
// Keep the copies in Transmitter/ and Receiver/ identical.
#pragma once
#include <stdint.h>

// Cheap 433 MHz modules turn noise into random bytes, so every message has a
// start marker and a checksum. Anything damaged is dropped.
constexpr long LINK_BAUD = 1200;
constexpr uint8_t LINK_PREAMBLE = 0x55, LINK_START = 0xF0;

struct DriveCommand {
  char direction;  // F, B, L, R or S
  uint8_t speed;   // 0-255
};

inline uint8_t linkChecksum(uint8_t direction, uint8_t speed) {
  return 0xA5 ^ direction ^ speed;
}

inline bool linkDirectionValid(uint8_t direction) {
  return direction == 'F' || direction == 'B' || direction == 'L' || direction == 'R' || direction == 'S';
}

// Feed it one byte at a time. Returns true when a complete, undamaged command has arrived.
class LinkReader {
 public:
  bool read(uint8_t value, DriveCommand &command) {
    if (position == 0) {
      if (value == LINK_START) position = 1;
      return false;
    }
    if (position < 3) {
      body[position++ - 1] = value;
      return false;
    }
    position = 0;
    if (value != linkChecksum(body[0], body[1]) || !linkDirectionValid(body[0])) return false;
    command.direction = (char)body[0];
    command.speed = body[1];
    return true;
  }

 private:
  uint8_t position = 0;
  uint8_t body[2] = {0, 0};
};
