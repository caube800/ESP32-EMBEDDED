#define BLYNK_TEMPLATE_ID "TMPL6nXkACPyu"
#define BLYNK_TEMPLATE_NAME "Control Robot"
#define BLYNK_AUTH_TOKEN "TE2V1BQmF0_GdfsgidVrkGdCLmCQVvuJ"

#include "src/OV2640.h"
#include <WiFi.h>
#include <WebServer.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <ESP32Servo.h>

#define CAMERA_MODEL_AI_THINKER

#include "camera_pins.h"

#define SSID1 "Minh Trong"
#define PWD1 "0123456789"

// Định nghĩa chân đèn flash
#define FLASH_PIN 4  // GPIO 4 thường là đèn flash trên ESP32-CAM
#define PWM_FREQ 5000  // Tần số PWM
#define PWM_RESOLUTION 8  // Độ phân giải PWM (8-bit: 0-255)

Servo servo1;
Servo servo2;
Servo servo3;
Servo servo4;
Servo servo5;
Servo servo6;

#define SERVO_PIN1 0
#define SERVO_PIN2 2
#define SERVO_PIN3 14
#define SERVO_PIN4 15
#define SERVO_PIN5 13
#define SERVO_PIN6 12

// Điều khiển servo
BLYNK_WRITE(V0) {
  int value = param.asInt();
  servo1.write(value);
  Serial.print("Servo 1 position V0: ");
  Serial.println(value);
}

BLYNK_WRITE(V1) {
  int value = param.asInt();
  servo2.write(value);
  Serial.print("Servo 2 position V1: ");
  Serial.println(value);
}

BLYNK_WRITE(V2) {
  int value = param.asInt();
  servo3.write(value);
  Serial.print("Servo 3 position V2: ");
  Serial.println(value);
}

BLYNK_WRITE(V3) {
  int value = param.asInt();
  servo4.write(value);
  Serial.print("Servo 4 position V3: ");
  Serial.println(value);
}

BLYNK_WRITE(V4) {
  int value = param.asInt();
  servo5.write(value);
  Serial.print("Servo 5 position V4: ");
  Serial.println(value);
}

BLYNK_WRITE(V5) {
  int value = param.asInt();
  servo6.write(value);
  Serial.print("Servo 6 position V5: ");
  Serial.println(value);
}

// Điều khiển độ sáng đèn flash qua slider (Virtual Pin V6)
BLYNK_WRITE(V7) {
  int value = param.asInt();  // Giá trị từ 0-255 từ slider
  ledcWrite(FLASH_PIN, value);
  Serial.print("Flash brightness V6: ");
  Serial.println(value);
}

OV2640 cam;
WebServer server(80);

const char HEADER[] = "HTTP/1.1 200 OK\r\n" \
                      "Access-Control-Allow-Origin: *\r\n" \
                      "Content-Type: multipart/x-mixed-replace; boundary=123456789000000000000987654321\r\n";
const char BOUNDARY[] = "\r\n--123456789000000000000987654321\r\n";
const char CTNTTYPE[] = "Content-Type: image/jpeg\r\nContent-Length: ";
const int hdrLen = strlen(HEADER);
const int bdrLen = strlen(BOUNDARY);
const int cntLen = strlen(CTNTTYPE);

void handle_jpg_stream(void) {
  char buf[32];
  int s;
  WiFiClient client = server.client();

  client.write(HEADER, hdrLen);
  client.write(BOUNDARY, bdrLen);

  while (true) {
    if (!client.connected()) break;
    cam.run();
    s = cam.getSize();
    client.write(CTNTTYPE, cntLen);
    sprintf(buf, "%d\r\n\r\n", s);
    client.write(buf, strlen(buf));
    client.write((char *)cam.getfb(), s);
    client.write(BOUNDARY, bdrLen);
  }
}

const char JHEADER[] = "HTTP/1.1 200 OK\r\n" \
                       "Content-disposition: inline; filename=capture.jpg\r\n" \
                       "Content-type: image/jpeg\r\n\r\n";
const int jhdLen = strlen(JHEADER);

void handle_jpg(void) {
  WiFiClient client = server.client();
  cam.run();
  if (!client.connected()) return;
  client.write(JHEADER, jhdLen);
  client.write((char *)cam.getfb(), cam.getSize());
}

void handleNotFound() {
  String message = "Server is running!\n\n";
  message += "URI: ";
  message += server.uri();
  message += "\nMethod: ";
  message += (server.method() == HTTP_GET) ? "GET" : "POST";
  message += "\nArguments: ";
  message += server.args();
  message += "\n";
  server.send(200, "text/plain", message);
}

void setup() {
  Serial.begin(115200);

  pinMode(FLASH_PIN, OUTPUT);
  pinMode(SERVO_PIN1, OUTPUT);
  pinMode(SERVO_PIN2, OUTPUT);
  pinMode(SERVO_PIN3, OUTPUT);
  pinMode(SERVO_PIN4, OUTPUT);
  pinMode(SERVO_PIN5, OUTPUT);
  pinMode(SERVO_PIN6, OUTPUT);

  // Khởi tạo servo
  servo1.attach(SERVO_PIN1);
  servo1.write(90);
  servo2.attach(SERVO_PIN2);
  servo2.write(90);
  servo3.attach(SERVO_PIN3);
  servo3.write(90);
  servo4.attach(SERVO_PIN4);
  servo4.write(90);
  servo5.attach(SERVO_PIN5);
  servo5.write(90);
  servo6.attach(SERVO_PIN6);
  servo6.write(90);

  // Cấu hình PWM cho đèn flash
  ledcAttach(FLASH_PIN, PWM_FREQ, PWM_RESOLUTION);
  ledcWrite(FLASH_PIN, 0);  // Tắt đèn flash mặc định

  // Cấu hình camera
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;

  config.frame_size = FRAMESIZE_QVGA;
  config.jpeg_quality = 12;
  config.fb_count = 2;

#if defined(CAMERA_MODEL_ESP_EYE)
  pinMode(13, INPUT_PULLUP);
  pinMode(14, INPUT_PULLUP);
#endif

  cam.init(config);

  WiFi.mode(WIFI_STA);
  WiFi.begin(SSID1, PWD1);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(F("."));
  }
  IPAddress ip = WiFi.localIP();
  Serial.println(F("WiFi connected"));
  Serial.println("");
  Serial.println(ip);
  Serial.print("Stream Link: http://");
  Serial.print(ip);
  Serial.println("/mjpeg/1");

  server.on("/mjpeg/1", HTTP_GET, handle_jpg_stream);
  server.on("/jpg", HTTP_GET, handle_jpg);
  server.onNotFound(handleNotFound);
  server.begin();

  Blynk.begin(BLYNK_AUTH_TOKEN, SSID1, PWD1);
}

// Sử dụng millis() để kiểm soát thời gian
unsigned long previousMillis = 0;
const long interval = 10; // Khoảng thời gian giữa các lần xử lý (10ms)

void loop() {
  server.handleClient(); // Xử lý WebServer 
  Blynk.run();
  delay(10);
}