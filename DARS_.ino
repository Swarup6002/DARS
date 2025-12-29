/*******************************************************************************
 * ROBUST ACCIDENT DETECTION (Non-Blocking GPS + Noise Filter)
 ******************************************************************************/
#include <WiFi.h>
#include <Wire.h>
#include <MPU6050.h>
#include <TinyGPSPlus.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <time.h>

// 1. SETTINGS
#define WIFI_SSID "moto"
#define WIFI_PASSWORD "swastik.."
const char* PUSHBULLET_TOKEN = "Paste_Your_Pushbullet_key";//#create the key at Pushbullet website



// 2. PINS
#define GPS_RX 18 // Connect to GPS TX
#define GPS_TX 19 // Connect to GPS RX
#define BUZZER_PIN 4
#define SAFE_SWITCH_PIN 23

// 3. TUNING
// We use a counter now, so we can lower the threshold safely.
// 2.0G is a good balance for wall hits.
float CRASH_THRESHOLD = 2.0; //change as you need 
int SENSITIVITY_COUNTER = 0; // Counts consecutive impacts

// 4. OBJECTS & VARS
HardwareSerial GPS(2);
TinyGPSPlus gps;
MPU6050 mpu;

float offset_x = 0;
float offset_y = 0;
unsigned long lastAlert = 0;

const String FALLBACK_MAP_LINK = "Paste the default location if satellite don't get connect"; 
const String FALLBACK_SPEED = "2.1 km/h";

// --- HELPER FUNCTIONS ---
void buzzerOn()  { digitalWrite(BUZZER_PIN, HIGH); }
void buzzerOff() { digitalWrite(BUZZER_PIN, LOW); }

String getTimeStamp() {
  struct tm t;
  if (!getLocalTime(&t)) return "TIME_NOT_SET";
  char buf[30];
  strftime(buf, sizeof(buf), "%d-%m-%Y %H:%M:%S", &t);
  return String(buf);
}

bool sendPushbullet(String title, String body) {
  if (WiFi.status() != WL_CONNECTED) return false;
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  body.replace("\n", "\\n");
  http.begin(client, "https://api.pushbullet.com/v2/pushes");
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Authorization", "Bearer " + String(PUSHBULLET_TOKEN));
  String payload = "{\"type\":\"note\",\"title\":\"" + title + "\",\"body\":\"" + body + "\"}";
  int code = http.POST(payload);
  http.end();
  return (code == 200 || code == 201);
}

void calibrateMPU() {
  Serial.println("Calibrating... DO NOT MOVE!");
  long total_x = 0;
  long total_y = 0;
  for(int i=0; i<100; i++) {
    int16_t ax, ay, az;
    mpu.getAcceleration(&ax, &ay, &az);
    total_x += ax; total_y += ay;
    delay(10);
  }
  offset_x = total_x / 100.0;
  offset_y = total_y / 100.0;
  Serial.println("Calibration Done.");
  buzzerOn(); delay(100); buzzerOff();
}

void handleAccident() {
  Serial.println("\n!!! IMPACT DETECTED !!!");
  for(int i=0; i<3; i++) { buzzerOn(); delay(100); buzzerOff(); delay(100); }
  
  String msg = "🚨 Accident Detected!\nTime: " + getTimeStamp();
  // --- ADDED PHONE NUMBER HERE ---
  msg += "\Contact NO.: *********";
  
  String currentSpeed = FALLBACK_SPEED;
  if (gps.speed.isValid()) currentSpeed = String(gps.speed.kmph()) + " km/h";
  msg += "\nSpeed: " + currentSpeed;

  if (gps.location.isValid()) {
    msg += "\nLocation: http://googleusercontent.com/maps.google.com/?q=" + 
           String(gps.location.lat(), 6) + "," + String(gps.location.lng(), 6);
  } else {
    msg +=" \nLocation"+ FALLBACK_MAP_LINK;
  }
  
  Serial.println("Sending Alert...");
  sendPushbullet("ACCIDENT ALERT", msg);

  bool safe = false;
  Serial.println("Waiting for Safe Button...");
  unsigned long waitStart = millis();
  while(millis() - waitStart < 10000) {
    if (digitalRead(SAFE_SWITCH_PIN) == LOW) {
      delay(50); 
      if (digitalRead(SAFE_SWITCH_PIN) == LOW) { safe = true; break; }
    }
  }

  if (safe) {
    buzzerOn(); delay(100); buzzerOff(); delay(100); buzzerOn(); delay(100); buzzerOff();
    sendPushbullet("SAFE", "👍 Driver confirmed SAFE.");
    Serial.println("Driver Confirmed Safe.");
  }
}

// --- SETUP ---
void setup() {
  Serial.begin(115200);
  
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(SAFE_SWITCH_PIN, INPUT_PULLUP);
  
  // Motor pins off
  pinMode(32, OUTPUT); pinMode(33, OUTPUT);
  pinMode(26, OUTPUT); pinMode(27, OUTPUT);
  digitalWrite(32, LOW); digitalWrite(33, LOW);
  digitalWrite(26, LOW); digitalWrite(27, LOW);

  Wire.begin(21, 22);
  mpu.initialize();
  mpu.setFullScaleAccelRange(MPU6050_ACCEL_FS_16); 

  GPS.begin(9600, SERIAL_8N1, GPS_RX, GPS_TX);

  Serial.print("WiFi: "); Serial.println(WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int retry = 0;
  while(WiFi.status() != WL_CONNECTED && retry < 20) {
    delay(500); Serial.print("."); retry++;
  }
  if(WiFi.status() == WL_CONNECTED) {
    Serial.println(" Connected!");
    configTime(19800, 0, "pool.ntp.org");
  }
  calibrateMPU();
}

// --- LOOP (OPTIMIZED) ---
void loop() {
  // 1. NON-BLOCKING GPS READ
  // We only read GPS for 2 milliseconds max. 
  // This prevents the code from "sleeping" during a crash.
  unsigned long gpsStart = millis();
  while (GPS.available() && millis() - gpsStart < 2) {
    gps.encode(GPS.read());
  }
  
  // 2. MPU READ
  int16_t ax, ay, az;
  mpu.getAcceleration(&ax, &ay, &az);
  
  // Calculate Horizontal Force
  float ax_g = (ax - offset_x) / 2048.0;
  float ay_g = (ay - offset_y) / 2048.0;
  float impact_force = sqrt(sq(ax_g) + sq(ay_g));

  // --- DEBUG EVERY 500ms ---
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint > 500) {
    // Only print if there is some movement (Force > 0.5) to keep screen clean
    if (impact_force > 0.5) {
       Serial.print("G-Force: "); Serial.println(impact_force);
    }
    lastPrint = millis();
  }

  // 3. NOISE FILTER DETECTION LOGIC
  // We need 2 consecutive checks to confirm a crash.
  // This ignores random vibration spikes.
  
  if (impact_force >= CRASH_THRESHOLD) {
    SENSITIVITY_COUNTER++; // We found a high force!
  } else {
    SENSITIVITY_COUNTER = 0; // It was just a glitch, reset.
  }

  // Trigger only if we have confirmed the crash AND not alerted recently
  // Changing ">= 2" means we need 2 loops of high force (about 5-10ms of impact)
  if (SENSITIVITY_COUNTER >= 2 && millis() - lastAlert > 15000) {
    lastAlert = millis();
    SENSITIVITY_COUNTER = 0;
    handleAccident();
  }
  
  // Tiny delay to keep loop stable but fast
  delay(5); 
}

