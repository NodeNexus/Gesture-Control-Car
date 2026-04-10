// Clean messages must arrive, damaged ones must not.
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
#include "../Transmitter/link.h"

static int failures = 0;
static void expect(bool ok, const char *what) {
  if (!ok) { failures++; std::printf("FAILED: %s\n", what); }
}
static std::vector<uint8_t> message(char d, uint8_t s) {
  return {LINK_PREAMBLE, LINK_PREAMBLE, LINK_START, (uint8_t)d, s, linkChecksum(d, s)};
}
static int feed(LinkReader &reader, const std::vector<uint8_t> &bytes, DriveCommand &out) {
  int count = 0;
  for (uint8_t b : bytes) count += reader.read(b, out);
  return count;
}
static std::string slurp(const char *path) {
  std::ifstream file(path, std::ios::binary);
  return {std::istreambuf_iterator<char>(file), {}};
}

int main() {
  for (char d : {'F', 'B', 'L', 'R', 'S'})
    for (int s = 0; s < 256; s++) {
      LinkReader reader;
      DriveCommand c{};
      expect(feed(reader, message(d, s), c) == 1 && c.direction == d && c.speed == s, "clean message arrives");
    }
  for (int byte = 3; byte < 6; byte++)
    for (int bit = 0; bit < 8; bit++) {
      LinkReader reader;
      DriveCommand c{};
      auto bytes = message('F', 200);
      bytes[byte] ^= 1 << bit;
      expect(feed(reader, bytes, c) == 0, "single flipped bit is rejected");
    }
  LinkReader reader;
  DriveCommand c{};
  feed(reader, {0x00, 0xF0, 0x13}, c);           // noise that looks like a start
  feed(reader, message('B', 90), c);             // may be lost while it resynchronises
  expect(feed(reader, message('L', 120), c) == 1 && c.direction == 'L', "recovers after noise");
  const std::string a = slurp("Transmitter/link.h"), b = slurp("Receiver/link.h");
  expect(!a.empty() && a == b, "both copies of link.h are identical");
  std::printf(failures ? "%d checks failed\n" : "All link checks passed\n", failures);
  return failures ? 1 : 0;
}
