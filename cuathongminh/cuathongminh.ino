#include <SPI.h>
#include <MFRC522.h>
#include <ESP8266WiFi.h> // Giữ lại để có thể Serial in địa chỉ IP nếu cần

// Chân phần cứng
#define SS_PIN D4       // Chân SDA cho ESP8266
#define RST_PIN D2      // Chân RST cho ESP8266
#define IN1 D0          // Chân điều khiển động cơ 1 (tiến - mở)
#define IN2 D1          // Chân điều khiển động cơ 2 (lùi - đóng)
#define TRIG D3         // Chân Trigger cho cảm biến siêu âm
#define ECHOIN D8       // Chân Echo cho cảm biến siêu âm bên trong
#define ECHOOUT 3       // Chân Echo cho cảm biến siêu âm bên ngoài

MFRC522 mfrc522(SS_PIN, RST_PIN); // Khởi tạo instance MFRC522
bool rfidActive = false;
bool motorRunning = false;
unsigned long lastActionTime = 0;
const unsigned long actionDelay = 1000; // 1 giây delay giữa các hành động
const unsigned long rfidCloseDelay = 2000; // 2 giây delay sau mở cửa
const unsigned long rfidCheckWindow = 3000; // 3 giây kiểm tra cảm biến ngoài sau RFID

// Đọc khoảng cách từ cảm biến siêu âm
long getDistance(int trigPin, int echoPin) {
  for (int i = 0; i < 3; i++) {
    digitalWrite(trigPin, LOW);
    delayMicroseconds(2);
    digitalWrite(trigPin, HIGH);
    delayMicroseconds(10);
    digitalWrite(trigPin, LOW);
    long duration = pulseIn(echoPin, HIGH, 30000); // timeout 30ms
    if (duration > 0) {
      return duration * 0.034 / 2; // đổi ra cm
    }
    delayMicroseconds(100);
  }
  return -1;
}

// Dừng động cơ
void stopMotor() {
  analogWrite(IN1, 0);
  analogWrite(IN2, 0);
  motorRunning = false;
  Serial.println("Động cơ dừng");
}

// Mở cửa
void openDoor() {
  if (motorRunning) return;
  Serial.println("Mở cửa");
  analogWrite(IN1, 90); // PWM mở
  analogWrite(IN2, 0);
  motorRunning = true;
  delay(600); // Chạy 0.6 giây
  stopMotor();
}

// Đóng cửa
void closeDoor() {
  if (motorRunning) return;
  Serial.println("Đóng cửa");
  analogWrite(IN1, 0);
  analogWrite(IN2, 75); // PWM đóng
  motorRunning = true;
  delay(600); // Chạy 0.6 giây
  stopMotor();
}

void setup() {
  Serial.begin(115200);

  // Khởi tạo phần cứng
  SPI.begin();
  mfrc522.PCD_Init();
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(TRIG, OUTPUT);
  pinMode(ECHOIN, INPUT);
  pinMode(ECHOOUT, INPUT);
  analogWriteFreq(1000);
  analogWrite(IN1, 0);
  analogWrite(IN2, 0);

  Serial.println("Hệ thống khởi động. Đưa thẻ vào đầu đọc hoặc đến gần cảm biến...");
}

void loop() {
  if (millis() - lastActionTime < actionDelay) {
    return;
  }

  // Đọc thẻ RFID
  if (!rfidActive && mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
    rfidActive = true;
    Serial.print("Thẻ UID: ");
    String content = "";
    for (uint8_t i = 0; i < mfrc522.uid.size; i++) {
      Serial.print(mfrc522.uid.uidByte[i] < 0x10 ? "0" : "");
      Serial.print(mfrc522.uid.uidByte[i], HEX);
      content.concat(mfrc522.uid.uidByte[i] < 0x10 ? "0" : "");
      content.concat(String(mfrc522.uid.uidByte[i], HEX));
    }
    Serial.println();
    Serial.print("Thông điệp: ");
    content.toUpperCase();
    if (content == "D1913203" || content == "A36D142D") {
      Serial.println("Truy cập được phép");
      unsigned long startCheckTime = millis();
      bool personDetected = false;
      Serial.println("Kiểm tra cảm biến ngoài trong 3 giây...");
      while (millis() - startCheckTime < rfidCheckWindow) {
        long distanceOutside = getDistance(TRIG, ECHOOUT);
        Serial.print("Khoảng cách ngoài: ");
        Serial.println(distanceOutside);
        if (distanceOutside > 0 && distanceOutside < 4) {
          personDetected = true;
          break;
        }
        delay(100);
      }
      if (personDetected) {
        Serial.println("Phát hiện người bên ngoài, mở cửa");
        openDoor();
        delay(rfidCloseDelay);
        closeDoor();
      } else {
        Serial.println("Không phát hiện người bên ngoài, cửa không mở");
      }
    } else {
      Serial.println("Truy cập bị từ chối");
    }
    mfrc522.PICC_HaltA();
    rfidActive = false;
    lastActionTime = millis();
  }

  // Kiểm tra cảm biến siêu âm
  if (!rfidActive && !motorRunning) {
    long distanceInside = getDistance(TRIG, ECHOIN);
    if (distanceInside > 0 && distanceInside < 4) {
      Serial.println("Phát hiện người bên trong, mở cửa");
      openDoor();
      lastActionTime = millis();
    }

    long distanceOutside = getDistance(TRIG, ECHOOUT);
    if (distanceOutside > 0 && distanceOutside < 4) {
      Serial.println("Phát hiện người bên ngoài, đóng cửa");
      closeDoor();
      lastActionTime = millis();
    }
  }
}
