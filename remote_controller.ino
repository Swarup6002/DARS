/*
   ESP8266 RemoteXY Motor Control (Forward/Backward)
   Mode: Wi-Fi Access Point
   
   1. Upload this code.
   2. Connect phone to WiFi "RemoteXY" (Password: 12345678).
   3. Open RemoteXY app and connect.
*/

// ================= REMOTE XY CONFIGURATION ================= //
#define REMOTEXY_MODE__ESP8266WIFI_LIB_POINT
#include <ESP8266WiFi.h>

// WiFi Settings
#define REMOTEXY_WIFI_SSID "RemoteXY"
#define REMOTEXY_WIFI_PASSWORD "12345678"
#define REMOTEXY_SERVER_PORT 6377

#include <RemoteXY.h>

// GUI Configuration
#pragma pack(push, 1)
uint8_t RemoteXY_CONF[] = // 29 bytes
  { 255,2,0,0,0,22,0,19,0,0,0,0,31,1,106,200,1,1,1,0,
  5,22,68,60,60,32,2,26,31 };

struct {
  int8_t joystick_01_x;
  int8_t joystick_01_y;
  uint8_t connect_flag;
} RemoteXY;
#pragma pack(pop)

// ================= MOTOR PINS ================= //
// Right Motor
#define IN1 D1
#define IN2 D2

// Left Motor
#define IN3 D5
#define IN4 D6

void setup() 
{
  RemoteXY_Init(); 

  // Set motor pins as outputs
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  // Stop motors initially
  stopMotors();
}

void loop() 
{ 
  RemoteXY_Handler();

  // Get Joystick Y value (-100 to 100)
  int y = RemoteXY.joystick_01_y;
  
  // Map Joystick value to PWM speed (0 to 1023 for ESP8266)
  int speed = map(abs(y), 0, 100, 0, 1023);

  // Threshold to prevent buzzing at low speeds
  if (speed < 50) speed = 0;

  if (y > 5) {
    // FORWARD
    moveForward(speed);
  }
  else if (y < -5) {
    // BACKWARD
    moveBackward(speed);
  }
  else {
    // STOP
    stopMotors();
  }
}

// ================= MOTOR FUNCTIONS ================= //
void moveForward(int spd) {
  // Motor A Forward
  analogWrite(IN1, spd);
  analogWrite(IN2, 0);
  
  // Motor B Forward
  analogWrite(IN3, spd);
  analogWrite(IN4, 0);
}

void moveBackward(int spd) {
  // Motor A Backward
  analogWrite(IN1, 0);
  analogWrite(IN2, spd);
  
  // Motor B Backward
  analogWrite(IN3, 0);
  analogWrite(IN4, spd);
}

void stopMotors() {
  analogWrite(IN1, 0);
  analogWrite(IN2, 0);
  analogWrite(IN3, 0);
  analogWrite(IN4, 0);
}