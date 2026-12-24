# Variometer Project
## Summary
### Prototype
- STM32F407G-DISC1 board, MS5611 barometer breakout. Built-in audio output on the dev kit board.
- Tools available: USB FTDI for serial communication, USB logic analyzer, and a power profiler.
## Requirements
### Purpose
We're building this envisioning a battery powered usage, primarily relying on audio cueing, strapped to a leg or harness for a paraglider. No intention of this being a primary instrument for a powered aircraft. The intended use of the device is to help a paraglider find and leverage thermals while flying.
### Requirements List
1. Climb Rate Detection: the variometer will alert the user to current climb/fall rates: beeps will start at +0.2 m/s, and increase in pitch and get closer together as climb rate increases, maxing out at +8 m/s. It will also alert the user to descent below -2.0 m/s (a fair margin beyond the typical descent rate in still air of -1.0 m/s, which isn't a situation requiring indication). It will be a continuous tone that drops in frequency as the descent rate increases, "maxing out" on the negative side at -8 m/s. Beyond those rates, distinct tones will present to indicate that the rate is beyond +/- 8 m/s.
   - The climb rate audio should reflect beeping equivalent to a climb rate of 90% of actual within 1 second of a step change from a different climb rate. Example: you are descending at -1 m/s and enter a thermal that quickly results in experiencing +3 m/s. The variometer should indicate (via beep), a rate of at least 2.6 m/s (90% of the change of 4 m/s) within 1 second of entering the thermal.
   - The variometer shouldn't make any tones within the climb rate range of -1.0 m/s to +0.2 m/s.
   - The variometer shouldn't beep more than once in 10 minutes while sitting still (a false indication of climb/fall).
   - If the variometer is experiencing faults and can't provide climb rate measurement, it will output a specific fault tone to inform the pilot.
3. The variometer will be powered by a rechargeable battery and should be able to provide its climb rate audio functionality and altitude logging for at least 5 continuous hours.
4. The variometer will have a "flight mode" (via a button or similar control to start and stop it) which enables the beeping flight mode, and enables logging of 1-second increment relative altitude to flash memory.
    - Flight mode being active is indicated by an LED being lit.
    - No flash erases are permitted during flight mode, this would stall the CPU and cause disruption to audio. When flight mode starts, the flash required for logging is erased up front. After this, the flight mode LED displays to indicate that the device is able to provide climb detection audio.
    - The variometer should provide a means to retrieve flight log data via an FTDI USB device connected to it and used with some host computer software.
    - Should the variometer flight log memory fill up, it will simply stop recording new data and continue audio functionality.
    - If the variometer temporarily loses power or resets during flight mode, on reset it must return directly into flight mode and continue audio and logging operation with 10 seconds without losing the data already logged.
5. The variometer should be light (< 180g), and easy to carry (less than 20 cubic inches in volume).
6. The variometer should have a power switch to turn it on and off.
7. The variometers audio across all modes must be at least 90 dB at a distance of 10 cm so the pilot can hear it.

## Design
