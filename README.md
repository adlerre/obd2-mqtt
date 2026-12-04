# OBD2 to MQTT for Home Assistant

## What you need?

* an installed Home Assistant with Mosquitto Broker
* (optional) an installed PlatformIO (Core 6.2.0 or newer, Python 3.10 or newer)
* (optional) an installed Node.js and NPM
* a ESP32 with [SIM800L](https://de.aliexpress.com/item/33045221960.html)
  or [A7670](https://de.aliexpress.com/item/1005006477044118.html)
    * (optional) [RP-SMA to IPX cable](https://www.amazon.de/dp/B0B9RXDLNN)
    * (optional) [Antenna](https://www.amazon.de/dp/B0B2DCXL5N) (work's for me) or other
    * (optional) a 3D Printer for the [case](3d-files)
* a [ELM327 OBD Bluetooth Adapter](https://www.amazon.de/gp/product/B0BG4W6MLD) or any other
    * if you want to use [this](https://de.aliexpress.com/item/1005005775562398.html) cheap adapter, you should set the
      right connection protocol or have patience
* a SIM Card - I use one
  from [fraenk](https://fraenk.page.link/?link=https%3A%2F%2Ffraenk.de%2Fdeeplink%2Fmgm%3FfriendCode%3DRENA45&apn=de.congstar.fraenk&amv=1040000&imv=1.4&isi=1493980266&ibi=de.congstar.fraenk&ius=fraenk&ofl=https%3A%2F%2Ffraenk.de)
* and the most important thing, a car

## Supported Devices

| Product                                                                         | Environment                                                          | SSL/TLS                       | Case                                                                                                                                                                                                                    |
|---------------------------------------------------------------------------------|----------------------------------------------------------------------|-------------------------------|-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| [T-Call SIM800L](https://lilygo.cc/products/t-call-v1-4?variant=42868250869941) ⚠️ *deprecated* | SIM800L_IP5306_VERSION_20190610 <br/>SIM800L_IP5306_VERSION_20200811 | ❌ (only SSL 2/3, TLS 1.0/1.2) | [Case](3d-files/README.md#for-sim800l-boards)                                                                                                                                                                           |
| T-Call SIM800C ⚠️ *deprecated*                                                  | SIM800L_AXP192_VERSION_20200327<br/>SIM800C_AXP192_VERSION_20200609  | ❌ (only SSL 2/3, TLS 1.0/1.2) | [Case](3d-files/README.md#for-sim800l-boards)                                                                                                                                                                           |
| [T-Call A7670](https://lilygo.cc/products/t-call-v1-4?variant=43440642719925)   | T-Call-A7670X-V1-0<br/>T-Call-A7670X-V1-1                            | ✅                             | [Case with internal GPS/LTE](3d-files/README.md#for-a7670-boards-with-included-gps-antenna)<br/>[Case with external GPS/LTE](3d-files/README.md#for-a7670-boards-with-external-gps4g-antenna)                           |
| [T-A7670E/G/SA R2](https://lilygo.cc/products/t-sim-a7670e)                     | T-A7670X                                                             | ✅                             | [Case with internal GPS/LTE](3d-files/README.md#for-a7670-boards-with-battery-and-internal-gps4g-antenna)<br/>[Case with external GPS/LTE](3d-files/README.md#for-a7670-boards-with-battery-and-external-gps4g-antenna) |
| [T-A7670E/G/SA R2 without GPS](https://lilygo.cc/products/t-sim-a7670e)         | T-A7670X-NO-GPS                                                      | ✅                             | [Case](3d-files/README.md#for-a7670-boards-with-battery-and-internal-gps4g-antenna)                                                                                                                                     |
| [T-A7670G with GPS Shield](https://lilygo.cc/products/t-sim-a7670e)             | T-A7670X-GPS-SHIELD                                                  | ✅                             | [Case with internal GPS/LTE](3d-files/README.md#for-a7670-boards-with-battery-and-internal-gps4g-antenna)<br/>[Case with external GPS/LTE](3d-files/README.md#for-a7670-boards-with-battery-and-external-gps4g-antenna) |
| [T-SIM7000G](https://lilygo.cc/products/t-sim7000g)                             | T-SIM7000G                                                           | ✅                             |                                                                                                                                                                                                                         |
| [T-SIM7070G](https://lilygo.cc/products/t-sim7070g)                             | T-SIM7070G                                                           | ✅                             |                                                                                                                                                                                                                         |
| [Waveshare ESP32 S3 A7670E](https://www.waveshare.com/esp32-s3-a7670e-4g.htm)   | WS-A7670E_BLE (BLE only)                                             | ✅                             |                                                                                                                                                                                                                         |

> [!WARNING]
> **SIM800L/SIM800C boards are deprecated.** Their environments (`SIM800*`) are still part of `platformio.ini` and
> compile, but they are no longer built automatically by the CI on pull requests and pushes. Releases and the Web
> Installer still include them for now. Support may be removed
> in a future release. For new setups, choose one of the A7670/SIM7000/SIM7070 boards, they also support current
> TLS versions.

## Getting started

### Upload via Web Installer (ESP Web Tools)

If you don't want to install PlatformIO and compile by your own, use
the [Web Installer](https://adlerre.github.io/obd2-mqtt/).

### Update Settings or Firmware & Filesystem

* connect to Wi-Fi Access Point starts with name OBD2-MQTT- followed from device MAC
* open Browser and navigate to http://192.168.4.1
* change settings to your needs and reboot afterward __OR__ update to new firmware and filesystem

<p>
<img width="200" alt="Info" src="assets/obd2-mqtt-ui-info-01.png">
<img width="200" alt="Settings1" src="assets/obd2-mqtt-ui-settings-01.png">
<img width="200" alt="Settings2" src="assets/obd2-mqtt-ui-settings-02.png">
<img width="200" alt="OTA Updater" src="assets/obd2-mqtt-ui-ota-01.png">
</p>

### Build

The firmware is built with [pioarduino](https://github.com/pioarduino/platform-espressif32) (Arduino 3.x on ESP-IDF 5.5).
The ESP-IDF libraries are compiled from the `custom_sdkconfig` in `platformio.ini`, so the first build of an
environment (and every switch between environments with a different configuration, e.g. to or from a `_BLE` variant)
takes a few minutes longer.

Build firmware.bin

```bash
pio run [-e OPTIONAL ENV]
```

Build littlefs.bin

```bash
pio run --target buildfs [-e OPTIONAL ENV]
```

### Upload

Build and upload firmware.bin to device

```bash
pio run --target upload -e T-Call-A7670X-V1-0
```

Build and upload littlefs.bin to device

```bash
# connect to AP and save current settings
curl http://192.168.4.1/api/settings -o settings.json

pio run --target uploadfs -e T-Call-A7670X-V1-0

# after reboot connect to AP
curl -X PUT -H "Content-Type: application/json" -d @settings.json http://192.168.4.1/api/settings
```

## Settings

Configure Wi-Fi, Mobile settings according to your needs. Set the detected ELM327 device and optionally select the
protocol for faster initialization.<br />
Set up the MQTT configuration with your data. __If you want to use TLS/SSL on a SIM800 device, you need to know that
only SSL 2/3 and TLS 1.0 are supported.__
For devices with a battery, you can set the automatic sleep timeout (no data/ignition off) and the sleep duration.

To reduce mobile data usage while the vehicle is parked, you can set a separate data interval for when the engine is
stopped ("Data (Engine stopped)"). Once the engine has been off for longer than the auto sleep timeout ("Engine stopped
timeout" on devices without deep sleep), OBD data is only sent at this reduced interval; publishing resumes at the
regular data interval as soon as the engine is started again. Diagnostic and location data keep their own intervals.
This is especially useful for devices powered from a permanently live OBD port, which never enter deep sleep.
The engine state is taken from the `engineRunning` sensor of the standard profile, without it OBD data is never
throttled.

## Configure Sensors

The following sensors are included in the supplied standard profile:

* Ambient Temperature
* Battery Voltage
* Calculated average speed
* Calculated consumption
* Calculated consumption per 100km
* Calculated driven distance
* Check Engine Light
* Engine Coolant Temperature
* Engine Load
* Engine Running
* Fuel Level
* Fuel Rate
* Intake Air Temperature
* Kilometer per Hour
* Mass Air Flow
* Odometer
* Oil Temperature
* Pedal Position
* Revolutions per minute
* Throttle
* Top Speed ;-)

Diagnostic Output on all profiles:

* CPU Temperature (ESP)
* Free Memory (ESP)
* GPS Location (only for A76xx)
* GSM Location
* Signal Quality
* Uptime

<p>
<img width="200" alt="Sensors1" src="assets/obd2-mqtt-ha-01.png">
<img width="200" alt="Sensors2" src="assets/obd2-mqtt-ha-02.png">
</p>

More profiles can be found [here](profiles).

### Custom OBD States

On the OBD tab you can adjust the required states and upload and/or download the current profile.
There two types of states, __READ__ and __CALC__, both can be a value type of __BOOL__, __FLOAT__ or __INT__.

<p>
<img width="200" alt="OBD1" src="assets/obd2-mqtt-obd-01.png">
<img width="200" alt="OBD2" src="assets/obd2-mqtt-obd-02.png">
</p>

Options:

* **enabled**

  the state is enabled

* **visible**

  the state is visible

* **Measurement**

  if the state is a measurement

* **Diagnostic**

  the state should be displayed as a diagnostic field

* **Interval**

  the update interval or -1 for onetime update

* **Name**

  the state name, only letters, numbers and underscore are allowed

* **Description**

  the state description, is shown in Home Assistant as field description

* **Icon**

  the state icon name without leading __mdi:__

* **Sensor Device Class**

  the sensor device class, [see](https://developers.home-assistant.io/docs/core/entity/sensor/)

* **Unit**

  the unit for device class or custom one

#### READ

The READ state is used to read PIDs, either using an internal function or by setting the PID codes, response, and value
changes. The PID codes must be entered in decimal __NOT__ hexadecimal.<br />
Option __scale factor__ can be a mathematical expression.<br />

##### Example

with internal function:

```json
{
  "type": 0,
  "valueType": "float",
  "enabled": true,
  "visible": true,
  "interval": 30000,
  "name": "batteryVoltage",
  "description": "Battery Voltage",
  "icon": "battery",
  "unit": "V",
  "deviceClass": "voltage",
  "measurement": true,
  "diagnostic": false,
  "readFunc": "batteryVoltage"
}
```

or with PID codes and value changes:

```json
{
  "type": 0,
  "valueType": "int",
  "enabled": true,
  "visible": true,
  "interval": 100,
  "name": "rpm",
  "description": "Revolutions per minute",
  "icon": "engine",
  "measurement": true,
  "diagnostic": false,
  "pid": {
    "service": 1,
    "pid": 12,
    "numResponses": 1,
    "numExpectedBytes": 2,
    "scaleFactor": "1.0 / 4.0",
    "bias": 0
  }
}
```

#### CALC

The CALC state can be used to calculate a value based on other states.

##### Example

```json
{
  "type": 1,
  "valueType": "float",
  "enabled": true,
  "visible": true,
  "interval": 100,
  "name": "distanceDriven",
  "description": "Calculated driven distance",
  "icon": "map-marker-distance",
  "unit": "mi",
  "deviceClass": "distance",
  "measurement": true,
  "diagnostic": false,
  "expr": "$distanceDriven + ($speed.ov + $speed) / 2 / 3600 * ($millis - $distanceDriven.lu) / 1000",
  "value": {
    "func": "toMiles"
  }
}
```

##### Expression

Within an expression, all mathematical operators are allowed as well as binary operator __&__ (and) and __|__ (or),
other states can be used to calculate the value. To do this use the state name with a leading __$__.<br />
It is also possible to use previous values and stored timestamps for this purpose.

Variables and it's substates:

* **$millis**<br />
  *predefined*

  the current timestamp

* **$var**<br />

  the current value

* **$var.ov**<br />

  the previous value

* **$var.pu**<br />

  the previous updated timestamp

* **$var.lu**<br />

  the last updated timestamp

* **$var.b[index]{:[index]}**<br />

  extract byte or a byte array from raw payload<br />
  <br />
  for single byte specify the index, starting from 1<br />
  for a byte array, specify the start index followed by a colon and the end index

There are also some internal mathematical functions like:

single parameter functions:

* sin, cos, tan
* asin, acos, atan
* sinh, cosh, tanh
* asinh, acosh, atanh
* ln, log, exp
* sqrt, sqr
* round, floor

two parameter functions:

* min, max
* shl, shr - shift logical left/right

as well as internal functions:

* __afRatio__ - air flow ratio by fuel type
* __density__ - density by fuel type
* __numDTCs__ - number of DTCs, is required to call monitor status first.
  see [default profile](profiles/states-imperial.json)

##### Value Format

Can be used with simple __printf__ compatible expression, such as %d for __int__ or %.2f for __float__ output. If you
leave this field blank, the default values are used.<br />
Or you can use the format expression to perform some calculations. Within this expression, only $value (for the current
value) is allowed.
There are also some built-in functions for formatting values.

* **toBitStr**<br />

  Format as Bit String

* **toMiles**<br />

  Convert km to mi

* **toGallons**<br />

  Convert L to gal

* **toMPG**<br />

  Convert L/100km to MPG

* **payload**<br />

  Output raw payload
