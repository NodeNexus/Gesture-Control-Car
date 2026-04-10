# Gesture car

Tilt your hand and the car follows. Tilt further and it goes faster.

**[Try it in your browser](https://nodenexus.github.io/Gesture-Control-Car/)**

[![Gesture car, shown in its browser demo](https://nodenexus.github.io/Gesture-Control-Car/preview.png)](https://nodenexus.github.io/Gesture-Control-Car/)

## What it does

- Turns the tilt of your hand into a direction and a speed.
- Stays still while your hand is roughly level.
- Checks every radio message, so noise on 433 MHz cannot move the car.
- Stops within half a second when the signal is lost.

## Parts

- Two Arduino boards (Uno or Nano)
- MPU6050 motion sensor
- 433 MHz transmitter and receiver
- L298N motor driver
- Two DC gear motors, wheels and a chassis
- A battery for the hand controller and one for the car

## Wiring

| Part | Pin | Board | Note |
|---|---|---|---|
| MPU6050 | SDA | A4 | hand controller |
| MPU6050 | SCL | A5 | hand controller |
| 433 MHz transmitter | DATA | D3 | hand controller |
| 433 MHz receiver | DATA | D2 | car |
| L298N | IN1 to IN4 | D4 to D7 | car |
| L298N | ENA, ENB | D9, D10 | car. Remove the two jumpers to get speed control |

The motor battery goes to the L298N. Join its ground to the Arduino ground.

## Build it

1. Upload `Transmitter/Transmitter.ino` to the board on your hand.
2. Upload `Receiver/Receiver.ino` to the board on the car.
3. Hold your hand level, switch both on, then tilt. If a wheel turns the wrong way, swap its two wires.

Libraries, from the Arduino Library Manager: MPU6050 1.4.5.

## Settings

At the top of each sketch:

| Setting | Default | What it does |
|---|---|---|
| `DEAD_ZONE_DEG` | 20 | Tilt that still counts as level. |
| `FULL_SPEED_DEG` | 50 | Tilt that gives full speed. |
| `SIGNAL_LOST_MS` | 500 | The car stops after this long without a message. |

## How it works

Each message is a start marker, a direction, a speed and a checksum, sent at 1200 baud. A message with a wrong checksum is dropped.

## Tested

Both sketches compile for the **Arduino Uno** (arduino:avr 1.8.8), and GitHub compiles them again on every push. `tests/test_link.cpp` sends clean and damaged messages through the receiver code on a computer. The code was rewritten in December 2026 and has not run on a real board since. Check the wiring and try it without a load first.

```bash
g++ -std=c++17 tests/test_link.cpp -o test_link && ./test_link
```

## Good to know

- `link.h` is in both folders because the Arduino IDE needs it there. Keep the copies identical.
- Two of these cars in one room would obey the same controller.

## Licence

[MIT](LICENSE)
