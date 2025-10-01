#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <ArduinoJson.h>
#include <time.h>

// Cấu hình WiFi
const char* ssid = "ANHNGUYEN";
const char* password = "2025anhnguyen";

// ⚠️ QUAN TRỌNG: Thay bằng IP thực của máy tính bạn
const char* mqtt_server = "192.168.1.13"; // IP máy tính chạy Track03
const char* device_id = "esp32-dht11-001";
const char* mqtt_topic = "sensors/coldchain/esp32-001";

// Cấu hình DHT11
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

WiFiClient espClient;
PubSubClient client(espClient);

// Function declaration
void connectMQTT();

void setup() {
  Serial.begin(115200);
  dht.begin();
  
  // Kết nối WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected!");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
  
  // Cấu hình NTP
  configTime(7*3600, 0, "pool.ntp.org");
  
  // Kết nối MQTT
  client.setServer(mqtt_server, 1883); // Port 1883
  connectMQTT();
}

void connectMQTT() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection to ");
    Serial.print(mqtt_server);
    Serial.print(":1883...");
    
    if (client.connect(device_id)) {
      Serial.println("connected");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}

void loop() {
  if (!client.connected()) {
    connectMQTT();
  }
  client.loop();
  
  // Đọc dữ liệu từ DHT11
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();
  
  if (!isnan(humidity) && !isnan(temperature)) {
    // Tạo JSON payload
    StaticJsonDocument<200> doc;
    doc["deviceId"] = device_id;
    doc["t"] = round(temperature * 10) / 10.0;
    doc["h"] = round(humidity * 10) / 10.0;
    doc["ts"] = time(nullptr);
    
    String payload;
    serializeJson(doc, payload);
    
    // Gửi dữ liệu
    if (client.publish(mqtt_topic, payload.c_str())) {
      Serial.println("✅ Data sent: " + payload);
    } else {
      Serial.println("❌ Failed to send data");
    }
  } else {
    Serial.println("❌ Failed to read from DHT11!");
  }
  
  delay(5000);
}