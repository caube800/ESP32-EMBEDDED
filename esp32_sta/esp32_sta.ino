#include<WiFi.h>
const char *ssid="Minh Trong";
const char *password="0123456789";
void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  Serial.print(" ");
  Serial.print("connecting to wf...");
  WiFi.begin(ssid,password);
  while(WiFi.status()!= WL_CONNECTED){
    delay(500);
    Serial.print(".");

  }
  Serial.println(" ");
  Serial.println("wf connected.");
  Serial.print("IP address: ");
  Serial.print(WiFi.localIP());
}

void loop() {
  // put your main code here, to run repeatedly:

}
