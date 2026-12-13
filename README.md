# AscomAlpacaArduinoESP8266
Ascom Alpaca Libary for Arduino/ESP8266

## Setup web assets

The setup pages for the Dome, Safety Monitor, Cover Calibrator, Focuser, and Switch (including the Dew Heater diagnostics page) are stored under `data/setup/`; their styles and scripts are under `data/assets/`. Keep these resources in the project's `data/` directory so PlatformIO includes them in the LittleFS image. The ESP8266 serves the files from LittleFS. Pages request JSON status data separately and poll it every three seconds. Existing form POST handlers still validate and persist configuration.

### Uploading web resources

Connect the ESP8266 over USB and, from the project directory, upload the LittleFS filesystem image:

```powershell
pio run -e d1_mini -t uploadfs --upload-port COM3
```

Replace `COM3` with the board's serial port. This command builds the filesystem image from `data/` and writes it to LittleFS on the board. To build the image without uploading it, run `pio run -e d1_mini -t buildfs`.

Uploading firmware does **not** upload or update the web resources. After changing files in `data/`, run the `uploadfs` command again. Firmware changes are uploaded separately:

```powershell
pio run -e d1_mini -t upload --upload-port COM3
```

If PowerShell does not recognize `pio`, invoke the PlatformIO executable directly (replace `COM3` with the board's serial port):

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run -e d1_mini -t uploadfs --upload-port COM3
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run -e d1_mini -t upload --upload-port COM3
```

LittleFS must mount successfully for setup pages to load. A missing file or failed mount returns an explicit service-unavailable error; Alpaca API routes remain available independently.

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
