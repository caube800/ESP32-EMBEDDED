#define BLYNK_TEMPLATE_ID "TMPL6M-sdKl2b"
#define BLYNK_TEMPLATE_NAME "PHÒNG HỌC THÔNG MINH"
#define BLYNK_AUTH_TOKEN "i9GLQogp0NJaaTCMTe3BO9tPqosDDIP1" 

#include <WiFi.h>             
#include <BlynkSimpleEsp32.h> 
#include <SPI.h>            
#include <MFRC522.h>        
#include <HTTPClient.h>      

#define TRIG_PIN1 32
#define ECHO_PIN1 12
#define TRIG_PIN2 25
#define ECHO_PIN2 34

long thoi_gian1, thoi_gian2;
int khoang_cach1, khoang_cach2;
int songuoi = 0;
String hangdoi = ""; 
int timeout_sensor = 0;

BlynkTimer timer;

#define SS_PIN 16  
#define RST_PIN 17 

MFRC522 rfid(SS_PIN, RST_PIN); 
String uidString;              

String Web_App_URL = "https://script.google.com/macros/s/AKfycbwUDEDgmXp9vwoUu6VOu9cnbDKAkcbCwUvAHyoJq7hVQwthQYBkwN_MHKYkq3s_oGKEog/exec";

#define On_Board_LED_PIN 2 
#define btnIO 15         
#define ledIO 4          
#define buzzer 5      

// Cấu trúc dữ liệu sinh viên
#define MAX_STUDENTS 20
struct Student {
  String id;     
  char code[20]; 
  char name[50]; 
};
Student students[MAX_STUDENTS];
int studentCount = 0; 

int runMode = 2; // Chế độ hoạt động: 1 = writeUIDSheet, 2 = writeLogSheet

bool btnIOState = HIGH;         
unsigned long timeDelay = 0;    
unsigned long timeDelayRFID = 0; 
bool InOutState = 0;            


char ssid[] = "Minh Trong";    
char pass[] = "0123456789"; 

int doKhoangCach1();
int doKhoangCach2();
void sendSensor();

void beep(int n, int d);
void readUID();
bool readDataSheet();
void writeUIDSheet();
void writeLogSheet();
String urlencode(String str);
char* getStudentNameById(const char* uid); 
int countElements(const char* data, char delimiter);

void setup() {
  Serial.begin(115200);
  Serial.println("He thong Phong hoc Thong minh Dang khoi dong...");

  pinMode(TRIG_PIN1, OUTPUT);
  pinMode(ECHO_PIN1, INPUT);
  pinMode(TRIG_PIN2, OUTPUT);
  pinMode(ECHO_PIN2, INPUT);

  pinMode(buzzer, OUTPUT);
  digitalWrite(buzzer, LOW);
  pinMode(btnIO, INPUT_PULLUP); 
  pinMode(ledIO, OUTPUT);
  digitalWrite(ledIO, InOutState); 
  pinMode(On_Board_LED_PIN, OUTPUT);
  digitalWrite(On_Board_LED_PIN, LOW); 

  SPI.begin();
  rfid.PCD_Init();
  Serial.println("Da khoi tao MFRC522.");

  Serial.print("Dang ket noi WiFi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, pass);
  int wifi_retry_count = 0;
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    digitalWrite(On_Board_LED_PIN, !digitalRead(On_Board_LED_PIN)); 
    wifi_retry_count++;
    if (wifi_retry_count > 20) { 
        Serial.println("\nKhong the ket noi WiFi. Kiem tra lai thong tin dang nhap.");
        break;
    }
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nDa ket noi WiFi!");
    Serial.print("Dia chi IP: ");
    Serial.println(WiFi.localIP());
    digitalWrite(On_Board_LED_PIN, HIGH); // Bật LED board khi kết nối thành công

    Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
    Serial.println("Da khoi tao Blynk.");

    if (!readDataSheet()) {
      Serial.println("Loi: Khong the doc du lieu tu Google Sheet!");
    } else {
      Serial.println("Da doc thanh cong du lieu sinh vien tu Google Sheet.");
    }
  } else {
    Serial.println("\nKhoi dong khong thanh cong do loi WiFi.");
  }

  doKhoangCach1();
  doKhoangCach2();

  timer.setInterval(1000L, sendSensor);

  Serial.println("He thong da san sang!");
  beep(1, 100); 
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    Blynk.run(); 
  }
  timer.run(); 
  
  khoang_cach1 = doKhoangCach1();
  khoang_cach2 = doKhoangCach2();

  /*
  Serial.print("Khoang cach 1: "); Serial.print(khoang_cach1); Serial.print(" cm | ");
  Serial.print("Khoang cach 2: "); Serial.print(khoang_cach2); Serial.print(" cm | ");
  Serial.print("So nguoi: "); Serial.println(songuoi);
  Serial.print("Hang doi: "); Serial.println(hangdoi);
  */

  if (khoang_cach1 < 30 && hangdoi.charAt(0) != '1') {
    hangdoi += "1";
    timeout_sensor = 0; 
  } else if (khoang_cach2 < 30 && hangdoi.charAt(0) != '2') {
    hangdoi += "2";
    timeout_sensor = 0; 
  }

  if (hangdoi.equals("12")) {
    songuoi++;
    Serial.print("Nguoi vao! Tong so: "); Serial.println(songuoi);
    hangdoi = "";
    delay(550);
  } else if (hangdoi.equals("21")) {
    if (songuoi > 0) {
      songuoi--;
      Serial.print("Nguoi ra! Tong so: "); Serial.println(songuoi);
    } else {
      Serial.println("Khong co ai de ra!");
    }
    hangdoi = "";
    delay(550);
  }

  if (hangdoi.length() > 0) { 
      timeout_sensor++;
  }

  if (hangdoi.length() > 2 || hangdoi.equals("11") || hangdoi.equals("22") || timeout_sensor > 200) { 
    if (hangdoi.length() > 0) { 
    }
    hangdoi = "";
    timeout_sensor = 0;
  }

  if (millis() - timeDelayRFID > 500) {
    if (WiFi.status() == WL_CONNECTED) { 
        readUID();
    }
    timeDelayRFID = millis();
  }
  if (digitalRead(btnIO) == LOW) { 
    if (btnIOState == HIGH) {     
      if (millis() - timeDelay > 300) { 
        InOutState = !InOutState;       
        digitalWrite(ledIO, InOutState); 
        if (InOutState == 0) {
          Serial.println("Chuyen sang che do: DIEM DANH VAO");
          beep(1,50);
        } else {
          Serial.println("Chuyen sang che do: DIEM DANH RA");
          beep(2,50);
        }
        timeDelay = millis();
      }
      btnIOState = LOW;
    }
  } else {
    btnIOState = HIGH; 
  }
   delay(10); 
}

int doKhoangCach1() {
  digitalWrite(TRIG_PIN1, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN1, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN1, LOW);
  
  thoi_gian1 = pulseIn(ECHO_PIN1, HIGH, 25000); 
  if (thoi_gian1 == 0) return 999; 
  return thoi_gian1 * 0.034 / 2;
}

int doKhoangCach2() {
  digitalWrite(TRIG_PIN2, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN2, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN2, LOW);
  
  thoi_gian2 = pulseIn(ECHO_PIN2, HIGH, 25000); 
  if (thoi_gian2 == 0) return 999;
  return thoi_gian2 * 0.034 / 2;
}

void sendSensor() {
  if (WiFi.status() == WL_CONNECTED) {
    Blynk.virtualWrite(V0, songuoi); 
  }
}

void beep(int n, int d) {
  for (int i = 0; i < n; i++) {
    digitalWrite(buzzer, HIGH);
    delay(d);
    digitalWrite(buzzer, LOW);
    if (i < n - 1) delay(d); 
  }
}

void readUID() {
  if (!rfid.PICC_IsNewCardPresent()) {
    return;
  }

  if (!rfid.PICC_ReadCardSerial()) {
    return;
  }

  uidString = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
    uidString.concat(String(rfid.uid.uidByte[i] < 0x10 ? "0" : ""));
    uidString.concat(String(rfid.uid.uidByte[i], HEX));
  }
  uidString.toUpperCase();
  Serial.println("--------------------");
  Serial.print("Card UID: " + uidString);

  char* studentName = getStudentNameById(uidString.c_str());

  if (studentName != nullptr) {
    Serial.print(" - Ten: ");
    Serial.println(studentName);
    beep(1, 150);
  } else {
    Serial.println(" - Khong tim thay sinh vien voi UID nay.");
    beep(3, 70); 
  }
  
  if (runMode == 1) {
    writeUIDSheet(); 
  } else if (runMode == 2) {
    if (studentName != nullptr) { 
        writeLogSheet();
    } else {
        Serial.println("UID khong co trong danh sach, khong ghi log.");
    }
  }

  rfid.PICC_HaltA(); 
  rfid.PCD_StopCrypto1(); 
}

bool readDataSheet() {
  if (WiFi.status() == WL_CONNECTED) {
    digitalWrite(On_Board_LED_PIN, LOW); 

    String Read_Data_URL = Web_App_URL + "?sts=read";
    Serial.println("\nDoc du lieu tu Google Spreadsheet...");
    Serial.print("URL: "); Serial.println(Read_Data_URL);

    HTTPClient http;
    http.begin(Read_Data_URL.c_str());
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

    int httpCode = http.GET();
    Serial.print("HTTP Status Code: "); Serial.println(httpCode);
    
    studentCount = 0; 
    if (httpCode > 0) {
      if (httpCode == HTTP_CODE_OK || httpCode == HTTP_CODE_MOVED_PERMANENTLY) {
        String payload = http.getString();
        Serial.println("Payload: " + payload);

        if (payload.length() > 0 && payload != "error" && payload != "[]") {
            char charArray[payload.length() + 1];
            payload.toCharArray(charArray, payload.length() + 1);

            char *token = strtok(charArray, ",");
            while (token != NULL && studentCount < MAX_STUDENTS) {
                token = strtok(NULL, ","); 
                if (token == NULL) break;
                strncpy(students[studentCount].code, token, sizeof(students[studentCount].code) - 1);
                students[studentCount].code[sizeof(students[studentCount].code) - 1] = '\0'; // Đảm bảo null-terminated

                token = strtok(NULL, ",");
                if (token == NULL) break;
                strncpy(students[studentCount].name, token, sizeof(students[studentCount].name) - 1);
                students[studentCount].name[sizeof(students[studentCount].name) - 1] = '\0'; // Đảm bảo null-terminated
                
                studentCount++;
                token = strtok(NULL, ","); // Chuyển sang bản ghi tiếp theo (ID của bản ghi tiếp theo)
            }
            Serial.printf("Da doc duoc %d sinh vien.\n", studentCount);
        } else {
            Serial.println("Khong co du lieu sinh vien hoac payload loi.");
        }
      }
    } else {
      Serial.printf("Loi HTTP GET: %s\n", http.errorToString(httpCode).c_str());
    }
    http.end();
    digitalWrite(On_Board_LED_PIN, HIGH);
    return studentCount > 0;
  }
  return false;
}

void writeUIDSheet() { 
  if (WiFi.status() == WL_CONNECTED && uidString.length() > 0) {
    String Send_Data_URL = Web_App_URL + "?sts=writeuid";
    Send_Data_URL += "&uid=" + uidString;

    Serial.println("\nGui UID len Google Spreadsheet...");
    Serial.print("URL: "); Serial.println(Send_Data_URL);

    HTTPClient http;
    http.begin(Send_Data_URL.c_str());
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    int httpCode = http.GET();
    Serial.print("HTTP Status Code: "); Serial.println(httpCode);

    if (httpCode > 0) {
      if (httpCode == HTTP_CODE_OK || httpCode == HTTP_CODE_MOVED_PERMANENTLY) {
        String payload = http.getString();
        Serial.println("Payload: " + payload);
      }
    } else {
      Serial.printf("Loi HTTP GET khi ghi UID: %s\n", http.errorToString(httpCode).c_str());
    }
    http.end();
  }
}

void writeLogSheet() { // Ghi log điểm danh (UID, Tên, Trạng thái Vào/Ra, Thời gian)
  if (WiFi.status() == WL_CONNECTED && uidString.length() > 0) {
    char* studentName = getStudentNameById(uidString.c_str());
    if (studentName == nullptr) {
      Serial.println("UID khong ton tai trong danh sach, khong ghi log.");
      beep(2,100);
      return;
    }

    String Send_Data_URL = Web_App_URL + "?sts=writelog";
    Send_Data_URL += "&uid=" + uidString;
    Send_Data_URL += "&name=" + urlencode(String(studentName));
    Send_Data_URL += "&inout=" + urlencode(InOutState == 0 ? "VÀO" : "RA");
    // Google Apps Script sẽ tự thêm thời gian

    Serial.println("\nGui Log diem danh len Google Spreadsheet...");
    Serial.print("URL: "); Serial.println(Send_Data_URL);

    HTTPClient http;
    http.begin(Send_Data_URL.c_str());
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    int httpCode = http.GET();
    Serial.print("HTTP Status Code: "); Serial.println(httpCode);

    if (httpCode > 0) {
       if (httpCode == HTTP_CODE_OK || httpCode == HTTP_CODE_MOVED_PERMANENTLY) {
        String payload = http.getString();
        Serial.println("Payload: " + payload);
        if (payload.indexOf("thanh cong") != -1 || payload.indexOf("Success") != -1) {
            beep(1, 200); 
        } else {
            beep(2, 80); 
        }
      }
    } else {
      Serial.printf("Loi HTTP GET khi ghi Log: %s\n", http.errorToString(httpCode).c_str());
      beep(3,100); 
    }
    http.end();
  }
}

String urlencode(String str) {
  String encodedString = "";
  char c;
  char code0;
  char code1;
  for (unsigned int i = 0; i < str.length(); i++) { 
    if (c == ' ') {
      encodedString += '+';
    } else if (isalnum(c)) {
      encodedString += c;
    } else {
      code1 = (c & 0XF) + '0';
      if ((c & 0XF) > 9) {
        code1 = (c & 0XF) - 10 + 'A';
      }
      c = (c >> 4) & 0XF;
      code0 = c + '0';
      if (c > 9) {
        code0 = c - 10 + 'A';
      }
      encodedString += '%';
      encodedString += code0;
      encodedString += code1;
    }
    yield(); 
  }
  return encodedString;
}

char* getStudentNameById(const char* uid_to_find) {
  for (int i = 0; i < studentCount; i++) {
    if (strcmp(students[i].code, uid_to_find) == 0) {
      return students[i].name;
    }
  }
  return nullptr;
}

