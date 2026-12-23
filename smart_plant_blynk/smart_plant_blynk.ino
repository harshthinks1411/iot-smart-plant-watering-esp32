/*
  IoT Smart Plant Watering - ESP32 + Blynk IoT App
  ------------------------------------------------
  Harshad ke current connection ke hisaab se:
    HW-103 soil sensor AO -> GPIO34
    HW-103 VCC            -> ESP32 3V3
    HW-103 GND            -> ESP32 GND
    HW-103 DO             -> khaali (use nahi hoga)
    Relay IN              -> D5 (GPIO5)
    Relay VCC             -> ESP32 VIN
    Relay GND             -> ESP32 GND

  Motor relay ke left (NO) + beech (COM) terminal se chalegi.
  Right (NC) terminal khaali rakho.

  Blynk Datastreams:
    V0 - Moisture %   Integer 0-100
    V1 - Pump Status  Integer 0-1
    V2 - Manual Pump  Integer 0-1  (app me Switch)
    V3 - Sensor RAW   Integer 0-4095
    V4 - Auto Mode    Integer 0-1  (app me Switch)

  Safety:
    Pump ek baar me max 20 second chalega.
    Phir 60 second rukega.
    Moisture 39% se kam -> pump ON
    Moisture 44% ya zyada -> pump OFF
*/

// ---------- SIRF YE 5 LINE APNI DETAILS SE BHARO ----------
#define BLYNK_TEMPLATE_ID   "YOUR_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "Smart Plant Watering"
#define BLYNK_AUTH_TOKEN    "YOUR_BLYNK_AUTH_TOKEN"

char WIFI_NAME[]     = "YOUR_WIFI_NAME";
char WIFI_PASSWORD[] = "YOUR_WIFI_PASSWORD";
// -----------------------------------------------------------

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

// HW-103 resistive sensor ke liye starting calibration.
// Sukhi hawa me RAW 4095 ke paas aata hai.
// Probe paani me dalne par jo RAW aaye, use WET_RAW me likhna.
const int DRY_RAW = 4095;
const int WET_RAW = 1500;

const int MOISTURE_START_PERCENT = 39;
const int MOISTURE_STOP_PERCENT  = 44;
const unsigned long PUMP_MAX_RUN_MS  = 20000;
const unsigned long PUMP_COOLDOWN_MS = 60000;
const bool RELAY_ACTIVE_LOW = true;

const int SOIL_PIN  = 34;  // HW-103 AO
const int RELAY_PIN = 5;   // Relay IN = D5

int rawValue = 0;
int moisturePercent = 0;
bool sensorOk = false;
bool pumpOn = false;
bool autoMode = true;
bool manualOverride = false;
unsigned long pumpStartedAt = 0;
unsigned long cooldownUntil = 0;

BlynkTimer timer;

void setPump(bool on, const char* reason) {
  if (on == pumpOn) return;
  pumpOn = on;
  digitalWrite(RELAY_PIN, (on == RELAY_ACTIVE_LOW) ? LOW : HIGH);
  if (on) pumpStartedAt = millis();
  Serial.println(reason);
  Blynk.virtualWrite(V1, pumpOn ? 1 : 0);
  if (!on) Blynk.virtualWrite(V2, 0);
}

// Blynk app ka Manual Pump switch (V2)
BLYNK_WRITE(V2) {
  if (param.asInt() == 1 && sensorOk) {
    manualOverride = true;
    setPump(true, "Blynk app se manual pump ON");
  } else {
    manualOverride = false;
    setPump(false, "Blynk app se manual pump OFF");
    cooldownUntil = millis() + 5000;
  }
}

// Blynk app ka Auto Mode switch (V4)
BLYNK_WRITE(V4) {
  autoMode = (param.asInt() == 1);
  Serial.println(autoMode ? "Auto Mode ON" : "Auto Mode OFF");
  if (!autoMode && !manualOverride) {
    setPump(false, "Auto Mode OFF - pump band");
  }
}

BLYNK_CONNECTED() {
  Blynk.syncVirtual(V4);
  Blynk.virtualWrite(V1, pumpOn ? 1 : 0);
}

void readAndControl() {
  long sum = 0;
  for (int i = 0; i < 20; i++) {
    sum += analogRead(SOIL_PIN);
    delay(2);
  }
  rawValue = sum / 20;

  // HW-103 sukha hone par 4095 de sakta hai, isliye 4095 ko fault nahi mana.
  // RAW 0 ke paas ho to power/GND wire ki galti samjho.
  sensorOk = (rawValue > 200 && rawValue <= 4095);
  moisturePercent = constrain(map(rawValue, DRY_RAW, WET_RAW, 0, 100), 0, 100);

  Blynk.virtualWrite(V0, moisturePercent);
  Blynk.virtualWrite(V3, rawValue);
  Serial.printf("Moisture: %d%%  RAW: %d  Pump: %s  Auto: %s\n",
                moisturePercent, rawValue,
                pumpOn ? "ON" : "OFF",
                autoMode ? "ON" : "OFF");

  unsigned long now = millis();

  if (!sensorOk) {
    setPump(false, "Sensor fault - safety ke liye pump band");
    manualOverride = false;
    return;
  }

  if (pumpOn && now - pumpStartedAt >= PUMP_MAX_RUN_MS) {
    setPump(false, "Safety: 20 second pure, pump band");
    cooldownUntil = now + PUMP_COOLDOWN_MS;
    manualOverride = false;
    return;
  }

  if (manualOverride || !autoMode) return;

  if (!pumpOn && moisturePercent < MOISTURE_START_PERCENT && now >= cooldownUntil) {
    setPump(true, "Mitti sukhi - pump ON");
  } else if (pumpOn && moisturePercent >= MOISTURE_STOP_PERCENT) {
    setPump(false, "Mitti geeli - pump OFF");
    cooldownUntil = now + PUMP_COOLDOWN_MS;
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, RELAY_ACTIVE_LOW ? HIGH : LOW);  // start me pump OFF
  analogReadResolution(12);

  Blynk.begin(BLYNK_AUTH_TOKEN, WIFI_NAME, WIFI_PASSWORD);
  timer.setInterval(2000L, readAndControl);

  Serial.println("Smart Plant Watering (Blynk) ready.");
}

void loop() {
  Blynk.run();
  timer.run();
}
