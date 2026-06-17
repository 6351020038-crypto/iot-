#include <ArduinoJson.h>
#include <WiFi.h>
#include <WebSocketsClient.h>
#include <MQTTPubSubClient.h>

WebSocketsClient client;
MQTTPubSubClient mqtt;

//================ WIFI =================
const char* ssid = "P004";
const char* pass = "0382472058";

//================ HIVEMQ ================
const char* mqtt_server =
"bf2b0bab2c8f4a739dfb581297aa33a2.s1.eu.hivemq.cloud";

const char* mqtt_user = "mumu004";
const char* mqtt_pass = "004@mumu1011Mi";

//================ PIN ===================
#define SW420_PIN 27

#define SAFE_LED 25
#define DANGER_LED 26

#define BUZZER_PIN 33

//================ BIEN ==================
int vibrationCount = 0;

unsigned long lastVibration = 0;

String statusText = "SAFE";

//========================================
void setup()
{
  Serial.begin(115200);

  pinMode(SW420_PIN, INPUT_PULLDOWN);

  pinMode(SAFE_LED, OUTPUT);
  pinMode(DANGER_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(SAFE_LED, LOW);
  digitalWrite(DANGER_LED, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  // WiFi
  WiFi.begin(ssid, pass);

  while(WiFi.status() != WL_CONNECTED)
  {
    Serial.println("Dang ket noi WiFi...");
    delay(1000);
  }

  Serial.println("WiFi OK");

  // MQTT
  mqtt.begin(client);

  client.beginSSL(
      mqtt_server,
      8884,
      "/mqtt"
  );

  while(!mqtt.connect(
      "ESP32_SECURITY",
      mqtt_user,
      mqtt_pass))
  {
    Serial.println("Dang ket noi MQTT...");
    delay(2000);
  }

  Serial.println("MQTT OK");
}

//========================================
void sendData()
{
  StaticJsonDocument<200> doc;

  doc["status"] = statusText;
  doc["count"]  = vibrationCount;

  String json;

  serializeJson(doc, json);

  mqtt.publish("security", json);
}

//========================================
void loop()
{
  mqtt.update();

  int sensor = digitalRead(SW420_PIN);

  // Co rung
  if(sensor == HIGH)
  {
    vibrationCount++;

    lastVibration = millis();

    Serial.print("Count = ");
    Serial.println(vibrationCount);

    // Rung nhe
    if(vibrationCount >= 1 &&
       vibrationCount < 5)
    {
      statusText = "WARNING";

      digitalWrite(SAFE_LED, HIGH);

      digitalWrite(DANGER_LED, LOW);

      digitalWrite(BUZZER_PIN, LOW);
    }

    // Nguy hiem
    if(vibrationCount >= 5)
    {
      statusText = "DANGER";

      digitalWrite(SAFE_LED, LOW);

      digitalWrite(DANGER_LED, HIGH);

      digitalWrite(BUZZER_PIN, HIGH);
    }

    sendData();

    delay(100);
  }

  // 3 giay khong rung
  if(millis() - lastVibration > 3000)
  {
    vibrationCount = 0;

    statusText = "SAFE";

    digitalWrite(SAFE_LED, LOW);

    digitalWrite(DANGER_LED, LOW);

    digitalWrite(BUZZER_PIN, LOW);

    sendData();
  }
}