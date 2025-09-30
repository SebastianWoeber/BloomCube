//Gyro Sensor init

#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>

Adafruit_MPU6050 mpu;

//rgb leds init

#include <Adafruit_NeoPixel.h>

#define PIN 5
#define NUMPIXELS 9

Adafruit_NeoPixel pixels(NUMPIXELS, PIN, NEO_RGB + NEO_KHZ800);
bool colorChanged = false;

//clock init

#include <TM1637Display.h>
#include <Arduino.h>

#define CLK 18
#define DIO 19

TM1637Display display(CLK, DIO);

bool showColon = true;

unsigned long lastSecTick = 0;

#define BTN_UP   15   // Button 1 (up)
#define BTN_NEXT 2   // Button 2 (next)
#define BTN_DOWN 4   // Button 3 (down)

unsigned long lastMillis = 0;
unsigned long restMillis = 0;

int hours = 12; // start time
int mins  = 31;
int secs  = 0;

int wakeHours = 12; // wakey wakey time
int wakeMins = 32;

int currentPos = 0;              // Cursor position (0–3)
bool blinkState = false;         // visibility of cursor

unsigned long lastBlink = 0;
unsigned long lastSecond = 0;
unsigned long lastInput = 0;
bool changed = true;
const unsigned long timeout = 15000; // 15 timeout of buttons

#define MIC_PIN 34
uint32_t currentColor = 0;
int threshold = 350;   // sensitivity of mic threshold

//wlan init
#include <WiFi.h>

const char* ssid = "SSID"; // Wlan name
const char* password = "PASSWORD"; // Wlan password

WiFiServer server(5000); // PORT
WiFiClient clients[9]; // plant array 

uint8_t colors[9][3] = {
  { 0, 0, 0}, // 1. LED
  { 0, 0, 0}, // 2. LED
  { 0, 0, 0}, // ...
  { 0, 0, 0}, 
  { 0, 0, 0}, 
  { 0, 0, 0}, 
  { 0, 0, 0},
  { 0, 0, 0}, // 8. LED
  { 0, 0, 0}  // 9. LED
};


unsigned long lastSendTime = 0;
const unsigned long interval = 3000; // 3 Sekunden

void setup() {
  Serial.begin(9600);
  pixels.begin();
  for(int i=0;i<4;i++){ // To show the cube starts initializing
    if(i%2==0){
      for(int i=0; i<NUMPIXELS; i++) {
          pixels.setPixelColor(i, 0,70,0);
      }
    }else{
      for(int i=0; i<NUMPIXELS; i++) {
          pixels.setPixelColor(i, 0,0,0);
      }
    }
    pixels.show();
    delay(70);
  }

  if (!mpu.begin()) { //to check if the MPU is connected
    Serial.println("Failed to find MPU6050 chip");
    while (1) {
      delay(10);
    }
  }
  //parse settings to the MPU
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  Serial.println("MPU6050 ready");

  //setup the buttons with internal pullup resistor
  pinMode(BTN_UP, INPUT_PULLUP);
  pinMode(BTN_NEXT, INPUT_PULLUP);
  pinMode(BTN_DOWN, INPUT_PULLUP);

  //start the wifi and check if it is available
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWLAN verbunden!");
  Serial.print("Server IP: ");
  Serial.println(WiFi.localIP());
  server.begin();

  // show that the cube finished initializing
  for(int i=0; i < 4; i++){
    if(i%2==0){
      for(int i=0; i < NUMPIXELS; i++) {
          pixels.setPixelColor(i, 70,0,0);
      }
    }else{
      for(int i=0; i<NUMPIXELS; i++) {
          pixels.setPixelColor(i, 0,0,0);
      }
    }
    pixels.show();
    delay(10);
  }
  // and turning the leds off
  for(int i=0; i < NUMPIXELS; i++) {
    pixels.setPixelColor(i, 0,0,0);
  }
  pixels.show();
  lastMillis = millis();  // start timing
}

uint32_t getDaylightColor(int h) {
  if (h >= 6 && h < 9) { 
    // morning: warm orange
    return pixels.Color(255, 100, 20);
  } else if (h >= 9 && h < 17) { 
    // noon: white/blue
    return pixels.Color(180, 200, 255);
  } else if (h >= 17 && h < 20) { 
    // evening: warm yellow
    return pixels.Color(255, 150, 40);
  } else { 
    // night: off
    return pixels.Color(0, 0, 0);
  }
}

bool buttonPressed(int pin) {
  static unsigned long lastPress[10];
  static bool lastState[10];

  bool state = !digitalRead(pin);
  if (state && !lastState[pin] && millis() - lastPress[pin] > 200) { // have a delay between button presses
    lastPress[pin] = millis();
    lastState[pin] = true;
    return true;
  }
  if (!state) lastState[pin] = false;
  return false;
}

// --- Digit anpassen ---
void adjustDigit(int pos, int dir) {
  if (pos == 0) { // hours tens place
    wakeHours += dir * 10;
  } else if (pos == 1) { // hours ones place
    wakeHours += dir;
  } else if (pos == 2) { // hours ones place
    wakeMins += dir * 10;
  } else if (pos == 3) { // minutes ones place
    wakeMins += dir;
  }

  if (wakeHours < 0) wakeHours = 23;
  if (wakeHours > 23) wakeHours = 0;
  if (wakeMins < 0) wakeMins = 59;
  if (wakeMins > 59) wakeMins = 0;
}

void loop() {

  // clock running
  unsigned long now = millis();
  unsigned long elapsed = now - lastMillis;
  lastMillis = now;
  elapsed += restMillis; // add the rest time from the last loop call
  if (elapsed >= 1000) {
    secs += elapsed / 1000; // add the elapsed time
    restMillis = elapsed % 1000;  // hold the rest of the time which is under one second
  } else {
    restMillis = elapsed;         //  same here
  }

  if (secs >= 60) {
    mins += secs / 60;
    secs = secs % 60;
  }
  if (mins >= 60) {
    hours += mins / 60;
    mins = mins % 60;
  }
  if (hours >= 24) {
    hours = hours % 24;
  }

  // read MPU data acceleration, gravitation and temperature
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  int dice=0;
  int X = a.acceleration.x;
  int Y = a.acceleration.y;
  int Z = a.acceleration.z;
  
  int maxVal = abs(X); // check for wich orientation

  if (abs(Y) > maxVal){
    if(Y >=0){
      Serial.println("Y+ wakey wakey");
      dice=2;
    }else{
      Serial.println("Y- water");
      dice=1;
    }
    maxVal = abs(Y);
  } 
 
  if (abs(Z) > maxVal){
    if(Z >=0){
      Serial.println("Z+ nothing");
      dice=0;
    }else{
      Serial.println("Z- sleep, also nothing");
      dice=5;
    }
    maxVal = abs(Z);
  }
  
  if(maxVal==abs(X)){
    if(X >=0){
      Serial.println("X+ daylight");
      dice=4;
    }else{
      Serial.println("X- party");
      dice=3;
    }
  }
  if(dice==1){//water
    if (!clients[8] || !clients[8].connected()) {
      WiFiClient newClient = server.available();
      if (newClient) {

        for (int i = 0; i < 9; i++) {
          if (!clients[i] || !clients[i].connected()) {
            clients[i] = newClient;
            Serial.println("new client connected!");
            break;
          }
        }
      }
    }

    // A msg will be sent every 3 Seconds, if the client is connected
    if(millis() - lastSendTime >= interval){
      lastSendTime = millis();
    
      for (int i = 0; i < 9; i++) {
        if (clients[i] && clients[i].connected()) {
          String msg = "waterlevel\n";
          clients[i].print(msg);

          unsigned long startTime = millis();
          while (!clients[i].available()) {
            if (millis() - startTime > 300) { // 300ms Timeout
              Serial.println("no anwser yet.");
              break;
            }
          }

          if (clients[i].available()) {
            String reply = clients[i].readStringUntil('\n');
            reply.trim();
            delay(50);
            Serial.print("Plant ");
            Serial.print(i);
            Serial.println(" is " + reply);
            if (reply.equals("dry")) {
              colorChanged=true;
              colors[i][0]=255;
              colors[i][1]=20;
              colors[i][2]=20;
            }else if(reply.equals("slight")) { // color yellow
              colorChanged=true;
              colors[i][0]=255;
              colors[i][1]=255;
              colors[i][2]=20;
            }else if(reply.equals("perfect")){ // color green
              colorChanged=true;
              colors[i][0]=20;
              colors[i][1]=255;
              colors[i][2]=20;
            }else if(reply.equals("wet")){// color purple
              colors[i][0]=20;
              colors[i][1]=128;
              colors[i][2]=128;
            }
          }
        }
        delay(10);
      }
    }
  }else if(dice!=4&&dice!=3){
    colorChanged=true;
    for(int i=0; i<NUMPIXELS; i++) {
      colors[i][0]=0;
      colors[i][1]=0;
      colors[i][2]=0;
    }
  }
  unsigned long currentMillis = millis();
  if(dice==2){//wakey wakey
  
    if (buttonPressed(BTN_NEXT)) {
      currentPos = (currentPos + 1) % 4;
      lastInput = millis();
      changed=true;
    }

    if (buttonPressed(BTN_UP)) {
      adjustDigit(currentPos, +1);
      lastInput = millis();
      changed=true;
    }

    if (buttonPressed(BTN_DOWN)) {
      adjustDigit(currentPos, -1);
      lastInput = millis();
      changed=true;
    }

    if (millis() - lastSecTick >= 1000) {// flash the digit every second and colon
      lastSecTick = millis();
      showColon = !showColon;
      blinkState = !blinkState;
      changed=true;
    }

    if (millis() - lastInput >= timeout) {//clear the display after timeout is reached
      changed=false;
      display.clear();
    }

    if(changed){
      changed = false;
      uint8_t segs[4];
      int digits[4] = {wakeHours / 10, wakeHours % 10, wakeMins / 10, mins % 10};

      for (int i = 0; i < 4; i++) {
        if (i == currentPos && !blinkState) {
          segs[i] = 0x00; // current digit should flash on and off
        } else {
          segs[i] = display.encodeDigit(digits[i]);
        }
      }
      
      uint8_t colonMask = showColon ? 0b01000000 : 0;
      display.setBrightness(0x0f); 
      display.setSegments(segs);
      display.showNumberDecEx(wakeHours * 100 + wakeMins, colonMask , true);
    }
    
    if(hours>=wakeHours&&mins>=wakeMins&&mins<=wakeMins+5){
      colorChanged=true;
      for(int i=0;i<NUMPIXELS;i++){
        colors[i][0]=255;
        colors[i][1]=100;
        colors[i][2]=20;
      }

    }
  }else{
    display.clear();
  }

  if(dice==3){//party
    int micValue = analogRead(MIC_PIN);
    // if the read crosses over the threshold new color
    if (micValue > threshold) {
      int brightness = map(micValue, 0, 512, 10, 255);
      pixels.setBrightness(brightness);
      currentColor = pixels.Color(random(0, 255), random(0, 255), random(0, 255));
    }

    for (int i = 0; i < NUMPIXELS; i++) {
      pixels.setPixelColor(i, currentColor);
    }
    Serial.println("party");
    pixels.show();
    delay(50); //small delay 
  }

  if(dice==4){//daylight

    uint32_t color = getDaylightColor(hours);

    for (int i = 0; i < NUMPIXELS; i++) {
      pixels.setPixelColor(i, color);
    }
    Serial.println("daylight");
    pixels.show();
  }
  if(dice==5){//sleep
    //do nothing
  }

  if(colorChanged){
    colorChanged=false;
    for(int i=0;i<9;i++){
      pixels.setPixelColor(i, colors[i][0],colors[i][1],colors[i][2]);
    }
    pixels.show();
  }
}
