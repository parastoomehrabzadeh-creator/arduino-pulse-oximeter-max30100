# Sketch simulation

Runs the real sketch on a computer against a simulated MAX30100, LCD, I2C bus and clock.
It checks the program logic only. It does not replace a test on real hardware.

    g++ -std=c++17 -I tests/simulation -o sim_test tests/simulation/test_sketch.cpp
    ./sim_test

Covered: value limits (HR 30-220, SpO2 1-100), NaN and infinity, the "Place finger"
prompt after 5 s without a beat, unplugging and reconnecting the sensor, a short sensor
power loss, I2C clock at 100 kHz for every LCD write, and millis() rollover.

Not covered: real I2C timing, signal quality, beat detection, SpO2 accuracy.
