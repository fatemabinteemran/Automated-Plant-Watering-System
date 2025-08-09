 // ---------- Blynk IoT (USB) + Auto Watering (ACTIVE-LOW Relay) ----------
// Put your IDs here (Blynk Console → Template / Device Info)
#define BLYNK_TEMPLATE_ID   "TMPL6E4dp299j"
#define BLYNK_TEMPLATE_NAME "Smart Automated Plan Watering System"
#define BLYNK_AUTH_TOKEN    "B76fg4kxGOkdDKWnNkkOVK2ezlO3JkKg"

#define BLYNK_PRINT Serial
#include <BlynkSimpleStream.h>

// ---------------- Pins ----------------
const int SENSOR_PIN = A0;     // Soil sensor AO -> A0
const int RELAY_PIN  = 3;      // Relay IN -> D3 (ACTIVE-LOW: ON=LOW)

// -------------- Calibration --------------
const int RAW_DRY = 550;       // your observed dry (~high raw)
const int RAW_WET = 10;        // your observed wet (~low raw)

// -------------- Settings -----------------
int DRY_THRESHOLD = 30;        // % below this => dry => pump ON
const unsigned long READ_MS = 3000;         // read every 3s
const unsigned long EVENT_COOLDOWN_MS = 60000; // 60s to avoid spam

// -------------- State --------------------
unsigned long lastRead = 0, lastEvent = 0;
bool pumpOn = false;

// ---------- Helpers ----------
int readMoisturePercent() {
  long sum = 0; const int N = 5;
  for (int i=0; i<N; i++) { sum += analogRead(SENSOR_PIN); delay(5); }
  int raw = sum / N;

  // Map: dry=RAW_DRY -> 0%, wet=RAW_WET -> 100%
  int pct = map(raw, RAW_DRY, RAW_WET, 0, 100);
  if (pct < 0)   pct = 0;
  if (pct > 100) pct = 100;

  // Debug (optional): see raw & pct in Serial Monitor when bridge OFF
  // Serial.print("RAW="); Serial.print(raw);
  // Serial.print("  Moisture%="); Serial.println(pct);

  return pct;
}

void setPump(bool on) {
  pumpOn = on;
  // ACTIVE-LOW relay: ON=LOW, OFF=HIGH
  digitalWrite(RELAY_PIN, on ? LOW : HIGH);
}

void maybeNotify(const char* evt, const char* msg) {
  unsigned long now = millis();
  if (now - lastEvent >= EVENT_COOLDOWN_MS) {
    Blynk.logEvent(evt, msg);
    lastEvent = now;
  }
}

// Optional: Virtual switch V1 to manually force pump from app (for testing)
BLYNK_WRITE(V1) {
  int v = param.asInt();
  setPump(v == 1);
}

void setup() {
  Serial.begin(9600);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH);   // OFF initially (ACTIVE-LOW)

  // ----- 2s self-test so you HEAR the relay click -----
  digitalWrite(RELAY_PIN, LOW);    // ON (should click / pump start)
  delay(6000);
  digitalWrite(RELAY_PIN, HIGH);   // OFF
  // ----------------------------------------------------

  // Connect UNO→PC→Blynk via USB stream (run blynk-ser.bat after upload)
  Blynk.begin(Serial, BLYNK_AUTH_TOKEN);
}

void loop() {
  Blynk.run();

  unsigned long now = millis();
  if (now - lastRead >= READ_MS) {
    lastRead = now;

    int moisture = readMoisturePercent();

    // Send to app Gauge on V0
    Blynk.virtualWrite(V0, moisture);

    // Auto control + notifications
    if (moisture < DRY_THRESHOLD) {
      if (!pumpOn) {
        setPump(true);
        maybeNotify("plant_needs_water", "⚠️ Soil dry: pump ON");
      }
    } else {
      if (pumpOn) {
        setPump(false);
        maybeNotify("plant_okay", "✅ Soil OK: pump OFF");
      }
    }
  }
} 