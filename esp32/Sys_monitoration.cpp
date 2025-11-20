#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>
#include "pitches.h"

const char* ssid = "**************";
const char* password = "**************";
const char* mqtt_server = "mqtt.eclipseprojects.io";

WiFiClient espClient;
PubSubClient client(espClient);

const int trigPin = 5;
const int echoPin = 4;

const int CANAL_PWM = 0;

#define DHT22_PIN 16
DHT dht22(DHT22_PIN, DHT22);

Adafruit_MPU6050 mpu;

#define SOUND_SPEED 0.034  
#define DEFAULT_RESERVATORY_SIZE 12.55 

#define TEMP_SETPOINT 18.0  
#define HUMI_SETPOINT 50.0  
#define WATER_LEVEL_LOW 3.0 
#define WATER_LEVEL_HIGH 10.0
#define MAGNITUDE_SETPOINT 11

#define PIN_RED_LEVEL    12 
#define PIN_GREEN_LEVEL  14 

#define PIN_RED_SHAKE    27 
#define PIN_GREEN_SHAKE    1

#define PIN_RED_FIRE    26
#define PIN_GREEN_FIRE  25 

#define PIN_BUZZER  33 


float distanceReservatoryCm;
float distanceRealCm;
float humi;
float tempC;
float tempF;

int melodyShake[] = {
  NOTE_E5, NOTE_E5, NOTE_E5,
  NOTE_E5, NOTE_E5, NOTE_E5,
  NOTE_E5, NOTE_G5, NOTE_C5, NOTE_D5,
  NOTE_E5,
  NOTE_F5, NOTE_F5, NOTE_F5, NOTE_F5,
  NOTE_F5, NOTE_E5, NOTE_E5, NOTE_E5, NOTE_E5,
  NOTE_E5, NOTE_D5, NOTE_D5, NOTE_E5,
  NOTE_D5, NOTE_G5
};

int noteDurationsShake[] = {
  8, 8, 4,
  8, 8, 4,
  8, 8, 8, 8,
  2,
  8, 8, 8, 8,
  8, 8, 8, 16, 16,
  8, 8, 8, 8,
  4, 4
};

int melodyFlood[] = {
  NOTE_F5, NOTE_D5, NOTE_E5, NOTE_E5, NOTE_E5, NOTE_E5, 
  NOTE_D5, NOTE_D5, NOTE_E5, NOTE_E5, NOTE_F5, NOTE_E5, 
  NOTE_E5, NOTE_E5, NOTE_E5, NOTE_F5, NOTE_E5, NOTE_F5, 
  NOTE_E5, NOTE_E5, NOTE_G5, NOTE_C5, NOTE_G5, NOTE_F5, 
  NOTE_E5, NOTE_D5
};

int noteDurationsFlood[] = {
  8, 8, 4, 4, 8, 8, 2, 8, 16, 8, 8, 8, 8, 4, 8, 8, 
  8, 4, 8, 8, 8, 8, 8, 16, 8, 8
};

void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Conectando em ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("WiFi conectado");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Tentando conectar MQTT...");
    if (client.connect("ESP32Client")) {
      Serial.println("conectado");
    } else {
      Serial.print("falhou, rc=");
      Serial.print(client.state());
      Serial.println(" tentando novamente em 5 segundos");
      delay(5000);
    }
  }
}

void sendPayload(const char* topic, String payload) {
  if (!client.connected()) {
    reconnect();
  }
  client.publish(topic, payload.c_str());
}

void sendNotification(String alertMessage) {
  String payload = "{";
  payload += "\"alert\": \"" + alertMessage + "\"";
  payload += "}";

  sendPayload("station/notification", payload);
}

void readUltrasonic() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH);
  distanceRealCm = (duration * SOUND_SPEED / 2);
  distanceReservatoryCm = DEFAULT_RESERVATORY_SIZE - distanceRealCm;

  Serial.println("=== Leitura do Ultrassônico ===");
  Serial.print("Distance reservatory (cm): ");
  Serial.println(distanceReservatoryCm);
  Serial.print("Distance real (cm): ");
  Serial.println(distanceRealCm);
  Serial.println("-------------------------------------");

  String payload = "{";
  payload += "\"distance_reservatory_cm\": " + String(distanceReservatoryCm, 2) + ","; 
  payload += "\"distance_real_cm\": " + String(distanceRealCm, 2);
  payload += "}";

  sendPayload("station/water_level", payload);

  if (distanceReservatoryCm < WATER_LEVEL_LOW) {
    sendNotification("Nível de água abaixo do mínimo!");
    setVisualAlert(PIN_RED_LEVEL, PIN_GREEN_LEVEL, 255, 180);
  } else if (distanceReservatoryCm > WATER_LEVEL_HIGH) {
    sendNotification("Nível de água acima do máximo!");
    setVisualAlert(PIN_RED_LEVEL, PIN_GREEN_LEVEL, 255, 0);

    setBuzzerAlert(PIN_BUZZER, "flood");
  } else {
    setVisualAlert(PIN_RED_LEVEL, PIN_GREEN_LEVEL, 0, 255);
  }
  
}

void readDHT22() {
  humi  = dht22.readHumidity();
  tempC = dht22.readTemperature();


  Serial.println("=== Leitura do DHT22 ===");
  if (isnan(tempC) || isnan(tempF) || isnan(humi)) {
    Serial.println("Falha ao ler DHT22!");
  } else {
    Serial.print("Humidity: ");
    Serial.print(humi);
    Serial.print("%  |  ");
    Serial.print("Temperature: ");
    Serial.print(tempC);
    Serial.print("°C  ");


    String payload = "{";
    payload += "\"humidity\": " + String(humi, 2) + ",";
    payload += "\"temperature_c\": " + String(tempC, 2);
    payload += "}";

    sendPayload("station/temperature_humidity", payload);

    if ((tempC > TEMP_SETPOINT) & (humi < HUMI_SETPOINT)) {
      sendNotification("Temperatura alta baixa e Umidade abaixo do mínimo!");
      setVisualAlert(PIN_RED_FIRE, PIN_GREEN_FIRE, 255, 0);
    }else{
      setVisualAlert(PIN_RED_FIRE, PIN_GREEN_FIRE, 0, 255);
    }
  }
  Serial.println("-------------------------------------");
}

void readMPU6050() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  float magnitude = (sqrt(pow(a.acceleration.x, 2) + pow(a.acceleration.y, 2) + pow(a.acceleration.z, 2)));

  Serial.println("=== Leitura do MPU6050 ===");
  Serial.print("Acceleration Magnitude: ");
  Serial.print(magnitude);
  Serial.println(" m/s^2");
  Serial.println("-------------------------------------");

  String payload = "{";
  payload += "\"acceleration_magnitude\": " + String(magnitude, 2);
  payload += "}";

  sendPayload("station/shake", payload);

  if (int(magnitude) > MAGNITUDE_SETPOINT) {
    sendNotification("Atenção TERREMOTO");
    setVisualAlert(PIN_RED_SHAKE, PIN_GREEN_SHAKE, 255, 0);

    setBuzzerAlert(PIN_BUZZER, "shake");
  }else{
    setVisualAlert(PIN_RED_SHAKE, PIN_GREEN_SHAKE, 0, 0);

  }
}

void setBuzzerAlert(int pin_buzzer, String alert) {
  if(alert == "shake"){
    for (int thisNote = 0; thisNote < 8; thisNote++) {
      int noteDuration = 1000 / noteDurationsShake[thisNote];
      tone(pin_buzzer, melodyShake[thisNote], noteDuration);

      int pauseBetweenNotes = noteDuration * 1.30;
      delay(pauseBetweenNotes);
      noTone(pin_buzzer);

    }
  }else {
      for (int thisNote = 0; thisNote < 8; thisNote++) {
        int noteDuration = 1000 / noteDurationsFlood[thisNote];
        tone(pin_buzzer, melodyFlood[thisNote], noteDuration);

        int pauseBetweenNotes = noteDuration * 1.30;
        delay(pauseBetweenNotes);
        noTone(pin_buzzer);
      }
  }
}

void setVisualAlert(int pin_red, int pin_green ,int R, int G) {
  analogWrite(pin_red,R);
  analogWrite(pin_green, G);
  
}

void setup() {
  Serial.begin(115200);
  while (!Serial)
    delay(10);

  Serial.println("Iniciando sensores...");

  setup_wifi();
  client.setServer(mqtt_server, 1883);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

  pinMode(PIN_RED_LEVEL,   OUTPUT);
  pinMode(PIN_GREEN_LEVEL  , OUTPUT);

  pinMode(PIN_RED_SHAKE,   OUTPUT);
  pinMode(PIN_GREEN_SHAKE  , OUTPUT);

  pinMode(PIN_RED_FIRE,   OUTPUT);
  pinMode(PIN_GREEN_FIRE, OUTPUT);

  pinMode(PIN_BUZZER, OUTPUT);

  dht22.begin();

  if (!mpu.begin()) {
    Serial.println("Não encontrou o chip MPU6050");
    while (1) {
      delay(10);
    }
  }
  Serial.println("MPU6050 encontrado!");
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setFilterBandwidth(MPU6050_BAND_5_HZ);
  delay(100);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  readUltrasonic();
  readDHT22();
  readMPU6050();

  delay(1000);
}