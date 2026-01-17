#include <SPI.h>
#include <MFRC522.h>
#include <WiFi.h>
#include <Firebase_ESP_Client.h>

// Firebase helpers
#include <addons/TokenHelper.h>
#include <addons/RTDBHelper.h>

/* ---------------- WIFI SETTINGS ---------------- */
#define WIFI_SSID "smartbox"
#define WIFI_PASSWORD "smart@box"

/* ---------------- FIREBASE SETTINGS ---------------- */
#define API_KEY "AIzaSyAHDwSLeM2yyNHIyY7bBchTvYeqSoSIRhM"
#define DATABASE_URL "https://solutio-8e1cf-default-rtdb.firebaseio.com/"

/* ---------------- USER CREDENTIALS ---------------- */
#define USER_EMAIL "andrewjos2004@gmail.com"
#define USER_PASSWORD "solutio"

/* ---------------- PINS ---------------- */
#define SS_PIN 5
#define RST_PIN 22
#define BUTTON_PIN 13
#define BUZZER_PIN 14 

// LED PINS
const int ledPins[] = {27, 26, 25, 32}; 

MFRC522 mfrc522(SS_PIN, RST_PIN);

/* ---------------- FIREBASE OBJECTS ---------------- */
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

unsigned long lastScanTime = 0;

/* ---------------- ZONES ---------------- */
String currentZone = "Zone 1"; 
int zoneIndex = 0;             
const String zones[] = {"Zone 1", "Zone 2", "Zone 3", "Zone 4"};

/* ---------------- YOUR TAGS ---------------- */
const String TAG_1 = "23:AB:AE:27"; 
const String TAG_2 = "37:36:76:44";
const String TAG_3 = "2A:EF:2D:48";
const String TAG_4 = "73:A4:6B:14";

// --- HELPER: Update LEDs ---
void updateZoneLEDs(int activeIndex) {
  for (int i = 0; i < 4; i++) {
    if (i == activeIndex) digitalWrite(ledPins[i], HIGH);
    else digitalWrite(ledPins[i], LOW);
  }
}

// --- HELPER: Buzzer Beeps ---
void beepSuccess() {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(150);
  digitalWrite(BUZZER_PIN, LOW);
}

void beepError() {
  for(int i=0; i<3; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(100);
    digitalWrite(BUZZER_PIN, LOW);
    delay(100);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  for (int i = 0; i < 4; i++) {
    pinMode(ledPins[i], OUTPUT);
    digitalWrite(ledPins[i], LOW);
  }
  updateZoneLEDs(0); 

  SPI.begin(18, 19, 23, SS_PIN);
  mfrc522.PCD_Init();
  Serial.println("ESP32 RFID Initialized");

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(300);
  }
  Serial.println("\nWiFi Connected");

  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  auth.user.email = USER_EMAIL;
  auth.user.password = USER_PASSWORD;
  config.token_status_callback = tokenStatusCallback;

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  Serial.println("System Ready.");
  beepSuccess(); 
}

void loop() {
  /* ---------------- BUTTON LOGIC ---------------- */
  if (digitalRead(BUTTON_PIN) == LOW) {
    delay(50); 
    if (digitalRead(BUTTON_PIN) == LOW) {
      zoneIndex++;
      if (zoneIndex > 3) zoneIndex = 0; 
      currentZone = zones[zoneIndex];
      Serial.println(">>> ZONE CHANGED: " + currentZone);
      updateZoneLEDs(zoneIndex); 
      while(digitalRead(BUTTON_PIN) == LOW) delay(10);
    }
  }

  /* ---------------- RFID LOGIC ---------------- */
  if (millis() - lastScanTime < 1500) return;
  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial()) return;
  lastScanTime = millis();

  /* Read UID */
  String uid = "";
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    uid += String(mfrc522.uid.uidByte[i], HEX);
    if (i < mfrc522.uid.size - 1) uid += ":";
  }
  uid.toUpperCase();
  Serial.println("Detected: " + uid);

  /* ---------------- IDENTIFY EQUIPMENT ---------------- */
  String eqName = "Unknown_Device";
  if (uid == TAG_1) eqName = "Ventilator_A";
  else if (uid == TAG_2) eqName = "ECG_Machine";
  else if (uid == TAG_3) eqName = "Defibrillator";
  else if (uid == TAG_4) eqName = "XRay_Portable";

  /* ---------------- LOGIC ---------------- */
  
  if (eqName != "Unknown_Device") {
      // 1. UPDATE LIVE STATUS (Overwrites old location)
      FirebaseJson liveJson;
      liveJson.set("location", currentZone);
      liveJson.set("status", "Active");
      liveJson.set("last_scanned", millis()); 

      String livePath = "/hospital/equipments/" + eqName;
      
      // 2. CREATE HISTORY LOG (Adds to list)
      FirebaseJson historyJson;
      historyJson.set("equipment", eqName);
      historyJson.set("moved_to", currentZone);
      historyJson.set("timestamp", millis());
      
      if (Firebase.ready()) {
        // Task A: Live Update
        Firebase.RTDB.setJSON(&fbdo, livePath, &liveJson);
        
        // Task B: Add to History Log
        if (Firebase.RTDB.pushJSON(&fbdo, "/hospital/movement_logs", &historyJson)) {
           Serial.println("✅ Logged: " + eqName + " moved to " + currentZone);
           beepSuccess(); 
        } else {
           Serial.println("❌ Error: " + fbdo.errorReason());
           beepError();
        }
      }
  } 
  else {
      // 3. UNAUTHORIZED ALERT
      Serial.println("⚠️ UNAUTHORIZED TAG!");
      beepError(); 

      FirebaseJson alertJson;
      alertJson.set("alert_type", "Unauthorized Access");
      alertJson.set("unregistered_uid", uid);
      alertJson.set("attempted_location", currentZone);
      alertJson.set("timestamp", millis());

      if (Firebase.ready()) {
         Firebase.RTDB.pushJSON(&fbdo, "/hospital/security_alerts", &alertJson);
      }
  }

  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
}
