#include <Wire.h>

void setup() {
  Serial.begin(115200);
  delay(2000);
  Wire.begin(1, 2);  // SDA=GP1, SCL=GP2
  Serial.println("\nI2C Scanner — scanning...");

  int found = 0;
  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    byte err = Wire.endTransmission();
    if (err == 0) {
      Serial.printf("  Device found at 0x%02X\n", addr);
      found++;
    }
  }
  if (found == 0)
    Serial.println("  No I2C devices found! Check wiring.");
  else
    Serial.printf("  %d device(s) found.\n", found);
}

void loop() {
  delay(5000);
  Serial.print(".");
}
