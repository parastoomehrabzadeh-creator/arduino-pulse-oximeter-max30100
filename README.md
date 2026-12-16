# Arduino Pulse Oximeter with MAX30100 and I2C LCD

This project is an educational pulse oximeter prototype developed with an Arduino UNO, a MAX30100 pulse oximeter sensor module, and a 16x2 I2C LCD display.

The system reads heart rate and blood oxygen saturation (SpO2) values from the MAX30100 sensor and displays them on an LCD screen. The project was originally developed as a bachelor's project in Computer Hardware Engineering and has been cleaned and reorganized for GitHub portfolio presentation.

> Important: This project is an educational prototype. It is not a certified medical device and must not be used for medical diagnosis, treatment, or clinical decision-making.

## Test Status

| Version | Built and run on real hardware | Compiled |
|---------|-------------------------------|----------|
| Original thesis prototype, with its own code (not included in this repository) | Yes, by the author (Arduino UNO, MAX30100, 16x2 I2C LCD) | Yes |
| First version of the code in this repository, git tag [`v1.0-original`](https://github.com/parastoomehrabzadeh-creator/arduino-pulse-oximeter-max30100/tree/v1.0-original) | **No** | Yes, for Arduino UNO |
| Current code in this repository | **No** | Yes, for Arduino UNO (see [Software Requirements](#software-requirements)) |

The original bachelor's thesis prototype was built and run on real hardware with its own code. The code in this repository is a rewrite of that thesis code, and it has not itself been tested on hardware. This applies both to the first version (git tag `v1.0-original`) and to the current version.

No claim is made about measurement accuracy. The readings have not been compared with a reference pulse oximeter or any other reference device.

## Project Overview

Pulse oximetry is a non-invasive method for estimating arterial blood oxygen saturation. A pulse oximeter typically uses red and infrared light to estimate SpO2 and detect pulse-related changes in blood volume.

This project demonstrates how a microcontroller-based system can acquire pulse oximetry data from a sensor module and display the results in real time.

## Key Features

- Arduino-based pulse oximeter prototype
- Heart rate reading (estimate computed by MAX30100lib)
- SpO2 reading (estimate computed by MAX30100lib)
- MAX30100 sensor integration
- 16x2 LCD output using I2C
- Serial Monitor output for debugging
- Clean and readable Arduino code
- GitHub-ready project structure

## Hardware Components

- Arduino UNO / ATmega328P
- MAX30100 pulse oximeter sensor module
- 16x2 character LCD
- I2C LCD adapter module
- Jumper wires
- Breadboard or prototype wiring setup

## Wiring

### MAX30100 to Arduino UNO

| MAX30100 Pin | Arduino UNO Pin |
|-------------|-----------------|
| VIN         | 3.3V            |
| GND         | GND             |
| SCL         | A5              |
| SDA         | A4              |
| INT         | D2 (optional)   |

The INT pin is optional: neither this sketch nor MAX30100lib uses it.

### I2C LCD to Arduino UNO

| I2C LCD Pin | Arduino UNO Pin |
|------------|-----------------|
| VCC        | 5V              |
| GND        | GND             |
| SCL        | A5              |
| SDA        | A4              |

### I2C Bus Speed and Pull-up Resistors

Both modules share one I2C bus. MAX30100lib sets the bus to 400 kHz in `pox.begin()`. The sketch sets it back to 100 kHz afterwards, because the PCF8574 chip on common I2C LCD backpacks is specified for 100 kHz.

> Warning: Some MAX30100 breakout boards have their SDA/SCL pull-up resistors connected to the sensor's 1.8 V supply, while most I2C LCD backpacks pull the same lines up to 5 V. Check your own module before connecting it. If its pull-ups go to 1.8 V, the MAX30100lib documentation recommends removing them and using external 4.7 kOhm pull-ups to the microcontroller's supply voltage.

Note: Many I2C LCD modules use address `0x27`, but some use `0x3F`. If the LCD does not show text, scan the I2C address and update `LCD_I2C_ADDRESS` in the code.

## Software Requirements

Install the following Arduino libraries before uploading the code. These are the exact versions the sketch was compiled with:

| Library (Library Manager name) | Author | Version |
|--------------------------------|--------|---------|
| `MAX30100lib` | OXullo Intersecans | 1.2.1 |
| `LiquidCrystal I2C` | Frank de Brabander | 1.1.2 |
| `Wire` | bundled with Arduino AVR Boards | Arduino AVR Boards 1.8.8 |

Compiled with `arduino-cli` 1.6.0 for board `arduino:avr:uno`. Other libraries with similar names (for example other `LiquidCrystal_I2C` forks) may have a different API and might not compile.

## Project Structure

    arduino-pulse-oximeter-max30100/
    ├── arduino/
    │   └── pulse_oximeter_lcd/
    │       └── pulse_oximeter_lcd.ino
    ├── docs/
    │   └── project-summary.md
    ├── hardware/
    │   └── wiring.md
    ├── README.md
    ├── .gitignore
    └── LICENSE

## How to Run

1. Install the Arduino IDE.
2. Install the required libraries.
3. Connect the MAX30100 sensor and I2C LCD according to the wiring table.
4. Open `arduino/pulse_oximeter_lcd/pulse_oximeter_lcd.ino` in Arduino IDE.
5. Select the correct board, for example `Arduino UNO`.
6. Select the correct COM port.
7. Upload the code.
8. Open the Serial Monitor at `115200 baud`.
9. Place a finger gently on the MAX30100 sensor.

To compile from the command line with `arduino-cli` instead:

    arduino-cli core install arduino:avr@1.8.8
    arduino-cli lib install "MAX30100lib@1.2.1" "LiquidCrystal I2C@1.1.2"
    arduino-cli compile -b arduino:avr:uno arduino/pulse_oximeter_lcd

## Behavior

- The LCD shows `Place finger` until a heartbeat is detected, and again when no heartbeat has been detected for 5 seconds.
- Heart rate is shown only between 30 and 220 bpm. SpO2 is shown only between 1 and 100 %. Other values are shown as `--` on both the LCD and the Serial Monitor.
- If the MAX30100 is not found at startup, stops responding, or loses its configuration (for example after a short power loss resets its registers), the LCD shows `MAX30100 ERROR` and the sketch retries every 3 seconds.
- The LCD is not cleared on every update. Only rows whose text changed are rewritten, and `pox.update()` is called between the two rows.
- An I2C timeout (25 ms) prevents the sketch from hanging forever if the bus gets stuck.

## Notes on Code Cleanup

The original code extracted from the thesis appendix contained formatting issues caused by PDF conversion. The Arduino sketch in this repository is a rewrite of that code (not tested on hardware, see [Test Status](#test-status)), cleaned and improved by:

- Fixing invalid syntax from PDF extraction
- Adding proper initialization for the LCD and MAX30100 sensor
- Adding error handling when the sensor is not detected
- Adding Serial Monitor output
- Improving code readability with helper functions
- Adding comments and project structure for GitHub presentation
- Restoring the I2C clock to 100 kHz after the sensor is initialized
- Removing the repeated `lcd.clear()` and keeping the sensor sampled between LCD rows
- Adding plausibility limits, a "no finger" timeout, sensor reconnection and an I2C timeout

## Limitations

- The prototype is not medically validated.
- The code in this repository is a rewrite of the thesis code. It has been compiled but not tested on hardware. Only the original thesis prototype, with its own code, was run on real hardware.
- Measurement accuracy is unknown: readings have not been compared with a reference device.
- SpO2 is computed by MAX30100lib with a simple, uncalibrated method. The values are not calibrated against a reference oximeter.
- The 30-220 bpm and 1-100 % display limits only hide implausible numbers. They are not clinical thresholds.
- Sensor readings may be affected by finger placement, motion, ambient light, poor contact, low perfusion, or module quality.
- MAX30100 modules can be sensitive to voltage levels and pull-up resistors.
- The project is intended for educational and portfolio purposes only.

## Future Improvements

- Add a buzzer alarm for low SpO2 values
- Add moving average filtering for more stable readings
- Add OLED display support
- Add battery-powered enclosure design
- Add data logging to SD card
- Add calibration and signal-quality indicators
- Design a custom PCB for a more compact prototype

## Repository Description

Educational Arduino pulse oximeter prototype using MAX30100 sensor and 16x2 I2C LCD for heart rate and SpO2 monitoring.

## Topics

arduino, pulse-oximeter, max30100, embedded-systems, biomedical-engineering, educational-prototype, i2c, lcd-display, heart-rate-monitor, spo2

## License

The code in this repository is released under the MIT License (see [LICENSE](LICENSE)).

Third-party libraries keep their own licenses. MAX30100lib is licensed under GPL-3.0, so a compiled firmware binary that includes it is subject to the GPL-3.0 terms. The `LiquidCrystal I2C` 1.1.2 package does not include a license file. Check its repository before redistributing it.

## Author

Bachelor's project in Computer Hardware Engineering, redesigned and documented for GitHub portfolio presentation.
