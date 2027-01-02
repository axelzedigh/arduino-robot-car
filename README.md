# arduino-robot-car

An obstacle-avoiding robot car built on an Arduino UNO. It drives forward, measures distance with an ultrasonic sensor on a servo, and turns towards the side with the most free space.

The code is in [`robot/robot.ino`](robot/robot.ino).

## The robot

Built from the Playknowlogy Arduino robot car starter kit sold by Kjell & Company.

| Part | Details |
|---|---|
| Controller | Arduino UNO |
| Shield | Sensor Shield v5.0 (G/V/S headers for every pin) |
| Motor driver | L298N dual H-bridge |
| Motors | 2 DC gear motors (left and right wheel) |
| Distance sensor | Ultrasonic module (HC-SR04 type, with an extra unused `OUT` pin) |
| Servo | Rotates the ultrasonic sensor left, center and right |
| Power | Battery pack to the L298N `VMS`/`GND`. The UNO runs from USB or the battery. |

### Pin mapping

| Function | Arduino pin | Connects to |
|---|---|---|
| Left motor backward | D6 | L298N IN1 |
| Left motor forward | D9 | L298N IN2 |
| Right motor backward | D10 | L298N IN3 |
| Right motor forward | D11 | L298N IN4 |
| Left motor speed (PWM) | D3 | L298N ENA |
| Right motor speed (PWM) | D5 | L298N ENB |
| Servo signal | D7 | Servo (S) |
| Ultrasonic TRIG | A0 | Sensor TRIG |
| Ultrasonic ECHO | A1 | Sensor ECHO |

Notes on the wiring:

- On the shield, each header has three pins: **G** (ground), **V** (5V) and **S** (signal). Sensor and servo power go to G and V, signals to S.
- The sensor's `OUT` pin is not used.
- The L298N ground, the battery ground and the UNO ground must be connected together.
- Battery `+` goes to the L298N `VMS` terminal (never to the 5V pins) and battery `-` goes to `GND`.
- ENA and ENB are connected to PWM pins (D3 and D5), so motor speed is set in code. Pins 9 and 10 are not used for PWM, because the Servo library disables PWM on them.
- If a wheel turns the wrong way, swap that motor's two wires on the L298N terminal.

## How it works

The robot has no map and no memory. It repeats a simple loop: look ahead, drive if clear, react if not.

### Main loop

1. Point the servo straight ahead and measure the forward distance.
2. If the distance is **25 cm or more**, drive forward.
3. If the distance is **under 25 cm**, stop and look around:
   - Turn the servo left, measure, then turn it right and measure.
   - **More room on the left:** turn left.
   - **More room on the right (or equal):** turn right.
   - **Both sides under 10 cm:** turn around in place (U-turn).
4. Repeat.

### Periodic scan

Every 10 seconds of driving without an obstacle, the robot stops and looks left, right and forward. If one side has at least 20 cm more room than the front, it turns that way. Otherwise it keeps going straight. This stops it driving in a long curve into the same area.

### Distance measurement

- The sensor is triggered with a 10 µs pulse. The echo pulse length gives the distance: `cm = microseconds / 58`.
- A reading waits at most 25 ms. No echo counts as 400 cm ("nothing in range").
- Each measurement is the **median of 3 readings**, which removes single bad readings.

### Driving

- **Speed control:** `ENA`/`ENB` get a PWM signal, so the robot drives at `baseSpeed` (75 of 255) and not at full speed.
- **Trim:** `trimA` and `trimB` add speed to one side to make the robot drive straight. The two motors are never identical.
- **Kick-start:** when starting forward from standstill, both motors get a short burst (`kickSpeed` for `kickTime`), so both wheels start together.
- **Turns:** the robot turns in place at `turnSpeed` (one wheel forward, one backward). It does not reverse, because it cannot see behind itself.

### Tuning

Settings are near the top of `robot.ino`:

| Setting | What it does |
|---|---|
| `baseSpeed` | Forward speed for both motors |
| `trimA`, `trimB` | Per-side speed offset, to drive straight |
| `kickSpeed`, `kickTime` | Start-up burst |
| `turnSpeed` | Motor speed while turning |
| `scanInterval` | Time between periodic scans (ms) |
| `scanMargin` | How much more room (cm) a side needs before a scan turn |
| `servoLeft`, `servoCenter`, `servoRight` | Servo angles for left, center and right |

Open the Serial Monitor at **9600 baud** to see the distances and the chosen action.

## Build and upload

1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. Open `robot/robot.ino`.
3. Select **Tools > Board > Arduino UNO** and the USB port.
4. Click **Upload**.

The `Servo` library is included with the Arduino IDE.

### Troubleshooting

- **`bad CPU type in executable` on an Apple Silicon Mac:** install Rosetta with `softwareupdate --install-rosetta --agree-to-license`, then restart the IDE.
- **Robot spins on the spot when it should drive forward:** one motor turns the wrong way. Swap that motor's two wires.
- **Distances are always 0 or always 400:** check the sensor power, and that TRIG and ECHO are on A0 and A1 (the signal wire goes on the **S** pin).
- **Robot turns towards walls instead of away:** the servo or motor mounting may be mirrored compared to the code. Swap `turnL` and `turnR` in `detection()` and `periodicScan()`.
- **Motors run too fast or too slow:** change `baseSpeed`. The motors stall at very low values.

## Resources

- [Kjell & Company: Playknowlogy Arduino robot car starter kit](https://www.kjell.com/se/produkter/el-verktyg/elektronik/arduino/arduino-kit/playknowlogy-arduino-robotbil-startpaket-p87288)
- [Kit manual (PDF)](https://www.kjell.com/globalassets/mediaassets/765468_87288_manual_en_no_sv_v2.pdf)
- [Arduino documentation](https://docs.arduino.cc/)
- [Arduino UNO hardware](https://docs.arduino.cc/hardware/uno-rev3/)
- [Servo library reference](https://www.arduino.cc/reference/en/libraries/servo/)
- [`pulseIn()` reference](https://www.arduino.cc/reference/en/language/functions/advanced-io/pulsein/)
