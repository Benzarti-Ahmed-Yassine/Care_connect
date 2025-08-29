#include <WiFi.h>
#include <FirebaseESP32.h>

// 🔹 Replace with your WiFi credentials
#define WIFI_SSID "HASSEN 9346"
#define WIFI_PASSWORD "97j774Y\"

// 🔹 Replace with your Firebase project credentials
#define FIREBASE_HOST "https://health-50611-default-rtdb.firebaseio.com"
#define FIREBASE_API_KEY "AIzaSyBly7Z0bNlWCpa8t9VzqCrjE-_b6K_8gyQ"

// 🔹 Initialize Firebase
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

// 🔹 Define Sensor Pins
const int ecgPin = 34;
const int tempPin = 35;
const int spo2Pin = 32;
const int bpSystolicPin = 33;
const int bpDiastolicPin = 25;
const int respRatePin = 26;
const int glucosePin = 27;
const int skinHumidityPin = 14;
const int ambientTempPin = 12;
const int stressLevelPin = 13;

// 🔹 Generate Unique Patient ID (MAC Address)
String generatePatientID() {
    uint8_t mac[6];
    WiFi.macAddress(mac);
    String patientID = "";
    for (int i = 0; i < 6; i++) {
        patientID += String(mac[i], HEX);
    }
    return patientID;
}

// 🔹 Global Variable for Patient ID
String patientID;

void setup() {
    Serial.begin(115200);

    // 🔹 Connect to WiFi
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.print("Connecting to WiFi");
    while (WiFi.status() != WL_CONNECTED) {
        Serial.print(".");
        delay(1000);
    }
    Serial.println("\n✅ Connected to WiFi");

    // 🔹 Initialize Firebase
    config.database_url = FIREBASE_HOST;
    config.api_key = FIREBASE_API_KEY;
    Firebase.begin(&config, &auth);
    Firebase.reconnectWiFi(true);
    Serial.println("✅ Firebase connected");

    // 🔹 Generate Unique Patient ID
    patientID = generatePatientID();
    Serial.println("👤 Patient ID: " + patientID);

    // 🔹 Register Patient in Firebase if Not Exists
    String patientPath = "/patients/" + patientID;
    if (!Firebase.getJSON(fbdo, patientPath)) {
        FirebaseJson json;
        json.add("id", patientID);
        json.add("created_at", millis());
        Firebase.setJSON(fbdo, patientPath, json);
        Serial.println("✅ Patient added to Firebase");
    }
}

void loop() {
    // 🔹 Read sensor data
    int ecg = analogRead(ecgPin);
    int temp = analogRead(tempPin);
    int spo2 = analogRead(spo2Pin);
    int bpSystolic = analogRead(bpSystolicPin);
    int bpDiastolic = analogRead(bpDiastolicPin);
    int respRate = analogRead(respRatePin);
    int glucose = analogRead(glucosePin);
    int skinHumidity = analogRead(skinHumidityPin);
    int ambientTemp = analogRead(ambientTempPin);
    int stressLevel = analogRead(stressLevelPin);

    // 🔹 Convert sensor readings
    float temperature = (temp * 3.3 / 4095.0) * 100.0;
    int spo2Value = map(spo2, 0, 4095, 85, 100);

    // 🔹 Create JSON payload for Firebase
    FirebaseJson json;
    json.add("timestamp", millis());
    json.add("ecg", ecg);
    json.add("temperature", temperature);
    json.add("spo2", spo2Value);
    json.add("bpSystolic", bpSystolic);
    json.add("bpDiastolic", bpDiastolic);
    json.add("respRate", respRate);
    json.add("glucose", glucose);
    json.add("skinHumidity", skinHumidity);
    json.add("ambientTemp", ambientTemp);
    json.add("stressLevel", stressLevel);

    // 🔹 Send data dynamically to Firebase under the patient ID
    String path = "/patients/" + patientID + "/sensors/" + String(millis());
    if (Firebase.setJSON(fbdo, path, json)) {
        Serial.println("✅ Data sent to Firebase: " + path);
    } else {
        Serial.println("❌ Firebase Error: " + fbdo.errorReason());
    }

    delay(5000); // Send data every 5 seconds
}
