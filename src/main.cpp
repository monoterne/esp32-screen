#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

void setup() {
    Serial.begin(115200);

    lcd.init(); // lcd.begin(16, 2);
    lcd.backlight();

    lcd.setCursor(0, 0); // сolumn 0, row 0
    lcd.print("row 1");

    lcd.setCursor(0, 1);
    lcd.print("row 2");
}

void loop() {

}
