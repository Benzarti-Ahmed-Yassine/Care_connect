#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// 🔹 Replace with your WiFi credentials
#define WIFI_SSID "yassine"
#define WIFI_PASSWORD "12345678"

// 🔹 Firebase Firestore credentials
#define FIRESTORE_URL "https://firestore.googleapis.com/v1/projects/health-50611/databases/(default)/documents"
#define FIREBASE_API_KEY "AIzaSyAZF_GNOpFf9ZJRtrkUvAPaUCYClv0g9Qk"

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

// 🔹 Structure to store previous values
struct SensorData {
    int ecg;
    float temperature;
    int spo2;
    int bpSystolic;
    int bpDiastolic;
    int respRate;
    int glucose;
    int skinHumidity;
    int ambientTemp;
    int stressLevel;
};

// 🔹 Global variables
String patientID;
SensorData lastSentData;
bool firstReading = true;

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

    // 🔹 Generate Unique Patient ID
    patientID = generatePatientID();
    Serial.println("👤 Patient ID: " + patientID);

    // 🔹 Initialize last sent data
    memset(&lastSentData, 0, sizeof(lastSentData));
}

bool hasDataChanged(SensorData current) {
    if (firstReading) return true;
    
    return (current.ecg != lastSentData.ecg ||
            abs(current.temperature - lastSentData.temperature) > 0.1 ||
            current.spo2 != lastSentData.spo2 ||
            current.bpSystolic != lastSentData.bpSystolic ||
            current.bpDiastolic != lastSentData.bpDiastolic ||
            current.respRate != lastSentData.respRate ||
            current.glucose != lastSentData.glucose ||
            current.skinHumidity != lastSentData.skinHumidity ||
            current.ambientTemp != lastSentData.ambientTemp ||
            current.stressLevel != lastSentData.stressLevel);
}

void sendData(String url, String payload, const char* destination) {
    HTTPClient http;
    Serial.println("Tentative de connexion à : " + url);
    bool connected = http.begin(url);
    if (!connected) {
        Serial.println("❌ Échec de la connexion initiale à " + String(destination));
        return;
    }
    
    // Ajout des en-têtes HTTP
    http.addHeader("Content-Type", "application/json");
    http.addHeader("X-Goog-Api-Key", FIREBASE_API_KEY); // Utilisation de la clé API dans un en-tête

    Serial.println("Envoi payload : " + payload);
    int httpCode = http.POST(payload);
    
    if (httpCode > 0) {
        Serial.println("✅ Data sent to " + String(destination) + ": " + url + " (Code: " + String(httpCode) + ")");
        String response = http.getString();
        Serial.println("Response: " + response);
    } else {
        Serial.println("❌ " + String(destination) + " Error: " + String(httpCode));
        Serial.println("Détails erreur : " + String(http.errorToString(httpCode)));
    }
    http.end();
}

void loop() {
    if (WiFi.status() == WL_CONNECTED) {
        // 🔹 Read sensor data
        SensorData current;
        current.ecg = analogRead(ecgPin);
        int temp = analogRead(tempPin);
        current.spo2 = map(analogRead(spo2Pin), 0, 4095, 85, 100);
        current.bpSystolic = analogRead(bpSystolicPin);
        current.bpDiastolic = analogRead(bpDiastolicPin);
        current.respRate = analogRead(respRatePin);
        current.glucose = analogRead(glucosePin);
        current.skinHumidity = analogRead(skinHumidityPin);
        current.ambientTemp = analogRead(ambientTempPin);
        current.stressLevel = analogRead(stressLevelPin);
        current.temperature = (temp * 3.3 / 4095.0) * 100.0;

        // 🔹 Create JSON payload only if data changed
        DynamicJsonDocument doc(1024);
        doc["fields"]["timestamp"]["stringValue"] = String(millis() / 1000);
        doc["fields"]["patientID"]["stringValue"] = patientID;

        if (hasDataChanged(current)) {
            doc["fields"]["ecg"]["integerValue"] = current.ecg; // Valeur directe, pas de String()
            doc["fields"]["temperature"]["doubleValue"] = current.temperature;
            doc["fields"]["spo2"]["integerValue"] = current.spo2;
            doc["fields"]["bpSystolic"]["integerValue"] = current.bpSystolic;
            doc["fields"]["bpDiastolic"]["integerValue"] = current.bpDiastolic;
            doc["fields"]["respRate"]["integerValue"] = current.respRate;
            doc["fields"]["glucose"]["integerValue"] = current.glucose;
            doc["fields"]["skinHumidity"]["integerValue"] = current.skinHumidity;
            doc["fields"]["ambientTemp"]["integerValue"] = current.ambientTemp;
            doc["fields"]["stressLevel"]["integerValue"] = current.stressLevel;
            
            lastSentData = current;
            firstReading = false;
        } else {
            doc["fields"]["ecg"]["integerValue"] = lastSentData.ecg;
            doc["fields"]["temperature"]["doubleValue"] = lastSentData.temperature;
            doc["fields"]["spo2"]["integerValue"] = lastSentData.spo2;
            doc["fields"]["bpSystolic"]["integerValue"] = lastSentData.bpSystolic;
            doc["fields"]["bpDiastolic"]["integerValue"] = lastSentData.bpDiastolic;
            doc["fields"]["respRate"]["integerValue"] = lastSentData.respRate;
            doc["fields"]["glucose"]["integerValue"] = lastSentData.glucose;
            doc["fields"]["skinHumidity"]["integerValue"] = lastSentData.skinHumidity;
            doc["fields"]["ambientTemp"]["integerValue"] = lastSentData.ambientTemp;
            doc["fields"]["stressLevel"]["integerValue"] = lastSentData.stressLevel;
        }

        String payload;
        serializeJson(doc, payload);

        // 🔹 Send to Firestore (sans clé dans l'URL)
        String firestorePath = String(FIRESTORE_URL) + "/patients/" + patientID + "/sensors";
        sendData(firestorePath, payload, "Firestore");

    } else {
        Serial.println("❌ WiFi Disconnected");
    }

    delay(5000);
}