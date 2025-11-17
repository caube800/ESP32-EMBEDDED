#define LED 5
#define BUTTON 4
int buttonState;
void setup() {
  Serial.begin(9600);
  // put your setup code here, to run once:
  pinMode(LED,OUTPUT);
  pinMode(BUTTON,INPUT);
  digitalWrite(LED,LOW);
}

void loop() {
  // put your main code here, to run repeatedly:
  buttonState=digitalRead(BUTTON);
  Serial.println(buttonState);
  if(buttonState==HIGH)
  {
    digitalWrite(LED,HIGH);
   
  }
  else digitalWrite(LED,LOW);
}
