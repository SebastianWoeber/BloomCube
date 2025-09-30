#include <WiFi.h>

const char* ssid = "SSID"; // Wlan name
const char* password = "PASSWORD"; // Wlan password

char serverIP[16]; // = "192.168.178.xx"; // Server-IP

const uint16_t serverPort = 5000;

float Vref = 3.3;  // reference voltage of ESP32

WiFiClient client;

#include <Adafruit_NeoPixel.h>

#define PIN 5
#define NUMPIXELS 1

Adafruit_NeoPixel pixels(NUMPIXELS, PIN, NEO_RGB + NEO_KHZ800);

#define wetSoil 1400   // Define max value we consider soil 'wet'
#define drySoil 2400   // Define min value we consider soil 'dry'
#define goodSoil 1900   // Define min value we consider soil 'perfect'

// Define analog input
#define sensorPin 34

void setup() {  
  Serial.begin(9600);
  pixels.begin();
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWLAN connected! enter ServerIP");
  while (Serial.available() == 0) {
    delay(1000);
  }

  String input = Serial.readStringUntil('\n');
  input.trim();
  input.toCharArray(serverIP, sizeof(serverIP));
}

void loop() {
  
  float moisterV = ((analogRead(sensorPin) / 4095.0) * Vref) * 1000;       // calculate milli voltage

  Serial.print("Moister voltage: ");
  Serial.println(moisterV);
 
  Serial.println();
  delay(1000);

  if (!client.connected()) {
    Serial.println("disconnected from Server, trying again...");
    connectToServer();
    delay(1000);
    return;
  }
  
  if (client.available()) { // Cube sent a message
    String serverMsg = client.readStringUntil('\n');
    Serial.println("Msg from the server: " + serverMsg);
    if (moisterV < wetSoil) {
      pixels.setPixelColor(0, 20,128,128);
      pixels.show();
      client.println("wet");
    } else if(moisterV >= wetSoil && moisterV < goodSoil) {
      client.println("perfect");
      pixels.setPixelColor(0, 20,255,20);
      pixels.show();
    } else if(moisterV >= goodSoil && moisterV < drySoil){
      client.println("slight");
      pixels.setPixelColor(0, 255,255,22);
      pixels.show();
    } else if(moisterV >= drySoil){
      client.println("dry");
      pixels.setPixelColor(0, 255,20,20);
      pixels.show();
    }
    Serial.println("msg sent");
  }

  delay(100);
  
}

void connectToServer() {
  while (!client.connect(serverIP, serverPort)) {
    Serial.println("Connection failed trying again in 1 second...");
    delay(1000);
  }
  Serial.println("connected with the Server!");
}
