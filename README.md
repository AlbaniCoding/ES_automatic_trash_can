# Smart Automatic Trash Can

## Presentation Summary

- A contactless waste bin that detects a nearby hand and automatically opens its lid.
- Uses an ESP32 to coordinate ultrasonic sensing, servo control, indicator hardware, Wi-Fi, and Blynk cloud monitoring.
- Designed for hands-free operation, especially useful for keeping a shared waste bin cleaner.
- Also reports the bin's fill level remotely and supports manual lid control from the Blynk app.
- Provides local visual and audible alarms when the bin reaches selected capacity thresholds.
- Uses HY-SRF05 ultrasonic sensors, as these are the only sensor model available.
- The servo uses continuous timed movement for opening and closing.
- Implemented using the Arduino framework under PlatformIO.

## Problem and Proposed Solution

- Traditional bins require a person to touch the lid, which can transfer dirt or germs.
- Hands must not touch the bin: an ultrasonic proximity sensor detects the user and activates the lid mechanism.
- Waste accumulation is difficult to monitor by eye; a second ultrasonic sensor estimates fill level.
- A red LED and buzzer provide immediate local feedback before the bin becomes full.
- A Blynk dashboard provides distance readings, capacity status, lid status, and remote lid control.

## System Components

| Component | Purpose | Presentation talking point |
|---|---|---|
| ESP32 DevKit V4 | Main controller, Wi-Fi, and sensor/actuator interface | Coordinates every part of the system and communicates with Blynk |
| HY-SRF05 hand sensor | Measures distance from an approaching hand | HY-SRF05 is used because it is the only ultrasonic sensor available; it opens the lid within 20 cm |
| HY-SRF05 bin sensor | Measures the empty space remaining above the waste | HY-SRF05 is used because it is the only ultrasonic sensor available; lower distance means a higher fill level |
| Servo motor | Opens and closes the lid | Uses a timed 50 Hz continuous-servo movement in production firmware |
| Red LED | Fill-level indicator | Turns on for medium and full levels |
| Buzzer | Audible full-bin alarm | Activates with a 2 kHz tone at full level |
| Blynk IoT dashboard | Remote monitoring and manual control | Uses virtual pins V0-V4 |
| 1 kΩ resistor | Limits current to the LED | Protects the ESP32 and LED circuit |

## How the System Works

1. The ESP32 starts serial communication and configures all sensor, LED, buzzer, servo, and Wi-Fi pins.
2. The hand sensor sends a 10 microsecond ultrasonic trigger pulse.
3. The controller measures the echo pulse and converts it to centimeters.
4. If the hand is 20 cm or closer and the lid is closed, the lid-opening process starts.
5. The lid remains open for 5 seconds, then begins closing.
6. The bin sensor is polled every 100 ms and sends live readings to Blynk.
7. Distance above 8 cm is reported as low, 4-8 cm as medium, and 4 cm or less as full in production firmware.
8. A medium or full level turns on the LED; a full level also activates the buzzer.
9. The ESP32 keeps reconnecting to Blynk if Wi-Fi or cloud connectivity is lost.
10. A Blynk button on virtual pin V3 can open the lid manually.

## Blynk Integration

| Virtual pin | Data or control | Description |
|---|---:|---|
| V0 | Hand distance | Hand-sensor reading in centimeters |
| V1 | Bin distance | Distance measured by the bin-level sensor |
| V2 | Lid state | `1` means open; `0` means closed |
| V3 | Manual lid button | A value of `1` requests the lid to open |
| V4 | Capacity status | `Low`, `Medium`, or `Full` |

- Blynk data is sent only when the ESP32 is connected to the Blynk server.
- The latest sensor readings and lid state are republished after a new Blynk connection.
- The firmware makes another Blynk connection attempt every 5 seconds while Wi-Fi is connected.
- Wi-Fi credentials and Blynk credentials should be kept in private local configuration or environment variables for a real deployment.
- The source currently contains a development token; it should be revoked and replaced before public release.

## Hardware Connections

### Production Firmware (`env:prod`, `src/prod.cpp`)

| Part | ESP32 pin |
|---|---:|
| Hand ultrasonic trigger | GPIO 26 |
| Hand ultrasonic echo | GPIO 34 |
| Bin ultrasonic trigger | GPIO 27 |
| Bin ultrasonic echo | GPIO 35 |
| Servo PWM | GPIO 25 |
| Red LED | GPIO 19 |
| Buzzer | GPIO 18 |

## Threshold and Timing Settings

| Parameter | Production behavior |
|---|---|
| Hand detection | 20 cm or less |
| Medium bin level | 8 cm or less |
| Full bin level | 4 cm or less |
| Sensor polling interval | 100 ms |
| Lid opening/closing movement | 4 seconds |
| Lid open duration | 5 seconds |
| Echo timeout | 30 ms |
| Buzzer frequency | 2000 Hz |
| Blynk retry interval | 5 seconds |

## Software Architecture

- `src/prod.cpp`: production firmware using timed continuous-servo movement and the production GPIO assignments.
- `platformio.ini`: defines the `prod` build environment.
- The HY-SRF05 sensors use the same TRIG/ECHO measurement method as the firmware's ultrasonic distance calculation.

### Libraries and Platform

- ESP32 Arduino framework
- `ESP32Servo`
- `Blynk` for ESP32
- PlatformIO

## PlatformIO Environments

- `prod`: builds `src/prod.cpp` for the production configuration.

Example build commands:

```sh
pio run -e prod
```

## Demonstration Script

1. Show the complete system and identify the ESP32, two ultrasonic sensors, servo, LED, and buzzer.
2. Explain the 20 cm hand-detection threshold.
3. Place or simulate an object near the hand sensor.
4. Observe the servo open the lid and the lid state update to open on Blynk.
5. Wait for the lid to close automatically.
6. Move the bin-level sensor target to show Low, Medium, and Full readings.
7. Demonstrate that Medium turns on the LED and Full activates both the LED and buzzer.
8. Use the V3 button in Blynk to open the lid manually.
9. Show live V0, V1, V2, and V4 values in the dashboard.
10. Optionally disconnect Wi-Fi or Blynk to explain the reconnect behavior.

## Advantages

- Reduces direct contact with the bin lid.
- Provides local feedback through both sight and sound.
- Enables remote fill-level and lid-state monitoring.
- Uses relatively inexpensive and commonly available components.
- Can be updated over software without changing the sensing and control layout.

## Limitations and Future Improvements

- Ultrasonic readings can be affected by soft waste, waste at unusual angles, steam, or sensor noise.
- Static distance thresholds may need calibration for different bin sizes.
- The system is not currently a confirmed fill-level percentage; it reports Low, Medium, or Full.
- A full metal lid or servo mechanism may require mechanical calibration and a stronger servo.
- A watchdog, sensor filtering, and debounce logic could improve reliability.
- Power-loss recovery and nonvolatile lid state could be added.
- Potential future features:
  - Battery status and low-power sleep mode
  - Percentage-based fill level
  - Multiple lid status indicators
  - Blynk notifications when the bin is full
  - Historical usage and fill-level graphs
  - OTA firmware updates
  - Smell sensor or automatic sanitization
  - Mobile or voice-assistant control

## Safety and Security Notes

- Disconnect power before changing or moving hardware connections.
- Check that the ESP32 and servo share the correct ground and voltage levels.
- Do not present or publish Wi-Fi passwords or Blynk authentication tokens.
- Revoke exposed development credentials and create deployment-specific credentials.
- Keep fingers and clothing away from the moving lid during demonstrations.
