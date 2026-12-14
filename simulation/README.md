# Wokwi Simulation

`diagram.json` reproduces the full hardware setup in the [Wokwi](https://wokwi.com) simulator.

1. Create a new Arduino Uno project on Wokwi.
2. Replace `diagram.json` and `libraries.txt` with the files in this folder.
3. Add every file from `firmware/HomeFlow/`, renaming `HomeFlow.ino` to `sketch.ino`.
4. In `config.h`, uncomment `#define HOMEFLOW_WOKWI_REMOTE`, because the simulator's remote uses different key codes.

Distances on the simulated ultrasonic sensors are set by clicking a sensor while the simulation is running. Type `MOTION` in the serial monitor to trigger a presence event, and `DIAG` to view loop timing and free memory.
