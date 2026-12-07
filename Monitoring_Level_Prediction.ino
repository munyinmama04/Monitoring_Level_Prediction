/*
 * ============================================================
 *  IoT Flood Monitoring - ESP32 + HC-SR04 + Firebase RTDB
 *  Library: "Firebase Arduino Client Library for ESP8266 and ESP32" (Mobizt)
 *  ESP32 hanya mengirim JARAK sensor ke permukaan air.
 *  Kedalaman, status, dan prediksi AI dihitung di dashboard.
 *  Serial Monitor: 115200 baud
 * ============================================================
 */

#include <WiFi.h>
#include <time.h>
#include <Firebase_ESP_Client.h>
#include <addons/TokenHelper.h>
#include <addons/RTDBHelper.h>

// ==================== WIFI ====================
const char* WIFI_SSID     = "Poor Man Alive";
const char* WIFI_PASSWORD = "anya8kali";

// ==================== FIREBASE ====================
#define API_KEY      "AIzaSyBLu_oZBkz1wwurDdkim8LglcaXN7VMPiA"
#define DATABASE_URL "https://warning-system-for-flood-default-rtdb.asia-southeast1.firebasedatabase.app/"

// ==================== SENSOR ====================
#define TRIG_PIN 5
#define ECHO_PIN 18

const unsigned long SEND_INTERVAL = 3000;  // ms

// ==================== WAKTU (NTP, WIB = UTC+7) ====================
const long GMT_OFFSET_SEC = 7 * 3600;
const int  DST_OFFSET_SEC = 0;

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

bool signupOK = false;
unsigned long lastSend = 0;
unsigned long counter = 0;      // nomor pengiriman sejak boot
unsigned long okCount = 0;
unsigned long failCount = 0;

// Waktu sekarang "YYYY-MM-DD HH:MM:SS WIB"; jika NTP belum sinkron, tampil uptime
String waktuSekarang() {
  struct tm t;
  if (getLocalTime(&t, 10)) {
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &t);
    return String(buf) + " WIB";
  }
  unsigned long s = millis() / 1000;
  char buf[32];
  snprintf(buf, sizeof(buf), "uptime %02lu:%02lu:%02lu", s / 3600, (s / 60) % 60, s % 60);
  return String(buf);
}

void logSerial(const String& msg) {
  Serial.print("[");
  Serial.print(waktuSekarang());
  Serial.print("] ");
  Serial.println(msg);
}

// Satu pembacaan HC-SR04 (cm), -1 jika gagal
float bacaJarakSekali() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) return -1;
  return duration * 0.0343 / 2.0;
}

// Median dari 5 pembacaan agar tahan noise
float bacaJarak() {
  float v[5];
  int n = 0;
  for (int i = 0; i < 5; i++) {
    float d = bacaJarakSekali();
    if (d > 0) v[n++] = d;
    delay(30);
  }
  if (n == 0) return -1;
  for (int i = 0; i < n - 1; i++)
    for (int j = i + 1; j < n; j++)
      if (v[j] < v[i]) { float t = v[i]; v[i] = v[j]; v[j] = t; }
  return v[n / 2];
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println();
  Serial.println("==================================================");
  Serial.println("  Flood Monitoring - ESP32 + Firebase RTDB");
  Serial.println("==================================================");

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  // ---- WiFi ----
  Serial.printf("[WIFI] Menghubungkan ke \"%s\"", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.printf("[WIFI] Terhubung. IP: %s | RSSI: %d dBm\n", WiFi.localIP().toString().c_str(), WiFi.RSSI());

  // ---- NTP ----
  configTime(GMT_OFFSET_SEC, DST_OFFSET_SEC, "pool.ntp.org", "time.google.com");
  Serial.print("[NTP ] Sinkron waktu");
  struct tm t;
  int tries = 0;
  while (!getLocalTime(&t, 500) && tries < 20) {
    Serial.print(".");
    tries++;
  }
  Serial.println();
  if (tries < 20) {
    logSerial("[NTP ] Waktu tersinkron");
  } else {
    Serial.println("[NTP ] GAGAL sinkron, log memakai uptime");
  }

  // ---- Firebase ----
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  config.token_status_callback = tokenStatusCallback;

  if (Firebase.signUp(&config, &auth, "", "")) {
    signupOK = true;
    logSerial("[FIRE] Login anonymous berhasil");
  } else {
    logSerial(String("[FIRE] Login GAGAL: ") + config.signer.signupError.message.c_str());
  }

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
  logSerial("[SYS ] Siap. Interval kirim " + String(SEND_INTERVAL / 1000.0, 1) + " detik");
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    static unsigned long lastWarn = 0;
    if (millis() - lastWarn > 5000) {
      lastWarn = millis();
      logSerial("[WIFI] Terputus, mencoba menyambung ulang...");
    }
    return;
  }
  if (!signupOK) return;
  if (!Firebase.ready()) {
    static unsigned long lastWarn2 = 0;
    if (millis() - lastWarn2 > 5000) {
      lastWarn2 = millis();
      logSerial("[FIRE] Belum siap (menunggu token/koneksi)");
    }
    return;
  }
  if (lastSend != 0 && millis() - lastSend < SEND_INTERVAL) return;
  lastSend = millis();

  counter++;
  float jarak = bacaJarak();
  if (jarak < 0) {
    logSerial("#" + String(counter) + " [SENSOR] Pembacaan tidak valid (tidak ada echo), dilewati");
    return;
  }

  FirebaseJson json;
  json.set("d", jarak);
  json.set("ts/.sv", "timestamp");   // waktu server Firebase dipakai dashboard

  unsigned long t0 = millis();
  bool ok1 = Firebase.RTDB.setJSON(&fbdo, "/latest", &json);
  String err1 = ok1 ? "" : fbdo.errorReason();
  bool ok2 = Firebase.RTDB.pushJSON(&fbdo, "/readings", &json);
  String err2 = ok2 ? "" : fbdo.errorReason();
  unsigned long dur = millis() - t0;

  if (ok1 && ok2) {
    okCount++;
    logSerial("#" + String(counter) + " Jarak " + String(jarak, 1) + " cm | /latest OK, /readings OK | " +
              String(dur) + " ms | WiFi " + String(WiFi.RSSI()) + " dBm | sukses " + String(okCount) +
              ", gagal " + String(failCount));
  } else {
    failCount++;
    logSerial("#" + String(counter) + " Jarak " + String(jarak, 1) + " cm | GAGAL kirim | /latest: " +
              (ok1 ? String("OK") : err1) + " | /readings: " + (ok2 ? String("OK") : err2) +
              " | sukses " + String(okCount) + ", gagal " + String(failCount));
  }
}