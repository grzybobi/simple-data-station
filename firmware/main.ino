#include <LiquidCrystal.h>
#include <DHT.h>
#include <RTC.h>
#include <WiFiS3.h>
#include <time.h>
#include <Arduino_LED_Matrix.h>
#include "arduino_secrets.h"
#include "led_matrix_screens.h"
#define Type DHT11

// network connection variables
char ssid[] = SECRET_SSID;
char pass[] = SECRET_PASS;
int keyIndex = 0;
int status = WL_IDLE_STATUS;
unsigned int localPort = 2390; // used to listen for UDP packets
IPAddress timeServer(162, 159, 200, 123); // pool.ntp.org NTP server
const int NTP_PACKET_SIZE = 48; 
byte packetBuffer[NTP_PACKET_SIZE]; // buffer to hold incoming and outgoing packets
WiFiUDP Udp; // A UDP instance to send and receive packets over UDP
// WiFiServer server(80);

// LCD variables
int rs = 7;
int en = 8;
int d4 = 9;
int d5 = 10;
int d6 = 11;
int d7 = 12;
LiquidCrystal lcd(rs, en, d4, d5, d6, d7);

// LED variables
const int pinRed = 6;
const int pinGreen = 5;
const int pinBlue = 4;

// DHT variables
int dhtPin = 2;
DHT HT(dhtPin, Type);
float humidity;
float tempC;
float tempF;
int setTime = 500;

// LED Matrix
ArduinoLEDMatrix matrix;

// button variables
int buttonPin=3; // needs to be either 2 or 3, since these are interrupt enabled on the UNO

// system variables
int dt=1000; // delay time, how often to refresh
RTCTime currentTime;
enum DisplaySetting { SENSOR, DATETIME };
// variable declared as volatile to make sure it is updated correctly
//because it is shared between the button ISR and the main program
volatile enum DisplaySetting currentScreen = SENSOR;


void setup() {
  // initialize serial and wait for port to open
  Serial.begin(9600);
  while (!Serial) {
    ;  // wait for serial port to connect
  }
  Serial.println("Microcontroller started...");

  // setup the lcd screen
  lcd.begin(16, 2);  // has to be column by row
  Serial.println("LCD screen set up");

  // setup the rgb led
  pinMode(pinRed, OUTPUT);
  pinMode(pinGreen, OUTPUT);
  pinMode(pinBlue, OUTPUT);

  // setup the matrix
  matrix.begin();

  // setup the dht11 sensor
  HT.begin();
  Serial.println("DHT sensor set up");

  // setup the button
  pinMode(buttonPin, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(buttonPin), handleButtonPress, RISING);


  // check for the WiFi module
  lcd.setCursor(0, 0);
  lcd.print("Setting up...");
  setLed("Yellow");
  if (WiFi.status() == WL_NO_MODULE) {
    Serial.println("Communication with the WiFi module failed!");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("WIFI ERROR");
    setLed("Red");
    while (true)
      ;  // don't continue
  }

  String fv = WiFi.firmwareVersion();
  if (fv < WIFI_FIRMWARE_LATEST_VERSION) {
    Serial.println("Please upgrade the WiFi module firmware");
  }

  // default address is 192.168.4.1
  // WiFi.config(IPAddress(192, 48, 56, 2));
  // Serial.print("Creating access point named: ");
  // Serial.println(ssid);

  // Create open network
  // status = WiFi.beginAP(ssid, pass);
  // if (status != WL_AP_LISTENING) {
  //   Serial.println("Creating access point failed");
  //   lcd.clear();
  //   lcd.setCursor(0, 0);
  //   lcd.print("WIFI ERROR");
  //   while (true)
  //     ;  // don't continue
  // }
  // else Serial.println("Access point created succesfully");

  // attempt to connect to WiFi network
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Connecting to");
  lcd.setCursor(0, 1);
  lcd.print("WiFi...");
  while(status != WL_CONNECTED) {
    Serial.print("Attempting to connect to SSID: ");
    Serial.println(ssid);
    status = WiFi.begin(ssid, pass);

    // wait 10 seconds for connection
    for(int i=0; i<20; i++) {
      matrix.renderBitmap(loadingFrames[i%7], 8, 12);
      delay(500);
    }
  }

  // start the web server on port 80
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Fetching time...");
  // server.begin();
  Serial.println("Connected to WiFi");
  setLed("Green");
  printWiFiStatus();
  Serial.println("\nStarting connection to server...");
  Udp.begin(localPort);

  // Get the current time from a time server
  struct tm* ptime;
  time_t unix_utc;
  Serial.println("Requesting current time from NTP");
  sendNTPpacket(timeServer); // Send an NTP packet to a time server
  // wait to see if a reply is available
  delay(1000);
  if (Udp.parsePacket()) {
    Serial.println("NTP packet received");
    // read the data from the packet
    Udp.read(packetBuffer, NTP_PACKET_SIZE);

    // the timestamp starts at byte 40 of the received packet
    // and is 4 bytes or 2 words long.

    unsigned long highWord = word(packetBuffer[40], packetBuffer[41]);
    unsigned long lowWord = word(packetBuffer[42], packetBuffer[43]);
    // combine the four bytes (two words) into a long integer
    // this is the NTP time (seconds since Jan 1 1900)
    unsigned long secsSince1900 = highWord << 16 | lowWord;
    // Unix time starts on Jan 1 1970. In seconds, that's 2208988800
    const unsigned long seventyYears = 2208988800ULL;
    unsigned long epoch = secsSince1900 - seventyYears; // epoch = unixTime
    // ptime->tm_sec+=epoch;
    unix_utc = (time_t)(secsSince1900-seventyYears);
    // hour = (epoch % 86400L) / 3600;
    // minutes = (epoch % 3600) / 60;
    // seconds = epoch % 60;
  }
  else Serial.println("NTP packet not received");

  // Simplification applied here: assuming that daylight savings time starts
  // at the beginning of Autumn and ends at the end of Winter
  ptime = gmtime(&unix_utc);
  int daylightSavingsOffset = 0;
  if(
    (ptime->tm_mon > 8 || (ptime->tm_mon == 8 && ptime->tm_mday >= 22)) ||
    (ptime->tm_mon < 2 || (ptime->tm_mon == 2 && ptime->tm_mday < 22))
  ) daylightSavingsOffset = 3600;
  else daylightSavingsOffset = 7200;
  time_t local = unix_utc + daylightSavingsOffset;
  ptime=gmtime(&local);


  // setup real time clock
  RTC.begin();
  RTCTime startTime(
    ptime->tm_mday, (Month)ptime->tm_mon, ptime->tm_year, ptime->tm_hour, 
    ptime->tm_min, ptime->tm_sec, (DayOfWeek)ptime->tm_wday, (SaveLight)(daylightSavingsOffset/7200)
  );
  RTC.setTime(startTime);
  Serial.println("RTC set up");
  lcd.clear();
}

void loop() {
  // noInterrupts();

  humidity = HT.readHumidity();
  tempC = HT.readTemperature();
  RTC.getTime(currentTime);

  // interrupts();
  // compare the previous status to the current status
  if (status != WiFi.status()) {
    // status has changed
    status = WiFi.status();

    if (status == WL_AP_CONNECTED) {
      Serial.println("Device connected to AP");
      setLed("Green");
    } else {
      Serial.println("Device disconnected from AP");
      setLed("Red");
    }
  }

  // Print the screen corresponding to current setting
  switch(currentScreen) {
    case SENSOR:
      printDhtReadings();
      matrix.renderBitmap(sensorFrame, 8, 12);
      break;
    case DATETIME:
      printDateTime();
      matrix.renderBitmap(timeFrame, 8, 12);
      break;
    default:
      printDhtReadings();
      matrix.renderBitmap(questionFrame, 8, 12);
      break;
  }

  delay(dt);
  lcd.clear();

  // listen for incoming clients and handle their requests
  // handleClientConnection(server.available());
}

// only goes off when the button rises from low to high
// so no need to handle the double value change (1 -> 0 -> 1)
void handleButtonPress() {
  if(currentScreen == SENSOR) currentScreen = DATETIME;
  else currentScreen = SENSOR;
}

void handleClientConnection(WiFiClient client) {
  if (client) {
    Serial.println("new client");
    // string to hold incoming data from the client
    String currentLine = "";
    while (client.connected()) {
      delayMicroseconds(10);  // this is required for the Arduino Nano RP2040 Connect
      // otherwise it loops os fast that SPI is never serverd
      if (client.available()) {
        char c = client.read();
        Serial.write(c);
        if (c == '\n') {
          // if the current line is blank, that means two newline characters
          // were read in a row. this marks the end of the client HTTP request
          // so a response needs to be sent back
          if (currentLine.length() == 0) {
            client.println("HTTP/1.1 200 OK");
            client.println("Content-type:text/html");
            client.println();
            client.println();
            break;  // break out of the while loop reading the client response
          } else {
            currentLine = "";
          }
        } else if (c != '\r') {
          currentLine += c;
        }
      }
    }

    client.stop();
    Serial.println("client disconnected");
  }
}

void printDhtReadings() {
  lcd.setCursor(0, 0);
  lcd.print("H: ");
  lcd.print(humidity);
  lcd.print(" %");
  lcd.setCursor(0, 1);
  lcd.print("T: ");
  lcd.print(tempC);
  lcd.print(" C");
}

void printDateTime() {
  lcd.setCursor(0, 0);
  // Print date (DD/MM/YY)
  int day = currentTime.getDayOfMonth();
  int month = Month2int(currentTime.getMonth());
  if(day < 10) lcd.print(0);
  lcd.print(day);
  lcd.print("/");
  if(month < 10) lcd.print(0);
  lcd.print(month);
  lcd.print("/");
  lcd.print(currentTime.getYear());
  lcd.setCursor(0, 1);
  // Print time (HH:MM:SS)
  int hour = currentTime.getHour();
  int minutes = currentTime.getMinutes();
  int seconds = currentTime.getSeconds();
  if(hour < 10) lcd.print(0);
  lcd.print(hour);
  lcd.print(":");
  if(minutes < 10) lcd.print(0);
  lcd.print(minutes);
  lcd.print(":");
  if (seconds < 10) lcd.print(0);
  lcd.print(seconds);
}

// void printDateTime() {
//   RTCTime currentTime;
//   // Keep refreshing for 10 seconds
//   for (int i = 0; i < 10; i++) {
//     lcd.setCursor(0, 0);
//     // Print date (DD/MM/YY)
//     RTC.getTime(currentTime);
//     int day = currentTime.getDayOfMonth();
//     int month = Month2int(currentTime.getMonth());
//     if(day < 10) lcd.print(0);
//     lcd.print(day);
//     lcd.print("/");
//     if(month < 10) lcd.print(0);
//     lcd.print(month);
//     lcd.print("/");
//     lcd.print(currentTime.getYear());
//     lcd.setCursor(0, 1);
//     // Print time (HH:MM:SS)
//     int hour = currentTime.getHour();
//     int minutes = currentTime.getMinutes();
//     int seconds = currentTime.getSeconds();
//     if(hour < 10) lcd.print(0);
//     lcd.print(hour);
//     lcd.print(":");
//     if(minutes < 10) lcd.print(0);
//     lcd.print(minutes);
//     lcd.print(":");
//     if (seconds < 10) lcd.print(0);
//     lcd.print(seconds);
//     delay(1000);
//     lcd.clear();
//   }
// }

// send an NTP request to the time server at the given address
unsigned long sendNTPpacket(IPAddress& address) {
  // set all bytes in the buffer to 0
  memset(packetBuffer, 0, NTP_PACKET_SIZE);
  // Initialize values needed to form NTP request
  packetBuffer[0] = 0b11100011;   // LI, Version, Mode
  packetBuffer[1] = 0;     // Stratum, or type of clock
  packetBuffer[2] = 6;     // Polling Interval
  packetBuffer[3] = 0xEC;  // Peer Clock Precision
  // 8 bytes of zero for Root Delay & Root Dispersion
  packetBuffer[12]  = 49;
  packetBuffer[13]  = 0x4E;
  packetBuffer[14]  = 49;
  packetBuffer[15]  = 52;

  // send a packet requesting a timestamp:
  Udp.beginPacket(address, 123); //NTP requests are to port 123
  Udp.write(packetBuffer, NTP_PACKET_SIZE);
  Udp.endPacket();
}

void printWiFiStatus() {
  // print the SSID of the network you're attached to:
  Serial.print("SSID: ");
  Serial.println(WiFi.SSID());

  // print your board's IP address:
  IPAddress ip = WiFi.localIP();
  Serial.print("IP Address: ");
  Serial.println(ip);

  // print the received signal strength:
  long rssi = WiFi.RSSI();
  Serial.print("signal strength (RSSI):");
  Serial.print(rssi);
  Serial.println(" dBm");
}

void setLed(String color) {
  // switch(color) {
  //   case "Red":
  //     analogWrite(pinRed, 255);
  //     analogWrite(pinGreen, 0);
  //     analogWrite(pinBlue, 0);
  //     break;
  //   case "Green":
  //     analogWrite(pinRed, 0);
  //     analogWrite(pinGreen, 255);
  //     analogWrite(pinBlue, 0);
  //     break;
  //   case "Blue":
  //     analogWrite(pinRed, 0);
  //     analogWrite(pinGreen, 0);
  //     analogWrite(pinBlue, 255);
  //     break;
  //   case "Yellow":
  //     analogWrite(pinRed, 255);
  //     analogWrite(pinGreen, 255);
  //     analogWrite(pinBlue, 0);
  //     break;
  //   default:
  //     analogWrite(pinRed, 255);
  //     analogWrite(pinGreen, 255);
  //     analogWrite(pinBlue, 255);
  //     break;
  // }
  if(color == "Red") {
    analogWrite(pinRed, 255-255);
    analogWrite(pinGreen, 255-0);
    analogWrite(pinBlue, 255-0);
  }
  else if (color == "Green") {
    analogWrite(pinRed, 255-0);
    analogWrite(pinGreen, 255-255);
    analogWrite(pinBlue, 255-0);
  }
  else if (color == "Blue") {
    analogWrite(pinRed, 255-0);
    analogWrite(pinGreen, 255-0);
    analogWrite(pinBlue, 255-255);
  }
  else if (color == "Yellow") {
    analogWrite(pinRed, 255-255);
    analogWrite(pinGreen, 255-255);
    analogWrite(pinBlue, 255-0);
  }
  else {
    analogWrite(pinRed, 255-255);
    analogWrite(pinGreen, 255-255);
    analogWrite(pinBlue, 255-255);
  }
}
