# BloomCube

## Software 
- Arduino IDE

## Hardware components
- ESP32
- Soil Moisture Sensor
- RGB LEDs
- 7-Segment Display (4-digit)
- Microphone Module
- Gyrosensor/Accelerometer sensor
- Buttons: Simple physical input for cube functions, ensuring usability beyond tilt detection.
- Internal WLAN Module (ESP32)
- Additional Materials: Breadboard solderplate, jumper wires, soldering tools and cardboard for
housing. While cardboard is used in the prototype stage, future iterations could use 3D-printed or
wooden casings for durability and aesthetics.

## Board libraries needed
- ESP32 Board Library by espressif

## Component libraries needed
- WiFi.h – for connecting to Wi-Fi networks and handling TCP communication.
- Adafruit MPU6050.h, Adafruit Sensor.h, Wire.h – for interacting with the gyroscope sensor.
- Adafruit NeoPixel.h – to control WS2812B LED strips.
- TM1637Display.h – for operating the 4x7 segment display.
