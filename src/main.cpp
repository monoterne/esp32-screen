#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

struct TimerState {
    int minutes;
    int seconds;
};

struct TimerCommand {
    bool running;
};

QueueHandle_t timer_queue;
QueueHandle_t command_queue;

void draw_screen(TimerState timer) {
    lcd.setCursor(0, 0);
    lcd.print("Timer           ");

    lcd.setCursor(0, 1);

    if (timer.minutes < 10) {
        lcd.print("0");
    }

    lcd.print(timer.minutes);
    lcd.print(":");

    if (timer.seconds < 10) {
        lcd.print("0");
    }

    lcd.print(timer.seconds);
    lcd.print("        ");
}

void timer_task(void *parameter) {
    TimerState state = {
        .minutes = 25,
        .seconds = 0
    };

    bool running = true;
    TimerCommand command;

    while (true) {
        if (xQueueReceive(command_queue, &command, 0)) {
            running = command.running;
        }

        if (running) {
            if (state.seconds == 0) {
                if (state.minutes > 0) {
                    state.minutes--;
                    state.seconds = 59;
                }
            } else {
                state.seconds--;
            }

            xQueueOverwrite(timer_queue, &state);
        }

        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
}

void lcd_task(void *parameter) {
    TimerState state;

    while (true) {
        if (xQueueReceive(timer_queue, &state, portMAX_DELAY)) {
            draw_screen(state);
        }
    }
}

void console_task(void *parameter) {
    while (true) {
        if (Serial.available()) {
            String command = Serial.readStringUntil('\n');
            command.trim();

            TimerCommand timer_command;

            if (command == "pause") {
                timer_command.running = false;
                xQueueOverwrite(command_queue, &timer_command);
                Serial.println("Timer paused");
            }
            else if (command == "resume") {
                timer_command.running = true;
                xQueueOverwrite(command_queue, &timer_command);
                Serial.println("Timer resumed");
            }
        }

        vTaskDelay(100 / portTICK_PERIOD_MS);
    }
}

void setup() {
    Serial.begin(115200);

    lcd.init();
    lcd.backlight();

    timer_queue = xQueueCreate(1, sizeof(TimerState));
    command_queue = xQueueCreate(1, sizeof(TimerCommand));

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

    xTaskCreate(
        console_task,
        "Console Task",
        2048,
        NULL,
        1,
        NULL
    );
}

void loop() {
    vTaskDelay(portMAX_DELAY);
}