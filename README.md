# Sensor Clock Demo Project

An LCD clock with a humidity and temperature sensor assembled on a breadboard.
A simple demo project using an Arduino UNO R4 WiFi to teach myself some embedded development.

## Demo
![Working Project](resources/demo.gif)

### LED Matrix Screens
![Sensor Screen](resources/sensor_led_matrix.JPG)
*The image displayed on the LED matrix when sensor readings are being displayed*

![Clock Screen](resources/clock_led_matrix.JPG)
*The image displayed on the LED matrix when clock data is being displayed*

## Features
- Drives a simple DHT11 sensor and displays its readings on an LCD screen
- Connects to local WiFi using Arduino UNO R4's WiFi module and fetches the current global time from `pool.ntp.org` (162.159.200.123)
- Sets up an RTC with the fetched time and displays it on the LCD screen
- Uses a button to switch between time and sensor readings displays on the LCD
- Uses the integrated Arduino UNO R4 WiFi LED matrix to display complementary graphics, such as a loading indicator or which screen the LCD is currently displaying
*Note: The current hard-code setup adjusts for UTC+1*

## Hardware List

| Component | Quantity | Value | Comment |
| ----- | ----- | ----- | ----- |
| Arduino UNO R4 WiFi | 1 | - | Main microcontroller board | 
| HY1602E | 1 | - | 16x2 LCD Screen
| LED_ARGB | 1 | - | Common Annode RGB LED for status display |
| Potentiometer | 1 | $\approx 2k\Omega$ | For adjusting LCD screen brightness |
| Resistor | 3 | $220\Omega$ | LED current limiting |
| Resistor | 1 | $4.7\text{k}\Omega$ | Keeps the data line high in order to enable communication between the Arduino and the DHT11 |
| Resistor | 1 | $10\text{k}\Omega$ | Button pull-up resistor |
| SW_Push_Open_Dual | 1 | - | Tact button for switching between sensor and clock output screens |
| DHT11 | 1 | - | Temperature and humidity sensor 
| Breadbord | 1 | - | Prototype assembly |
| Jumper wires | - | - | Prototype assembly |
| USB power supply | 1 | 5V | Powers the Arduino |

**Power**: The project is powered through the Arduino's USB connection at 5V.

## Pinout Tables

### Arduino Pinout
| Arduino Pin | Component Pin | Component | Comment |
| ------------- | -------------- | -------------- | ---- |
| D2 | DATA | DHT11 | - |
| GND | GND | DHT11 | - |
| +5V | VDD | DHT11 | - |
| +5V | DATA | DHT11 | via $4.7k\Omega$ resistor |
| D6 | R | LED_ARGB | via $220\Omega$ resistor |
| D5 | G | LED_ARGB | via $220\Omega$ resistor |
| D4 | B | LED_ARGB | via $220\Omega$ resistor |
| +5V | 1 | LED_ARGB | - |
| D12 | DB7 | HY1602E | - |
| D11 | DB6 | HY1602E | - |
| D10 | DB5 | HY1602E | - |
| D9 | DB4 | HY1602E | - |
| D8 | E | HY1602E | - |
| D7 | RS | HY1602E | - |
| +5V | VDD | HY1602E | - |
| GND | VSS | HY1602E | - |
| D3 | 2 | SW_Push_Open_Dual | - |
| +5V | 2 | SW_Push_Open_Dual | via $10k\Omega$ resistor |
| GND | 1 | SW_Push_Open_Dual | - |
| +5V | 3 | R1 | - |
| GND | 1 | R1 | - |

### Other Components Pinout
| Component From | Connection From | Component To | Connection To | Comment |
| ---- | ----- | ----- | ----- | ---- |
| HY1602E | Vo | Potentiometer | 2 | Set to $\approx2k\Omega$


## Schematic
[Circuit Schematic PDF](hardware/circuit-diagram.pdf)
![Circuit Schematic Image](hardware/circuit_diagram.png)

## Build instructions

### Required software and libraries
- Arduino IDE (2.3.11 or later)
- Arduino UNO R4 Boards Package (1.6.0 or later)
- ArduinoBLE (2.1.1 or later)
- LiquidCrystal (by Adafruit) (1.0.7 or later)
- Adafruit Unified Sensor (1.1.15 or later)

*Also install the dependencies of the libraries*
*Arduino IDE is at least what I used for the development of this project, feel free to flash the board however you like*

### Build
Source the components and connect them all together according to the circuit schematic (I used a breadboard). It might be a good idea to first connect the LCD by itself with some sample program to find the right amount of resistance on the potentiometer to make the screen readable.

### Upload the firmware
1. Copy `firmware/arduino_secrets.h.example` into `firmware/arduino_secrets.h` and set your WiFi SSID and password.
2. Open `main.ino` in Arduino IDE
3. Select **Tools -> Board -> Arduino UNO R4 WiFi**
4. Select the correct serial port under **Tools -> Port** (9600 baud)
5. Click **Upload**
6. With the board flashed wait for it to connect to the internet. It will display a circle loading icon on the LED matrix and a corresponding message on the LCD screen while waiting for the connection. If you suspect an error has occured, look at the message on the LCD screen and check the serial monitor at 9600 baud. 

Additionally, an RGB LED has been included as yet another status indicator, with red signifying an error, yellow being used as waiting for connection, and green stating that the code has not detected any issues.

## Usage

With the board set up you can see the DHT11 sensor readings by default, with humidity at the top and the temperature at the bottom. Pressing the tact button connected in the circuit will make the LCD switch between displaying the sensor data and the current time (determined by an RTC set to the time it fetched from `pool.ntp.org`).

## Known Issues and Future Work
- For now it seems that the microcontroller's RTC is incrementing time faster than it actually should, so the longer the device is on the greater the gap between the time shown and actual time. An easy fix would be to add an option to re-fetch the time from the server or to see what is wrong with the clock timing but for a project of this scope I just decided to leave it as is.
- In my current configuration the tact button pins do not really like the breadboard I am using so switching screens is sometimes unresponsive. This is also paired with the feeling that the interrupt generated by the button sometimes does not switch the screen, although this might also be due to the loose connection. Anyways, improving button responsiveness would definitely be one of the things to work on further in this project.
- This is of course a demo / proof of concept in the current state, which is why the only documented build is on a breadboard, but, again, for this project it's good enough.

## Tinkercad Simulation
A Tinkercad simulation is available here:
https://www.tinkercad.com/things/03edq1jqFjM-simple-clock-sensor-station
>Note: Tinkercad links can become unavailable or private, so a screenshot of the circuit is also included in `hardware/tinkercad_screenshot.png`

## License
This project is licensed under the MIT license. See ['LICENSE'](LICENSE) for details.

## Credits
- Arduino documentation and examples
- KiCad for schematic design
- Tinkercad for initial circuit simulation
- Paul McWorther New Arduino Tutorials https://www.youtube.com/playlist?list=PLGs0VKk2DiYw-L-RibttcvK-WBZm8WLEP
