#define BLYNK_TEMPLATE_ID "TMPL6M-sdKl2b"
#define BLYNK_TEMPLATE_NAME "PHÒNG HỌC THÔNG MINH"
#define BLYNK_AUTH_TOKEN "i9GLQogp0NJaaTCMTe3BO9tPqosDDIP1"

// Include libraries for ESP32
#include <WiFi.h>          // ESP32 WiFi library
#include <BlynkSimpleEsp32.h> // Blynk library for ESP32

// Pin definitions for ESP32 
#define TRIG_PIN1  32   
#define ECHO_PIN1  12    
#define ECHO_PIN2  34
#define TRIG_PIN2  25  

char ssid[] = "Minh Trong";
char pass[] = "0123456789";

long thoi_gian1, thoi_gian2;
int khoang_cach1, khoang_cach2;
int songuoi = 0;
String hangdoi = "";
int timeout = 0;

BlynkTimer timer;

void setup() {
  Serial.begin(115200); // Higher baud rate for ESP32 (optional, can keep 9600)
  pinMode(TRIG_PIN1, OUTPUT);
  pinMode(TRIG_PIN2, OUTPUT);
  pinMode(ECHO_PIN1, INPUT);
  pinMode(ECHO_PIN2, INPUT);

  // Initial distance measurement
  doKhoangCach1();
  doKhoangCach2();

  // Connect to Blynk
  WiFi.begin(ssid, pass);
  Serial.print("Đang kết nối WiFi...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("Đã kết nối WiFi!");
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  // Send data every second
  timer.setInterval(1000L, sendSensor);
}

void loop() {
  khoang_cach1 = doKhoangCach1();
  khoang_cach2 = doKhoangCach2();

  Serial.print("Khoảng cách 1: ");
  Serial.print(khoang_cach1);
  Serial.print(" cm | Khoảng cách 2: ");
  Serial.print(khoang_cach2);
  Serial.print(" cm | Số người: ");
  Serial.println(songuoi);

  if (khoang_cach1 < 30 && hangdoi.charAt(0) != '1') {
    hangdoi += "1";
  } else if (khoang_cach2 < 30 && hangdoi.charAt(0) != '2') {
    hangdoi += "2";
  }

  if (hangdoi.equals("12")) {
    songuoi++;
    hangdoi = "";
    delay(550);
  } else if (hangdoi.equals("21") && songuoi > 0) {
    songuoi--;
    hangdoi = "";
    delay(550);
  }

  if (hangdoi.length() > 2 || hangdoi.equals("11") || hangdoi.equals("22") || timeout > 200) {
    hangdoi = "";
  }

  if (hangdoi.length() == 1) {
    timeout++;
  } else {
    timeout = 0;
  }

  Blynk.run();
  timer.run();
}

int doKhoangCach1() {
  digitalWrite(TRIG_PIN1, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN1, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN1, LOW);
  
  thoi_gian1 = pulseIn(ECHO_PIN1, HIGH);
  khoang_cach1 = thoi_gian1 * 0.034 / 2;
  
  return khoang_cach1;
}

int doKhoangCach2() {
  digitalWrite(TRIG_PIN2, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN2, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN2, LOW);
  
  thoi_gian2 = pulseIn(ECHO_PIN2, HIGH);
  khoang_cach2 = thoi_gian2 * 0.034 / 2;
  
  return khoang_cach2;
}

void sendSensor() {
  Blynk.virtualWrite(V0, songuoi);
}