# IoT Weather Station (ESP8266)

A weather station built around an ESP8266 NodeMCU. It reads temperature, humidity and pressure, shows them on an LCD and three status LEDs, and connects to a HiveMQ Cloud MQTT broker. A Node-RED dashboard is included for monitoring.

![Circuit photo](images/circuit_photo.jpg)
*Prototype on a breadboard: the LCD shows live readings and the green LED indicates normal conditions.*
## Project status

| Part | Status |
|---|---|
| Wiring, sensors, LEDs and LCD | Built and programmed on the NodeMCU |
| Wi-Fi and TLS connection to HiveMQ Cloud | Implemented in the sketch |
| Publishing sensor data as JSON every 5 seconds | Compiles |
| Node-RED dashboard | Flow created and connected to the broker |

## Features

- Reads temperature and humidity from a DHT22 and pressure from a BMP180.
- Shows temperature, humidity, pressure and a status label (NORM, WARN or EXTR) on a 1602A LCD over I2C.
- Lights one of three LEDs: green for normal, yellow for moderate, red for extreme conditions.
- Connects to HiveMQ Cloud over MQTT with TLS (port 8883) and username/password authentication.
- Publishes a JSON message to the topic `weather/station` every 5 seconds (see status above).
- Includes a Node-RED dashboard with gauges, trend charts and a status banner.

Example message:

```json
{"temperature": 24.6, "humidity": 57, "pressure": 1014.2}
```

## Hardware

- ESP8266 NodeMCU (ESP-12E)
- DHT22 temperature and humidity sensor
- BMP180 pressure sensor
- 1602A LCD with I2C backpack (address 0x27)
- 3 LEDs (green, yellow, red) with 220 ohm resistors
- Breadboard and jumper wires

## Wiring

| Component | Pin | NodeMCU pin |
|---|---|---|
| DHT22 | DATA (with 10 kohm pull-up to 3.3 V) | D5 (GPIO14) |
| BMP180 | SDA | D2 (GPIO4) |
| BMP180 | SCL | D1 (GPIO5) |
| LCD I2C backpack | SDA | D2 (shared with BMP180) |
| LCD I2C backpack | SCL | D1 (shared with BMP180) |
| Green LED | Anode through 220 ohm | D6 (GPIO12) |
| Yellow LED | Anode through 220 ohm | D7 (GPIO13) |
| Red LED | Anode through 220 ohm | D8 (GPIO15) |

The BMP180 and the LCD share the I2C bus because they use different addresses. All sensors run from the 3.3 V pin.

## LED and LCD logic

| Condition | LED | LCD label |
|---|---|---|
| Temperature below 30 C and pressure between 980 and 1040 hPa | Green | NORM |
| Temperature from 30 C to 35 C, pressure normal | Yellow | WARN |
| Temperature above 35 C, or pressure outside 980 to 1040 hPa | Red | EXTR |

## Repository structure

```
firmware/weather_station/   Arduino sketch
nodered/                    Node-RED dashboard flow
images/                     Photos
```

## Getting started

### Firmware

1. Install Arduino IDE and add the ESP8266 board package.
2. Install these libraries from the Library Manager:
   - PubSubClient (Nick O'Leary)
   - DHT sensor library (Adafruit)
   - Adafruit BMP085 Library (Adafruit)
   - LiquidCrystal I2C (Frank de Brabander)
3. Open `firmware/weather_station/weather_station.ino`.
4. Replace the placeholders at the top with your own Wi-Fi and HiveMQ Cloud details:
   `WIFI_SSID`, `WIFI_PASSWORD`, `MQTT_BROKER`, `MQTT_USER` and `MQTT_PASS`.
5. Select the board **NodeMCU 1.0 (ESP-12E Module)** and upload.

Do not commit your real credentials to a public repository.

### Node-RED dashboard

1. Install Node-RED and the `node-red-dashboard` package.
2. Import `nodered/nodered_flow.json` (menu, Import).
3. Open the HiveMQ Cloud broker node and enter your cluster address, port 8883, TLS enabled, and your MQTT username and password.
4. Deploy the flow and open the dashboard at `http://localhost:1880/ui`.

## Known limitations

- The sketch uses `setInsecure()`: traffic is encrypted, but the broker certificate is not verified.
- The Node-RED status banner switches to MODERATE at 28 C, while the firmware uses 30 C. The banner also ignores pressure.
- The Node-RED gauge ranges are narrow and were tuned to indoor conditions.
- The imported flow contains some leftover dashboard groups and tabs from earlier versions.
- The publishing function has only been compiled, not run on the board.

## Next steps

- Test the 5-second publishing on the board and confirm the dashboard updates.
- Verify the broker certificate instead of using `setInsecure()`.
- Align the dashboard status thresholds with the firmware.

## License

Released under the MIT License. See the LICENSE file.

## Author

KARKNI NAIMA
