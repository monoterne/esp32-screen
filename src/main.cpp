#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <time.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

struct DashboardState {
    int minutes;
    int seconds;

    float temperature;
    String current_time;
};

enum CommandEvent {
    CMD_PAUSE,
    CMD_RESUME,
    CMD_RESTART
};

struct TimerCommand {
    CommandEvent type;
};

struct WeatherState {
    float temperature;
};

QueueHandle_t timer_queue;
QueueHandle_t command_queue;
QueueHandle_t weather_queue;

SemaphoreHandle_t state_mutex;
DashboardState display_state = {
    .minutes = 25,
    .seconds = 0,
    .temperature = 0,
    .current_time = "--:--"
};

const char* ssid = "";
const char* password = "";

void draw_screen(DashboardState state) {
    lcd.setCursor(0, 0);
    lcd.print("Timer ");
    lcd.print(state.current_time);
    lcd.print("        ");

    lcd.setCursor(0, 1);

    if (state.minutes < 10) {
        lcd.print("0");
    }

    lcd.print(state.minutes);
    lcd.print(":");

    if (state.seconds < 10) {
        lcd.print("0");
    }

    lcd.print(state.seconds);

    lcd.print(" ");
    lcd.print((int)state.temperature);
    lcd.print("C ");
}

void connect_wifi() {
    WiFi.begin(ssid, password);

    Serial.print("Connecting");

    while(WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }

    Serial.println();
    Serial.println("WiFi connected");
}

void update_time() {
    struct tm timeinfo;

    if (getLocalTime(&timeinfo)) {
        char buffer[6];
        strftime(buffer, sizeof(buffer), "%H:%M", &timeinfo);

        if (xSemaphoreTake(state_mutex, portMAX_DELAY)) {
            display_state.current_time = String(buffer);
            xSemaphoreGive(state_mutex);
        }
    }
}

void weather_task(void *parameter) {
    while (true) {
        if (WiFi.status() == WL_CONNECTED) {
            HTTPClient http;

            http.begin(
                "https://api.open-meteo.com/v1/forecast?latitude=49.83&longitude=18.28&current_weather=true"
            );

            int response = http.GET();

            Serial.print("HTTP response: ");
            Serial.println(response);

            if (response == 200) {
                String json = http.getString();

                JsonDocument doc;
                deserializeJson(doc, json);

                float temperature = doc["current_weather"]["temperature"];

                if (xSemaphoreTake(state_mutex, portMAX_DELAY)) {
                    display_state.temperature = temperature;
                    xSemaphoreGive(state_mutex);
                }

                Serial.println(temperature);
            }

            http.end();
        }

        vTaskDelay(10000 / portTICK_PERIOD_MS);
    }
}

void timer_task(void *parameter) {
    bool running = true;
    TimerCommand command;

    while (true) {
        if (xQueueReceive(command_queue, &command, 0)) {
            if (command.type == CMD_PAUSE) {
                running = false;
            } else if (command.type == CMD_RESUME) {
                running = true;
            } else if (command.type == CMD_RESTART) {
                if (xSemaphoreTake(state_mutex, portMAX_DELAY)) {
                    display_state.minutes = 25;
                    display_state.seconds = 0;
                    xSemaphoreGive(state_mutex);
                }
            }
        }

        if (running) {
            update_time();
            if (xSemaphoreTake(state_mutex, portMAX_DELAY)) {
                if (display_state.seconds == 0) {
                    if (display_state.minutes > 0) {
                        display_state.minutes--;
                        display_state.seconds = 59;
                    }
                } else {
                    display_state.seconds--;
                }

                xSemaphoreGive(state_mutex);
            }
        }

        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
}

void lcd_task(void *parameter) {
    DashboardState state;

    while (true) {
        if (xSemaphoreTake(state_mutex, portMAX_DELAY)) {
            state = display_state;
            xSemaphoreGive(state_mutex);
        }

        draw_screen(state);

        vTaskDelay(250 / portTICK_PERIOD_MS);
    }
}

void console_task(void *parameter) {
    while (true) {
        if (Serial.available()) {
            String command = Serial.readStringUntil('\n');
            command.trim();

            TimerCommand timer_command;

            if (command == "pause") {
                timer_command.type = CMD_PAUSE;
                xQueueOverwrite(command_queue, &timer_command);
                Serial.println("Timer paused");
            } else if (command == "resume") {
                timer_command.type = CMD_RESUME;
                xQueueOverwrite(command_queue, &timer_command);
                Serial.println("Timer resumed");
            } else if (command == "restart") {
                timer_command.type = CMD_RESTART;
                xQueueOverwrite(command_queue, &timer_command);
                Serial.println("Timer restarted");
            }
        }

        vTaskDelay(100 / portTICK_PERIOD_MS);
    }
}

void setup() {
    Serial.begin(115200);

    lcd.init();
    lcd.backlight();

    connect_wifi();
    configTime(3600, 3600, "pool.ntp.org", "time.nist.gov");

    timer_queue = xQueueCreate(1, sizeof(DashboardState));
    command_queue = xQueueCreate(1, sizeof(TimerCommand));
    weather_queue = xQueueCreate(1, sizeof(WeatherState));
    state_mutex = xSemaphoreCreateMutex();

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

    xTaskCreate(
        weather_task,
        "Weather Task",
        4096,
        NULL,
        1,
        NULL
    );
}

void loop() {
    vTaskDelay(portMAX_DELAY);
}