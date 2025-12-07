# ESP32 Car

ESP-IDF project for driving a small tank-style robot car with four continuous-rotation servos driven by a PCA9685 PWM expander. The firmware creates its own Wi-Fi access point and serves a dual-joystick web UI (plus servo calibration page) to control differential steering.

## Hardware overview
- **Controller**: ESP32-S3 DevKitC-1 (configured for 16 MB flash).
- **Motor driver**: PCA9685 on the I2C bus (address `0x40`).
- **Actuators**: Four 360° servos connected to PCA9685 channels 0–3.
- **I2C wiring**: SDA on GPIO 8, SCL on GPIO 9, 400 kHz. Ensure OE on the PCA9685 is enabled and the board is powered from a stable supply.

## System architecture
1. **Initialization** (`app_main`)
   - Configures I2C and initializes the PCA9685 at 50 Hz for servo control.
   - Creates four `Servo360` objects (front-left/right, rear-left/right) with per-wheel direction and neutral pulse settings, and registers them globally for calibration.
   - Wraps the servos in a `TankDriver` that performs differential drive mixing.
   - Starts the `DriveControl` task, which owns a command queue and invokes the driver from a dedicated FreeRTOS task.
   - Enables the Wi-Fi soft AP (SSID `ESP32-CAR`, password `12345678`).
   - Launches the HTTP server for joystick and calibration pages.
2. **Drive pipeline**
   - Producers (currently the HTTP joystick) enqueue `DriveCommand` messages on the `DriveControl` queue with normalized forward/turn values.
   - The `DriveControl` task reads commands and calls `TankDriver::move()`, which maps forward/turn into left/right speeds and updates each servo via PCA9685 pulses.
3. **Web interface**
   - Root page (`/`): dual on-screen joysticks with optional Bluetooth gamepad integration. Sends `/drive?f=...&t=...` requests at a throttled rate.
   - Calibration page (`/calib`): sliders for each channel; updates go to `/calib_set?ch=<0-3>&us=<pulse_us>` to test raw pulse widths safely.

## Building and flashing
This project uses PlatformIO with the ESP-IDF framework.

1. Install [PlatformIO](https://platformio.org/) if needed.
2. Connect the ESP32-S3 DevKitC-1 via USB.
3. From the project root, build and upload:
   ```bash
   pio run -t upload
   ```
4. To monitor serial output at 115200 baud:
   ```bash
   pio device monitor
   ```

Key configuration lives in `platformio.ini` (board `esp32-s3-devkitc-1`, C++17, 16 MB flash) and `sdkconfig.esp32-s3-devkitc-1`.

## Operating the car
1. Power the ESP32 and servos; confirm the PCA9685 is powered and wired to I2C pins 8/9.
2. After boot, join the Wi-Fi network `ESP32-CAR` (password `12345678`).
3. Open `http://192.168.4.1/` in a browser. Drag the Drive (forward/back) and Turn (left/right) virtual sticks, or click **Connect Bluetooth controller** to map a gamepad.
4. Use the `/calib` page to fine-tune neutral pulse widths per wheel if drifting occurs. Adjust sliders slowly while the robot is lifted off the ground.

## Source layout
- `src/` – ESP-IDF application sources (`main.cpp` entry point, drivers, Wi-Fi and HTTP server).
- `include/` – public headers for drivers and interfaces.
- `lib/`, `models/`, `test/` – reserved for external libraries, ML assets, and tests (currently empty).
- `doc/arch-esp32car.drawio` – architecture diagram (editable in diagrams.net).

## Extending the firmware
- Add new input sources by sending `DriveCommand` messages to `DriveControl::post()` (e.g., mission planner, safety watchdogs).
- Implement alternate drive kinematics by creating another `IDriver` implementation and swapping it into `DriveControl::start()`.
- Expand the HTTP server with additional endpoints or WebSocket streaming while reusing the existing Wi-Fi AP setup.

## Safety notes
- Keep the chassis lifted when calibrating to avoid unintended motion.
- Ensure the servo power supply can handle stall current and shares ground with the ESP32 and PCA9685.
