#include <Arduino.h>
#include <WiFi.h>
#include <Firebase_ESP_Client.h>

// Provide the token generation process info.
#include <addons/TokenHelper.h>
// Provide the RTDB payload printing info and other helper functions.
#include <addons/RTDBHelper.h>

/* 1. WIFI SETTINGS */
#define WIFI_SSID "smartbox"
#define WIFI_PASSWORD "smart@box"

/* 2. FIREBASE SETTINGS */
#define API_KEY "AIzaSyAHDwSLeM2yyNHIyY7bBchTvYeqSoSIRhM"
#define DATABASE_URL "solutio-8e1cf-default-rtdb.firebaseio.com/" 

/* 3. USER CREDENTIALS (MUST MATCH FIREBASE CONSOLE) */
#define USER_EMAIL "andrewjos2004@gmail.com"
#define USER_PASSWORD "solutio"

/* 4. DEFINE FIREBASE OBJECTS */
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

unsigned long sendDataPrevMillis = 0;
bool signupOK = false;

void setup() {
  Serial.begin(115200);

  // Connect to Wi-Fi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(300);
  }
  Serial.println();
  Serial.print("Connected with IP: ");
  Serial.println(WiFi.localIP());

  /* Assign the api key (required) */
  config.api_key = API_KEY;

  /* Assign the RTDB URL (required) */
  config.database_url = DATABASE_URL;

  /* Assign User Credentials */
  auth.user.email = USER_EMAIL;
  auth.user.password = USER_PASSWORD;

  /* Assign the callback function for the long running token generation task */
  config.token_status_callback = tokenStatusCallback; // see addons/TokenHelper.h

  // Initialize the library with the config and auth
  Firebase.begin(&config, &auth);
  
  // Auto-reconnect WiFi if lost
  Firebase.reconnectWiFi(true);
}

void loop() {
  // Check if ready and if 5 seconds have passed
  // Note: Firebase.ready() handles the authentication refresh automatically
  if (Firebase.ready() && (millis() - sendDataPrevMillis > 5000 || sendDataPrevMillis == 0)) {
    sendDataPrevMillis = millis();

    // --- SIMULATING AN ASSET TRACKING EVENT ---
    String assetPath = "/hospital/alerts";
    
    // Create a JSON object for the alert
    FirebaseJson json;
    json.set("asset_id", "EQ-104");
    json.set("equipment_type", "Ventilator");
    json.set("location", "Zone-B (Exit)");
    json.set("status", "UNAUTHORIZED_EXIT");
    json.set("timestamp", millis()); 

    Serial.printf("Sending alert to %s...\n", assetPath.c_str());

    // Push the data to Firebase
    if (Firebase.RTDB.pushJSON(&fbdo, assetPath, &json)) {
      Serial.println("ALERT SENT SUCCESSFULLY");
      Serial.println(fbdo.dataPath());
      Serial.println(fbdo.pushName());
    } else {
      Serial.println("FAILED");
      Serial.println(fbdo.errorReason());
    }
  }
}