# Verification results

The transmitter and receiver were rebuilt for ATmega32 with AVR-GCC 16.1.0 using `-Os -Wall -Wextra -Werror`. Both builds completed without warnings. The firmware assumes a 16 MHz clock.

The included HEX files were executed with AVR8js and simplified peripheral models. The tests covered ADC conversion, UART values, seven-segment outputs, LCD text, GPIO and PWM register settings. Temperatures around each control threshold were checked.

The tests also covered values above 99, UART framing and overrun errors, recovery with a valid reading, and loss of incoming data. The receiver disconnected PWM and cleared control outputs after the modeled timeout. The transmitter sent `0xff` and displayed dashes for over-range readings.

The peripheral models do not reproduce electrical behavior, real UART timing or the PWM waveform. Full Proteus circuit simulation and hardware testing remain outstanding. The available Proteus 8.5 installation cannot open the project, which requires 8.13 or later.
