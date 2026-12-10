#include <Arduino.h>

static const int HEARTBEAT_LED_PIN = 2;
static const unsigned long BLINK_INTERVAL_MS = 500;

static bool led_state = false;
static unsigned long last_toggle_ms = 0;

void setup() {
    Serial.begin(115200);
    pinMode(HEARTBEAT_LED_PIN, OUTPUT);
    digitalWrite(HEARTBEAT_LED_PIN, LOW);

    Serial.println("[BOOT] Mini Infusion Pump Simulator - Firmware v0.1");
    Serial.println("[INFO] State: IDLE | Heartbeat LED initialized on GPIO 2");
}

void loop() {
    unsigned long now_ms = millis();
    if (now_ms - last_toggle_ms >= BLINK_INTERVAL_MS) {
        last_toggle_ms = now_ms;
        led_state = !led_state;
        digitalWrite(HEARTBEAT_LED_PIN, led_state ? HIGH : LOW);

        Serial.print("[");
        Serial.print(now_ms);
        Serial.print(" ms] Heartbeat LED: ");
        Serial.println(led_state ? "ON" : "OFF");
    }
}
