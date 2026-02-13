#define ENC_SW 6

void setup() {
  Serial.begin(115200);
  delay(2000);
  pinMode(ENC_SW, INPUT_PULLUP);
  Serial.println("Button test — press the encoder button");
  Serial.println("GP6 state printed every 200ms (1=open, 0=pressed)");
}

void loop() {
  Serial.printf("GP6 = %d\n", digitalRead(ENC_SW));
  delay(200);
}
