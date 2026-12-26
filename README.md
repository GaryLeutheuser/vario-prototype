## Summary

This project is the code for a prototype variometer, intended for use in paragliding or similar unpowered flight. The goals are a typical audio-beep based interface with a climb rate range of -8 m/s to +8 m/s, with a quiet zone between -2.0 m/s and +0.2 m/s (normal sink up to just above level flight). It swaps into a flight mode with a button press, during which it performs its audio output functions as well as records its 1s averaged pressure until the button is pressed exiting flight mode. This data can later be uploaded to a PC via a UART to a USB FTDI dongle.

The intended target microcontroller is a Cortex-M4 STM32F407G. The prototype will be built using breadboarded parts and a STM32F407G-DISC1 development board. See the diagrams below for more details, and `docs/requirements.md` for additional details on the requirements/goals of the project's performance and behavior.

This project follows on to my project to port the Nucleus SE RTOS to Cortex-M4: https://github.com/GaryLeutheuser/NUSE_CortexM4_Port. It will use this port as its RTOS, and serve as an opportunity for me to see my port and the RTOS perform in a real application context. The NUSE import is done via git submodule and is located in `third_party/nuse` for this application.

## Status
- [x] Requirements and design
- [x] Debug output over UART
- [ ] Blocking I2C
- [ ] MS5611 driver
- [ ] Sensor task on NUSE
- [ ] Interrupt-driven I2C
- [ ] Climb rate estimate
- [ ] Audio
- [ ] Flight mode, flash logging, and UART log dump
- [ ] Verification and writeup

## Hardware

![Hardware block diagram](docs/hw_block_diagram.drawio.png)

## Firmware

![Firmware block diagram](docs/firmware_block_diagram.drawio.png)

## Building

To clone, use `git clone --recurse-submodules`. The NUSE submodule is required.

This project relies on Arm GCC: `arm-none-eabi-gcc`, as well as pyOCD. See the `makefile`.

- Building:
```
make BUILD=debug
make BUILD=prod
```

- Flashing:
```
make BUILD=debug flash
make BUILD=prod flash
```
