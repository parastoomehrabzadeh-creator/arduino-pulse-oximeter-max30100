# Wiring Guide

## MAX30100 Sensor

| MAX30100 | Arduino UNO |
|----------|-------------|
| VIN      | 3.3V        |
| GND      | GND         |
| SCL      | A5          |
| SDA      | A4          |
| INT      | D2 (optional, not used by the code) |

## I2C LCD

| LCD I2C | Arduino UNO |
|---------|-------------|
| VCC     | 5V          |
| GND     | GND         |
| SCL     | A5          |
| SDA     | A4          |

## Notes

- The Arduino UNO uses A4 for SDA and A5 for SCL.
- If the LCD does not display correctly, check the I2C address. Common addresses are `0x27` and `0x3F`.
- MAX30100lib sets the I2C bus to 400 kHz. The sketch sets it back to 100 kHz after the sensor starts, because the PCF8574 on common I2C LCD backpacks is specified for 100 kHz.
- Warning: some MAX30100 breakout boards pull SDA/SCL up to the sensor's 1.8 V supply, while most I2C LCD backpacks pull the same lines up to 5 V. Check your own module. If its pull-ups go to 1.8 V, the MAX30100lib documentation recommends removing them and using external 4.7 kOhm pull-ups to the microcontroller's supply voltage.
