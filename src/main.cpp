#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

int minutes = 25;
int seconds = 0;
unsigned long previousMillis = 0;

void draw_screen() {
    lcd.setCursor(0, 0);
    lcd.print("Timer           ");

    lcd.setCursor(0, 1);

    if (minutes < 10) {
        lcd.print("0");
    }

    lcd.print(minutes);
    lcd.print(":");

    if (seconds < 10) {
        lcd.print("0");
    }

    lcd.print(seconds);
    lcd.print("        ");
}

void setup() {
    Serial.begin(115200);

    lcd.init();
    lcd.backlight();

    draw_screen();
}

void loop() {
    unsigned long currentMillis = millis();

    if (currentMillis - previousMillis >= 1000) {
        previousMillis = currentMillis;

        if (seconds == 0) {
            if (minutes > 0) {
                minutes--;
                seconds = 59;
            }
        } else {
            seconds--;
        }

        draw_screen();
    }
}