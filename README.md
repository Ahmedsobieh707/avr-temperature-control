# AVR Temperature Control System

An ATmega32 temperature-monitoring and control project with separate transmitter and receiver firmware. The transmitter reads an ADC input, displays a value on seven-segment displays and sends it over UART. The receiver displays the received value on an LCD and controls heater/cooler outputs and PWM according to temperature thresholds.

## Architecture

![Source-based system block diagram](architecture.svg)

## Control logic demonstration

![Illustrative control logic animation](control-logic-demo.gif)

The animation illustrates the receiver source logic at five example temperatures. It is a conceptual demonstration, with no AVR emulation or Proteus recording involved.

[Download the 9-second MP4 demonstration](temperature-control-demo.mp4)

## Project files

| Path | Contents |
| --- | --- |
| `New Project.pdsprj` | Proteus schematic and simulation project |
| `Medo_Transm/` | Transmitter C sources, ADC and digital I/O drivers, and original Debug ELF |
| `Sob/Sob/` | Receiver C sources, LCD and digital I/O drivers, and original Debug ELF/HEX |

The directory names are preserved because the Proteus project references the ELF files using these relative paths. The transmitter HEX in `Medo_Transm/Debug/` was converted from the supplied ELF. The original receiver HEX was checked byte-for-byte against the flash contents of its ELF.

## Open in Proteus

Use Proteus 8.13 or later. Keep the directory structure intact and open `New Project.pdsprj`. The MCU program files are `Medo_Transm/Debug/Sobieh_Transm.elf` and `Sob/Sob/Debug/Sobieh_Reciever.elf`. If Proteus asks for a file, select the corresponding ELF or HEX in the same directory. Set both MCU clocks to match the firmware clock configuration, then start the simulation.

The available Proteus 8.5 installation could not open this project. End-to-end simulation has not yet been verified.

## Build firmware

Install AVR-GCC, AVR-LibC, AVR binutils and GNU Make. From a shell in the repository root, run `make`. The build writes new ELF and HEX files under `build/`. The Makefile assumes a 16 MHz ATmega32 clock. Verify this against the schematic and hardware configuration before use. The original Eclipse AVR project files are also included in each firmware directory.

## Operation

UART is configured for 9600 baud, 8 data bits, no parity and one stop bit. The receiver source uses temperature bands below 25, 25–29, 30–34, 35–39 and 40 or above to select heater/cooler output and PWM values. Consult the source and schematic for pin assignments. The original firmware is preserved as supplied.

## Verification and limitations

The supplied ELF files were inspected and their flash data extracted. The receiver ELF flash data matches the supplied HEX. The transmitter HEX was generated from the transmitter ELF. Firmware has not been rebuilt or tested on hardware. Review the control logic and add appropriate safety interlocks before using it with real heating or cooling equipment.
