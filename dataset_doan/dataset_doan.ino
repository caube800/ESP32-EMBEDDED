#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "time.h"
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>

//---------------- CẤU HÌNH WIFI & SERVER ----------------
const char* ssid = "Home";
const char* password = "hanh030874";
const char* scriptURL = "https://script.google.com/macros/s/AKfycbzrZmiCv7UMiD9A5c8lO7W60Nd6ogzGP7O62NeM3JXPtHiatP2oopGkO-fzA5nEGBPY/exec";

//---------------- CẤU HÌNH NTP ----------------
const char* ntpServer = "pool.ntp.org";
const long  gmtOffset_sec = 7 * 3600;
const int   daylightOffset_sec = 0;

//---------------- CẤU HÌNH CẢM BIẾN ----------------
const int triggerPin = 18;
const int echoPinKPH = 12;
const int echoPinPH  = 14;

const float PH_EMPTY = 8.45;
const float PH_FULL  = 1.70;
const float KPH_EMPTY = 7.89;
const float KPH_FULL  = 2.90;

//---------------- BIẾN TOÀN CỤC  ----------------
SemaphoreHandle_t xMutex;
float shared_phPercent = 0;
float shared_kphPercent = 0;
struct tm timeinfo; 

//---------------- HÀM LỌC NHIỄU ----------------
float getStableDistance(int echoPin) {
  float readings[5];
  for (int i = 0; i < 5; i++) {
    digitalWrite(triggerPin, LOW);
    delayMicroseconds(2);
    digitalWrite(triggerPin, HIGH);
    delayMicroseconds(10);
    digitalWrite(triggerPin, LOW);
    
    float duration = pulseIn(echoPin, HIGH, 30000); 
    if (duration == 0) {
      readings[i] = 999;
    } else {
      readings[i] = duration * 0.034 / 2.0;
    }
    delay(15); 
  }
  for (int i = 0; i < 4; i++) {
    for (int j = i + 1; j < 5; j++) {
      if (readings[i] > readings[j]) {
        float temp = readings[i];
        readings[i] = readings[j];
        readings[j] = temp;
      }
    }
  }
  return readings[2];
}

//---------------- TASK 1: ĐỌC CẢM BIẾN ----------------
void TaskReadSensors(void *pvParameters) {
  (void) pvParameters;

  for (;;) {
    float distPH = getStableDistance(echoPinPH);
    vTaskDelay(60 / portTICK_PERIOD_MS); 
    float distKPH = getStableDistance(echoPinKPH);
    if (xSemaphoreTake(xMutex, portMAX_DELAY) == pdTRUE) {
      shared_phPercent = constrain(map(distPH, PH_FULL, PH_EMPTY, 100, 0), 0, 100);
      shared_kphPercent = constrain(map(distKPH, KPH_FULL, KPH_EMPTY, 100, 0), 0, 100);
      xSemaphoreGive(xMutex); 
    }
    vTaskDelay(1000 / portTICK_PERIOD_MS); 
  }
}

//---------------- TASK 2: TÍNH TOÁN VÀ GỬI DATA ----------------
void TaskUploadData(void *pvParameters) {
  (void) pvParameters;
  float local_ph = 0, local_kph = 0;
  float last_ph = 0, last_kph = 0;
  unsigned long lastTimeCalc = 0;
  bool firstRun = true;
  lastTimeCalc = millis();
  if (xSemaphoreTake(xMutex, portMAX_DELAY) == pdTRUE) {
     last_ph = shared_phPercent;
     last_kph = shared_kphPercent;
     xSemaphoreGive(xMutex);
  }
  for (;;) {
    vTaskDelay(10000 / portTICK_PERIOD_MS); 
    if(!getLocalTime(&timeinfo)){
      Serial.println("Failed to obtain time");
    }
    if (xSemaphoreTake(xMutex, portMAX_DELAY) == pdTRUE) {
      local_ph = shared_phPercent;
      local_kph = shared_kphPercent;
      xSemaphoreGive(xMutex);
    }
    unsigned long now = millis();
    float timeDiff = (now - lastTimeCalc) / 60000.0; 
    
    float PH_Rate = 0, KPH_Rate = 0;
    float Time_PH = -1, Time_KPH = -1;

    if (timeDiff >= 0.1) {
      PH_Rate = (local_ph - last_ph) / timeDiff;
      KPH_Rate = (local_kph - last_kph) / timeDiff;
    }

    if (PH_Rate > 0) Time_PH = (100.0 - local_ph) / PH_Rate;
    if (KPH_Rate > 0) Time_KPH = (100.0 - local_kph) / KPH_Rate;
    if (WiFi.status() == WL_CONNECTED) {
      HTTPClient http;
      http.begin(scriptURL);
      http.addHeader("Content-Type", "application/json");
      StaticJsonDocument<256> doc;
      doc["PH_Percent"] = local_ph;
      doc["KPH_Percent"] = local_kph;
      doc["Hour_Of_Day"] = timeinfo.tm_hour;
      doc["Day_Of_Week"] = timeinfo.tm_wday;
      doc["PH_Rate_Of_Change"] = PH_Rate;
      doc["KPH_Rate_Of_Change"] = KPH_Rate;
      doc["Time_To_Full_PH"] = Time_PH;
      doc["Time_To_Full_KPH"] = Time_KPH;

      String json;
      serializeJson(doc, json);
      
      Serial.println("Sending data...");
      int code = http.POST(json);
      Serial.print("POST Code: "); Serial.println(code);
      if (code > 0) {
          Serial.println(json);
      } else {
          Serial.printf("Error: %s\n", http.errorToString(code).c_str());
      }
      http.end();
    } else {
      Serial.println("WiFi Disconnected");
      WiFi.reconnect();
    }
    last_ph = local_ph;
    last_kph = local_kph;
    lastTimeCalc = now;
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(triggerPin, OUTPUT);
  pinMode(echoPinKPH, INPUT);
  pinMode(echoPinPH, INPUT);
  WiFi.begin(ssid, password);
  Serial.print("Connecting WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(200);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected!");
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  Serial.println("Waiting for NTP...");
  while (!getLocalTime(&timeinfo)) {
    Serial.print(".");
    delay(1000);
  }
  Serial.println("\nTime Synced!");
  xMutex = xSemaphoreCreateMutex();

  // --- KHỞI TẠO RTOS TASKS ---
  xTaskCreatePinnedToCore(
    TaskReadSensors,   
    "ReadSensors",    
    4096,             
    NULL,            
    2,               
    NULL,              
    1                
  );
  xTaskCreatePinnedToCore(
    TaskUploadData,
    "UploadData",
    8192,              
    NULL,
    1,               
    NULL,
    1                
  );
}

void loop() {
  vTaskDelete(NULL);
}