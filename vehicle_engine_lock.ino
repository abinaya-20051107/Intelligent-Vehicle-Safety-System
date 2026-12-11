/*
  Intelligent Vehicle Engine Lock Using Alcohol, Eye Blink and Heart Rate Monitoring
  Board : ESP32 (Arduino IDE / Wokwi)
  Library needed: LiquidCrystal_I2C

  Pin connections
  ---------------
  MQ-3 alcohol sensor (AO) -> GPIO 34 (ADC1)
  Heart rate / pulse sensor -> GPIO 35 (ADC1)
  IR eye blink sensor (OUT) -> GPIO 32
  Relay module (IN)         -> GPIO 26
  Buzzer                    -> GPIO 27
  Red LED (with resistor)   -> GPIO 25
  16x2 LCD (I2C)            -> SDA GPIO 21, SCL GPIO 22 (address 0x27)

  Logic (same as the project PPT)
  --------------------------------
  Relay ON  = engine / DC motor runs
  Relay OFF = engine locked
  Alcohol above threshold     -> engine locked, buzzer + red LED ON
  Heart rate above 75 BPM     -> engine locked, buzzer + red LED ON
  Eyes closed for too long    -> engine locked, buzzer ON, red LED blinks
  When values return to normal the engine runs again.
  Data is sent to ThingSpeak every 15 seconds.
*/

#include <WiFi.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ---------------- Settings ----------------
#define SIMULATION_MODE true   // true  = Wokwi (potentiometer used for heart sensor)
                               // false = real pulse sensor with beat detection

#define ALCOHOL_PIN 34
#define HEART_PIN   35
#define EYE_PIN     32
#define RELAY_PIN   26
#define BUZZER_PIN  27
#define LED_PIN     25

const char* ssid     = "Wokwi-GUEST";
const char* password = "";
const char* apiKey   = "YOUR_THINGSPEAK_WRITE_API_KEY";   // do not share or upload your real key

// Thresholds. Alcohol value 100 is taken from the PPT.
// Check the real MQ-3 value in Serial Monitor and calibrate this number.
const int ALCOHOL_THRESHOLD = 100;
const int HEART_RATE_LIMIT  = 75;                 // BPM
const unsigned long DROWSY_TIME_MS = 2000;        // eyes closed this long = drowsy
const int EYE_CLOSED_LEVEL = LOW;                 // change to HIGH if your sensor is opposite
const unsigned long UPLOAD_INTERVAL_MS = 15000;   // ThingSpeak free account limit

// Status codes
const int STATUS_NORMAL  = 0;
const int STATUS_ALCOHOL = 1;
const int STATUS_HEART   = 2;
const int STATUS_DROWSY  = 3;

LiquidCrystal_I2C lcd(0x27, 16, 2);

// ---------------- Heart rate variables ----------------
int heartRate = 0;
int sigMax = 0, sigMin = 4095, beatThreshold = 2048;
bool pulseHigh = false;
unsigned long lastBeat = 0, lastSample = 0, lastWindowReset = 0;
unsigned long beatIntervals[5];
int beatIndex = 0, beatCount = 0;

// ---------------- Other variables ----------------
unsigned long eyeClosedSince = 0;
unsigned long lastLcd = 0, lastUpload = 0;

// Real pulse sensor: detect beats and calculate BPM
void updateHeartRate() {
  unsigned long now = millis();
  if (now - lastSample < 10) return;     // sample every 10 ms
  lastSample = now;

  int v = analogRead(HEART_PIN);
  if (v > sigMax) sigMax = v;
  if (v < sigMin) sigMin = v;

  // every 3 seconds update the beat threshold (middle of signal)
  if (now - lastWindowReset > 3000) {
    if (sigMax - sigMin > 200) beatThreshold = (sigMax + sigMin) / 2;
    sigMax = v;
    sigMin = v;
    lastWindowReset = now;
  }

  if (!pulseHigh && v > beatThreshold && (now - lastBeat) > 300) {
    pulseHigh = true;
    if (lastBeat != 0) {
      unsigned long interval = now - lastBeat;
      if (interval < 2000) {
        beatIntervals[beatIndex] = interval;
        beatIndex = (beatIndex + 1) % 5;
        if (beatCount < 5) beatCount++;
      }
    }
    lastBeat = now;
  }
  if (pulseHigh && v < beatThreshold - 50) pulseHigh = false;

  if (beatCount >= 3) {
    unsigned long sum = 0;
    for (int i = 0; i < beatCount; i++) sum += beatIntervals[i];
    heartRate = 60000UL / (sum / beatCount);
  }
  if (lastBeat != 0 && now - lastBeat > 3000) {   // no pulse for 3 seconds
    heartRate = 0;
    beatCount = 0;
  }
}

void sendToThingSpeak(int alcoholValue, int hr, int status) {
  if (WiFi.status() != WL_CONNECTED) return;

  HTTPClient http;
  String url = "http://api.thingspeak.com/update?api_key=" + String(apiKey) +
               "&field1=" + String(alcoholValue) +
               "&field2=" + String(hr) +
               "&field3=" + String(status);
  http.begin(url);
  int code = http.GET();
  if (code > 0) Serial.println("Data sent to ThingSpeak");
  else Serial.println("Error sending data");
  http.end();
}

void showLcd(int alcoholValue, int hr, int status) {
  char line1[17], line2[17];
  const char* msg;
  if (status == STATUS_ALCOHOL)      msg = "LOCK: ALCOHOL";
  else if (status == STATUS_HEART)   msg = "LOCK: HEART RATE";
  else if (status == STATUS_DROWSY)  msg = "LOCK: DROWSY";
  else                               msg = "ENGINE: RUNNING";

  snprintf(line1, sizeof(line1), "%-16s", msg);
  snprintf(line2, sizeof(line2), "A:%-4d HR:%-3d   ", alcoholValue, hr);

  lcd.setCursor(0, 0);
  lcd.print(line1);
  lcd.setCursor(0, 1);
  lcd.print(line2);
}

void setup() {
  Serial.begin(115200);

  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(EYE_PIN, INPUT);

  digitalWrite(RELAY_PIN, LOW);    // engine OFF until the driver is checked
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(LED_PIN, LOW);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Vehicle Safety");
  lcd.setCursor(0, 1);
  lcd.print("System Starting");

  // Wi-Fi: wait up to 10 seconds, safety logic works even without Wi-Fi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(WiFi.status() == WL_CONNECTED ? "\nWiFi Connected!" : "\nWiFi not connected");
  lcd.clear();
}

void loop() {
  unsigned long now = millis();

  // ---------- Read sensors ----------
  int alcoholValue = analogRead(ALCOHOL_PIN);

  if (SIMULATION_MODE) {
    int heartValue = analogRead(HEART_PIN);
    heartRate = map(heartValue, 0, 4095, 50, 130);   // potentiometer in Wokwi
  } else {
    updateHeartRate();
  }

  bool eyeClosed = (digitalRead(EYE_PIN) == EYE_CLOSED_LEVEL);
  if (eyeClosed) {
    if (eyeClosedSince == 0) eyeClosedSince = now;
  } else {
    eyeClosedSince = 0;                              // blink detected, timer reset
  }
  bool drowsy = (eyeClosedSince != 0) && (now - eyeClosedSince >= DROWSY_TIME_MS);

  // ---------- Decide status (alcohol > drowsy > heart rate) ----------
  int status = STATUS_NORMAL;
  if (alcoholValue > ALCOHOL_THRESHOLD)                    status = STATUS_ALCOHOL;
  else if (drowsy)                                         status = STATUS_DROWSY;
  else if (heartRate > 0 && heartRate > HEART_RATE_LIMIT)  status = STATUS_HEART;

  // ---------- Control outputs ----------
  digitalWrite(RELAY_PIN, status == STATUS_NORMAL ? HIGH : LOW);   // ON = engine runs
  digitalWrite(BUZZER_PIN, status == STATUS_NORMAL ? LOW : HIGH);

  if (status == STATUS_DROWSY)       digitalWrite(LED_PIN, (now / 300) % 2);   // blinking
  else if (status == STATUS_NORMAL)  digitalWrite(LED_PIN, LOW);
  else                               digitalWrite(LED_PIN, HIGH);

  // ---------- LCD update (every 500 ms) ----------
  if (now - lastLcd >= 500) {
    lastLcd = now;
    showLcd(alcoholValue, heartRate, status);

    Serial.print("Alcohol: ");
    Serial.print(alcoholValue);
    Serial.print(" | Heart Rate: ");
    Serial.print(heartRate);
    Serial.print(" | Eye closed: ");
    Serial.print(eyeClosed ? "YES" : "NO");
    Serial.print(" | Status: ");
    Serial.println(status);
  }

  // ---------- ThingSpeak upload (every 15 s) ----------
  if (now - lastUpload >= UPLOAD_INTERVAL_MS) {
    lastUpload = now;
    sendToThingSpeak(alcoholValue, heartRate, status);
  }
}
