#include<Wire.h>
#include"SSD1306.h"
SSD1306 oled(0x3c,21,22); // i2c address, sda, scl
void setup() {
  // put your setup code here, to run once:
  oled.init();
  oled.flipScreenVertically();
  oled.setFont(ArialMT_Plain_16);
}

void loop() {
  // put your main code here, to run repeatedly:
  oled.drawString(0,0, "voidloop");
  oled.display();
}
