# Sensor Clock Demo Project

An LCD clock with a humidity and temperature sensor assembled on a breadboard.
A simple demo project using an Arduino UNO R4 WiFi to teach myself some embedded development.

### Demo
*insert gif here*

### Features
- Drives a simple DHT11 sensor and displays its readings on an LCD screen
- Connects to local WiFi using Arduino UNO R4's WiFi module and fetches the current global time from `pool.ntp.org` (162.159.200.123)
- Sets up an RTC with the fetched time and displays it on the LCD screen
- Uses a button to switch between time and sensor readings displays on the LCD
- Uses the integrated Arduino UNO R4 WiFi LED matrix to display complementary graphics, such as a loading indicator or which screen the LCD is currently displaying
*Note: The current hard-code setup adjusts for UTC+2 Daylight Savings Time*

### Hardware List (BOM)

- 1x Arduino_UNO_R4_WiFi_Microcontroller
- 1x LED_ARGB
- 1x HY1602E
- 1x Potentiometer
- 1x 4.7K
- 3x 220
- 1x 10K
- 1x SW_Push_Open_Dual
- 1x DHT11

### Pinout Table

| Arduino Pin | Connection | Connection Component |
| ------------- | -------------- | -------------- |
| R2 | DATA | DHT11 |


### Schematic

### Build and upload instructions

### Usage


