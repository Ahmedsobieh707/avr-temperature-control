# AVR Temperature Control System

An ATmega32 temperature-monitoring and control project with separate transmitter and receiver firmware. The transmitter reads an ADC input, displays the temperature on two seven-segment displays and sends it over UART. The receiver displays valid readings on an LCD and selects heater, cooler and PWM outputs using temperature thresholds.

## Architecture

![Source-based system block diagram](architecture.svg)

## Control logic demonstration

![Illustrative control logic animation](control-logic-demo.gif)

[Download the 9-second MP4 demonstration](temperature-control-demo.mp4). The animation and video illustrate the source logic. They do not show Proteus or AVR emulation.

## Project files

| Path | Contents |
| --- | --- |
| `New Project.pdsprj` | Proteus schematic and simulation project |
| `Medo_Transm/` | Transmitter C sources, ADC and digital I/O drivers, ELF and HEX |
| `Sob/Sob/` | Receiver C sources, LCD and digital I/O drivers, ELF and HEX |
| `test-fixed.cjs` | Functional firmware tests using AVR8js |
| `verification.md` | Test results and limitations |

The original directory names are retained because Proteus references the ELF files using these relative paths.

## Open in Proteus

Use Proteus 8.13 or later. Open `New Project.pdsprj` with the directory structure intact. The MCU program files are `Medo_Transm/Debug/Sobieh_Transm.elf` and `Sob/Sob/Debug/Sobieh_Reciever.elf`. Set both MCU clocks to 16 MHz to match the firmware configuration. Full circuit simulation has not been verified with the available Proteus installation.

## Build firmware

Install AVR-GCC, AVR-LibC, AVR binutils and GNU Make. Run `make` from the repository root in a shell with these tools on its path. New ELF and HEX files are written under `build/`. The Makefile assumes a 16 MHz ATmega32 clock. Check the clock and pin assignments against the circuit before use.

## Run functional tests

Install Node.js 20.19 or newer, then run `npm install` and `npm test`. The tests exercise the included firmware binaries with simplified peripheral models. After building, `npm run test:build` tests the new files under `build/`.

## Operation and fault handling

UART is configured for 9600 baud, 8 data bits, no parity and one stop bit. The transmitter sends a sample approximately every 200 ms. Values above 99 are sent as the reserved fault byte `0xff` and shown as dashes on the seven-segment displays.

The receiver disables its control and PWM outputs on an out-of-range value, UART framing or overrun errors, or approximately one second without a valid sample. It displays an input fault and resumes control when valid data returns. Valid temperatures below 25 select heating. Cooling uses PWM values of 25, 100, 150 or 250 across the temperature bands starting at 25, 30, 35 and 40.

The functional tests check firmware behavior with simplified ADC, UART, timer, GPIO and LCD models. Review the electrical design and add independent safety interlocks before connecting real heating or cooling equipment.
