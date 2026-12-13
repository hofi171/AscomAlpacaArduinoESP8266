# AscomAlpacaArduinoESP8266
Ascom Alpaca Libary for Arduino/ESP8266

## MCP23017 I/O Expander

The firmware supports an optional MCP23017 on the ESP8266 I2C bus. Connect SDA to GPIO12, SCL to GPIO13, and share ground. The firmware uses I2C address `0x20` by default; set the expander address jumpers accordingly. Power the MCP23017 and its I2C pull-ups for 3.3 V logic. Do not connect 5 V signals to ESP8266 or MCP23017 pins.

In the Dome setup page's GPIO configuration, use these firmware GPIO IDs:

| Firmware GPIO ID | MCP23017 pin |
| ---: | :--- |
| 100 | GPA0 |
| 101 | GPA1 |
| 102 | GPA2 |
| 103 | GPA3 |
| 104 | GPA4 |
| 105 | GPA5 |
| 106 | GPA6 |
| 107 | GPA7 |
| 108 | GPB0 |
| 109 | GPB1 |
| 110 | GPB2 |
| 111 | GPB3 |
| 112 | GPB4 |
| 113 | GPB5 |
| 114 | GPB6 |
| 115 | GPB7 |

Native ESP8266 GPIO IDs remain unchanged (GPIO6-11 are reserved for flash). The expander is optional: if it is not detected at startup, the firmware continues without it, and MCP pin writes are ignored.

MCP23017 pins provide digital I/O only. Do not assign them to stepper pulse, PWM, servo, DHT22, or DS18B20 functions. They are suitable for relay/control outputs and steady-state digital sensors. The current I2C bus uses GPIO12 and GPIO13, so reserve those ESP8266 pins for I2C.
