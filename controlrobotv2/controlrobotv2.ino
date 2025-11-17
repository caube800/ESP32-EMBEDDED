#include "esp_camera.h"
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"
#include "esp32-hal-ledc.h"
#include <sstream>

// Định nghĩa các chân và channel cho 6 servo và LED
#define SERVO1_PIN 2
#define SERVO2_PIN 14
#define SERVO3_PIN 15
#define SERVO4_PIN 13
#define SERVO5_PIN 12
#define SERVO6_PIN 4  
//#define LIGHT_PIN 4 

// Định nghĩa channel cho từng thiết bị
//#define LIGHT_CHANNEL  1  // Channel cho LED
#define SERVO1_CHANNEL 2  // Channel cho Servo 1
#define SERVO2_CHANNEL 3  // Channel cho Servo 2
#define SERVO3_CHANNEL 4  // Channel cho Servo 3
#define SERVO4_CHANNEL 5  // Channel cho Servo 4
#define SERVO5_CHANNEL 6  // Channel cho Servo 5
#define SERVO6_CHANNEL 7  // Channel cho Servo 6

// Camera related constants
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

const char* ssid     = "Minh Ne";
const char* password = "12345678";

// Giá trị ban đầu cho servo
int servo1Val = 4875;
int servo2Val = 4875;
int servo3Val = 4875;
int servo4Val = 4875;
int servo5Val = 4875;
int servo6Val = 4875;

AsyncWebServer server(80);
AsyncWebSocket wsCamera("/Camera");
AsyncWebSocket wsServoInput("/ServoInput");
uint32_t cameraClientId = 0;

// HTML giao diện
const char* htmlHomePage PROGMEM = R"HTMLHOMEPAGE(
<!DOCTYPE html>
<html>
  <head>
  <meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no">
    <style>
    .noselect {
      -webkit-touch-callout: none; 
      -webkit-user-select: none; 
      -khtml-user-select: none; 
      -moz-user-select: none; 
      -ms-user-select: none; 
      user-select: none; 
    }
    .slidecontainer {
      width: 100%;
    }
    .slider {
      -webkit-appearance: none;
      width: 90%;
      height: 20px;
      border-radius: 5px;
      background: #d3d3d3;
      outline: none;
      opacity: 0.7;
      -webkit-transition: .2s;
      transition: opacity .2s;
    }
    .slider:hover {
      opacity: 1;
    }
    .slider::-webkit-slider-thumb {
      -webkit-appearance: none;
      appearance: none;
      width: 40px;
      height: 40px;
      border-radius: 50%;
      background: red;
      cursor: pointer;
    }
    </style>
  </head>
  <body class="noselect" align="center" style="background-color:white">
    <table style="width:400px;margin:auto;table-layout:fixed" CELLSPACING=10>
      <tr>
        <td colspan="2" style="text-align:center">
          <img id="cameraImage" src="" style="width:400px;height:250px">
        </td>
      </tr>
      <tr/><tr/>
      <tr>
        <td style="text-align:left"><b>Servo 1:</b></td>
        <td><input type="range" min="3250" max="6500" value="4875" class="slider" id="Servo1" oninput='sendButtonInput("Servo1",value)'></td>
      </tr>
      <tr/><tr/>
      <tr>
        <td style="text-align:left"><b>Servo 2:</b></td>
        <td><input type="range" min="3250" max="6500" value="4875" class="slider" id="Servo2" oninput='sendButtonInput("Servo2",value)'></td>
      </tr>
      <tr/><tr/>
      <tr>
        <td style="text-align:left"><b>Servo 3:</b></td>
        <td><input type="range" min="3250" max="6500" value="4875" class="slider" id="Servo3" oninput='sendButtonInput("Servo3",value)'></td>
      </tr>
      <tr/><tr/>
      <tr>
        <td style="text-align:left"><b>Servo 4:</b></td>
        <td><input type="range" min="3250" max="6500" value="4875" class="slider" id="Servo4" oninput='sendButtonInput("Servo4",value)'></td>
      </tr>
      <tr/><tr/>
      <tr>
        <td style="text-align:left"><b>Servo 5:</b></td>
        <td><input type="range" min="3250" max="6500" value="4875" class="slider" id="Servo5" oninput='sendButtonInput("Servo5",value)'></td>
      </tr>
      <tr/><tr/>
      <tr>
        <td style="text-align:left"><b>Servo 6:</b></td>
        <td><input type="range" min="3250" max="6500" value="4875" class="slider" id="Servo6" oninput='sendButtonInput("Servo6",value)'></td>
      </tr>
      <tr/><tr/>
      <tr>
        <td style="text-align:left"><b>Light:</b></td>
        <td><input type="range" min="0" max="255" value="0" class="slider" id="Light" oninput='sendButtonInput("Light",value)'></td>
      </tr>
    </table>
    <script>
      var webSocketCameraUrl = "ws:\/\/" + window.location.hostname + "/Camera";
      var webSocketServoInputUrl = "ws:\/\/" + window.location.hostname + "/ServoInput";      
      var websocketCamera;
      var websocketServoInput;
      
      function initCameraWebSocket() {
        websocketCamera = new WebSocket(webSocketCameraUrl);
        websocketCamera.binaryType = 'blob';
        websocketCamera.onopen = function(event){};
        websocketCamera.onclose = function(event){setTimeout(initCameraWebSocket, 2000);};
        websocketCamera.onmessage = function(event){
          var imageId = document.getElementById("cameraImage");
          imageId.src = URL.createObjectURL(event.data);
        };
      }
      
      function initServoInputWebSocket() {
        websocketServoInput = new WebSocket(webSocketServoInputUrl);
        websocketServoInput.onopen = function(event){
          sendButtonInput("Servo1", "4875");
          sendButtonInput("Servo2", "4875");
          sendButtonInput("Servo3", "4875");
          sendButtonInput("Servo4", "4875");
          sendButtonInput("Servo5", "4875");
          sendButtonInput("Servo6", "4875");
          sendButtonInput("Light", "0");
        };
        websocketServoInput.onclose = function(event){setTimeout(initServoInputWebSocket, 2000);};
        websocketServoInput.onmessage = function(event){};        
      }
      
      function initWebSocket() {
        initCameraWebSocket();
        initServoInputWebSocket();
      }

      function sendButtonInput(key, value) {
        var data = key + "," + value;
        websocketServoInput.send(data);
      }
    
      window.onload = initWebSocket;
    </script>
  </body>    
</html>
)HTMLHOMEPAGE";

void handleRoot(AsyncWebServerRequest *request) {
  request->send_P(200, "text/html", htmlHomePage);
}

void handleNotFound(AsyncWebServerRequest *request) {
  request->send(404, "text/plain", "File Not Found");
}

void onServoInputWebSocketEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type,
                               void *arg, uint8_t *data, size_t len) {
  switch (type) {
    case WS_EVT_CONNECT:
      Serial.printf("WebSocket client #%u connected from %s\n", client->id(), client->remoteIP().toString().c_str());
      break;
    case WS_EVT_DISCONNECT:
      Serial.printf("WebSocket client #%u disconnected\n", client->id());
      //ledcWriteChannel(LIGHT_CHANNEL, 0);    // Tắt LED
      ledcWriteChannel(SERVO1_CHANNEL, 4875); // Reset servo về giữa
      ledcWriteChannel(SERVO2_CHANNEL, 4875);
      ledcWriteChannel(SERVO3_CHANNEL, 4875);
      ledcWriteChannel(SERVO4_CHANNEL, 4875);
      ledcWriteChannel(SERVO5_CHANNEL, 4875);
      ledcWriteChannel(SERVO6_CHANNEL, 4875);
      break;
    case WS_EVT_DATA:
      AwsFrameInfo *info = (AwsFrameInfo*)arg;
      if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
        std::string myData = "";
        myData.assign((char *)data, len);
        std::istringstream ss(myData);
        std::string key, value;
        std::getline(ss, key, ',');
        std::getline(ss, value, ',');
        if (value != "") {
          int val = atoi(value.c_str());
          
          // In giá trị thay đổi ra Serial Monitor
          Serial.print(key.c_str());
          Serial.print(": ");
          Serial.println(val);
          
          // if (key == "Light") {
          //   ledcWriteChannel(LIGHT_CHANNEL, val);
          // }
          // else 
          if (key == "Servo1") {
            if (val < 3250) val = 3250;
            else if (val > 6500) val = 6500;
            servo1Val = val;
            ledcWriteChannel(SERVO1_CHANNEL, servo1Val);
          }
          else if (key == "Servo2") {
            if (val < 3250) val = 3250;
            else if (val > 6500) val = 6500;
            servo2Val = val;
            ledcWriteChannel(SERVO2_CHANNEL, servo2Val);
          }
          else if (key == "Servo3") {
            if (val < 3250) val = 3250;
            else if (val > 6500) val = 6500;
            servo3Val = val;
            ledcWriteChannel(SERVO3_CHANNEL, servo3Val);
          }
          else if (key == "Servo4") {
            if (val < 3250) val = 3250;
            else if (val > 6500) val = 6500;
            servo4Val = val;
            ledcWriteChannel(SERVO4_CHANNEL, servo4Val);
          }
          else if (key == "Servo5") {
            if (val < 3250) val = 3250;
            else if (val > 6500) val = 6500;
            servo5Val = val;
            ledcWriteChannel(SERVO5_CHANNEL, servo5Val);
          }
          else if (key == "Servo6") {
            if (val < 3250) val = 3250;
            else if (val > 6500) val = 6500;
            servo6Val = val;
            ledcWriteChannel(SERVO6_CHANNEL, servo6Val);
          }
        }
      }
      break;
  }
}

void onCameraWebSocketEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type,
                           void *arg, uint8_t *data, size_t len) {
  switch (type) {
    case WS_EVT_CONNECT:
      Serial.printf("WebSocket client #%u connected from %s\n", client->id(), client->remoteIP().toString().c_str());
      cameraClientId = client->id();
      break;
    case WS_EVT_DISCONNECT:
      Serial.printf("WebSocket client #%u disconnected\n", client->id());
      cameraClientId = 0;
      break;
  }
}

void setupCamera() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;  // Channel 0 dành cho camera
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
  config.frame_size = FRAMESIZE_VGA;
  config.jpeg_quality = 10;
  config.fb_count = 1;

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x", err);
    return;
  }
}

void sendCameraPicture() {
  if (cameraClientId == 0) return;
  camera_fb_t * fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("Frame buffer could not be acquired");
    return;
  }
  wsCamera.binary(cameraClientId, fb->buf, fb->len);
  esp_camera_fb_return(fb);
}

void initServoAndFlash() {
  // Gắn và cấu hình PWM cho LED với channel cụ thể
  // ledcAttachChannel(LIGHT_PIN, 5000, 8, LIGHT_CHANNEL);  // 5000 Hz, 8-bit, channel 1
  // ledcWriteChannel(LIGHT_CHANNEL, 0);                    // Tắt LED ban đầu
  
  // Gắn và cấu hình PWM cho 6 servo với các channel cụ thể
  ledcAttachChannel(SERVO1_PIN, 50, 16, SERVO1_CHANNEL);  // 50 Hz, 16-bit, channel 2
  ledcAttachChannel(SERVO2_PIN, 50, 16, SERVO2_CHANNEL);  // 50 Hz, 16-bit, channel 3
  ledcAttachChannel(SERVO3_PIN, 50, 16, SERVO3_CHANNEL);  // 50 Hz, 16-bit, channel 4
  ledcAttachChannel(SERVO4_PIN, 50, 16, SERVO4_CHANNEL);  // 50 Hz, 16-bit, channel 5
  ledcAttachChannel(SERVO5_PIN, 50, 16, SERVO5_CHANNEL);  // 50 Hz, 16-bit, channel 6
  ledcAttachChannel(SERVO6_PIN, 50, 16, SERVO6_CHANNEL);  // 50 Hz, 16-bit, channel 7

  // Khởi tạo vị trí ban đầu cho servo
  ledcWriteChannel(SERVO1_CHANNEL, servo1Val);
  ledcWriteChannel(SERVO2_CHANNEL, servo2Val);
  ledcWriteChannel(SERVO3_CHANNEL, servo3Val);
  ledcWriteChannel(SERVO4_CHANNEL, servo4Val);
  ledcWriteChannel(SERVO5_CHANNEL, servo5Val);
  ledcWriteChannel(SERVO6_CHANNEL, servo6Val);
}

void setup(void) {
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
  Serial.begin(115200);
  
  initServoAndFlash();
  
  WiFi.softAP(ssid, password);
  IPAddress IP = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(IP);

  server.on("/", HTTP_GET, handleRoot);
  server.onNotFound(handleNotFound);
  
  wsCamera.onEvent(onCameraWebSocketEvent);
  server.addHandler(&wsCamera);

  wsServoInput.onEvent(onServoInputWebSocketEvent);
  server.addHandler(&wsServoInput);

  server.begin();
  Serial.println("HTTP server started");

  setupCamera();
}

void loop() {
  wsCamera.cleanupClients(); 
  wsServoInput.cleanupClients(); 
  sendCameraPicture();
}