#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

int minutes = 0;
int seconds = 10;

SemaphoreHandle_t lcd_mutex;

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

void timer_task(void *parameter) {
    while (true) {
        if (seconds == 0) {
            if (minutes > 0) {
                minutes--;
                seconds = 59;
            }
        } else {
            seconds--;
        }

        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
}

void lcd_task(void *parameter) {
    while (true) {
        if (xSemaphoreTake(lcd_mutex, portMAX_DELAY)) {
            draw_screen();
            xSemaphoreGive(lcd_mutex);
        }

        vTaskDelay(250 / portTICK_PERIOD_MS);
    }
}

void setup() {
    Serial.begin(115200);

    lcd.init();
    lcd.backlight();

    lcd_mutex = xSemaphoreCreateMutex();

    xTaskCreate(
        timer_task,
        "Timer Task",
        2048,
        NULL,
        1,
        NULL
    );

    xTaskCreate(
        lcd_task,
        "LCD Task",
        2048,
        NULL,
        1,
        NULL
    );
}

void loop() {
    vTaskDelay(portMAX_DELAY);
}