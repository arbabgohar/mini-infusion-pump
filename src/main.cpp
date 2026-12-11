#include <Arduino.h>
#include "pump_settings.h"
#include "pump_state_machine.h"

using pump::Event;
using pump::State;

static const uint8_t PIN_HEARTBEAT = 2;
// One LED per state, in the same order as the State enum:
// idle, programmed, infusing, paused, alarm, complete
static const uint8_t PIN_STATE_LED[pump::STATE_COUNT] = {4, 5, 6, 7, 15, 16};

static const uint32_t DEBOUNCE_MS = 30;
static const float PRESET_RATE_ML_H = 5.0f;
static const float PRESET_VOLUME_ML = 50.0f;

// One button per event. A button counts as pressed only after its reading
// has stayed the same for DEBOUNCE_MS (real buttons flicker when pressed).
struct ButtonInput {
    uint8_t pin;
    const char* name;
    Event event;
    bool lastReadingPressed;
    bool stablePressed;
    uint32_t lastChangeMs;
};

static ButtonInput buttons[] = {
    {8,  "Settings",  Event::SettingsValid,     false, false, 0},
    {9,  "Start",     Event::StartCommand,      false, false, 0},
    {10, "Pause",     Event::PauseCommand,      false, false, 0},
    {11, "Resume",    Event::ResumeCommand,     false, false, 0},
    {12, "Occlusion", Event::OcclusionDetected, false, false, 0},
    {13, "Done",      Event::VolumeReached,     false, false, 0},
    {14, "Clear",     Event::AlarmCleared,      false, false, 0},
    {17, "Ack",       Event::EndAcknowledged,   false, false, 0},
    {18, "BLE off",   Event::BleDisconnected,   false, false, 0},
};
static const size_t BUTTON_COUNT = sizeof(buttons) / sizeof(buttons[0]);

static pump::PumpStateMachine machine;
static float rate_ml_h = 0.0f;
static float volume_ml = 0.0f;
static String inputLine;
static uint32_t lastBeatMs = 0;
static bool beatOn = false;

static void showState() {
    size_t active = static_cast<size_t>(machine.state());
    for (size_t i = 0; i < pump::STATE_COUNT; ++i) {
        digitalWrite(PIN_STATE_LED[i], i == active ? HIGH : LOW);
    }
}

// Sends an event to the state machine and reports what happened
static bool fireEvent(Event event) {
    State before = machine.state();
    uint32_t now = millis();
    if (machine.handleEvent(event, now)) {
        Serial.printf("[%lu ms] %s -> %s (event: %s)\n", (unsigned long)now,
                      pump::stateName(before), pump::stateName(machine.state()),
                      pump::eventName(event));
        showState();
        return true;
    }
    Serial.printf("[%lu ms] IGNORED %s while %s\n", (unsigned long)now,
                  pump::eventName(event), pump::stateName(before));
    return false;
}

// REQ-001, REQ-002, REQ-005: settings must be valid before the pump is programmed
static void applySettings(float r, float v) {
    if (!pump::areSettingsValid(r, v)) {
        Serial.printf("[REJECTED] rate %.2f mL/h, volume %.2f mL (allowed: rate 0.1-10.0, volume 0.1-100)\n", r, v);
        return;
    }
    if (fireEvent(Event::SettingsValid)) {
        rate_ml_h = r;
        volume_ml = v;
        Serial.printf("[SETTINGS] accepted: rate %.2f mL/h, volume %.2f mL\n", r, v);
    }
}

static void printHelp() {
    Serial.println("Commands: set <rate mL/h> <volume mL> | start | pause | resume |");
    Serial.println("          occlusion | done | clear | ack | ble-off | status | log | help");
    Serial.println("Buttons: Settings (5 mL/h, 50 mL) | Start | Pause | Resume | Occlusion |");
    Serial.println("         Done | Clear | Ack | BLE off");
}

static void printStatus() {
    Serial.printf("[STATUS] state=%s rate=%.2f mL/h volume=%.2f mL log=%u dropped=%lu\n",
                  pump::stateName(machine.state()), rate_ml_h, volume_ml,
                  (unsigned)machine.logCount(), (unsigned long)machine.droppedLogEntries());
}

static void printLog() {
    Serial.printf("[LOG] %u entries\n", (unsigned)machine.logCount());
    for (size_t i = 0; i < machine.logCount(); ++i) {
        const pump::LogEntry& e = machine.logEntry(i);
        Serial.printf("  #%u t=%lu ms %s -> %s (%s)\n", (unsigned)i,
                      (unsigned long)e.timestamp_ms, pump::stateName(e.from),
                      pump::stateName(e.to), pump::eventName(e.event));
    }
}

static void handleCommand(String line) {
    line.trim();
    line.toLowerCase();
    if (line.length() == 0) return;

    if (line.startsWith("set")) {
        float r = 0.0f;
        float v = 0.0f;
        if (sscanf(line.c_str(), "set %f %f", &r, &v) != 2) {
            Serial.println("[CMD] usage: set <rate mL/h> <volume mL>");
            return;
        }
        applySettings(r, v);
    } else if (line == "start") {
        fireEvent(Event::StartCommand);
    } else if (line == "pause") {
        fireEvent(Event::PauseCommand);
    } else if (line == "resume") {
        fireEvent(Event::ResumeCommand);
    } else if (line == "occlusion") {
        fireEvent(Event::OcclusionDetected);
    } else if (line == "done") {
        fireEvent(Event::VolumeReached);
    } else if (line == "clear") {
        fireEvent(Event::AlarmCleared);
    } else if (line == "ack") {
        fireEvent(Event::EndAcknowledged);
    } else if (line == "ble-off") {
        fireEvent(Event::BleDisconnected);
    } else if (line == "status") {
        printStatus();
    } else if (line == "log") {
        printLog();
    } else if (line == "help") {
        printHelp();
    } else {
        Serial.println("[CMD] unknown command, type help");
    }
}

static void pollButtons(uint32_t now) {
    for (size_t i = 0; i < BUTTON_COUNT; ++i) {
        ButtonInput& b = buttons[i];
        bool pressed = (digitalRead(b.pin) == LOW);  // pressed pulls the pin to ground
        if (pressed != b.lastReadingPressed) {
            b.lastReadingPressed = pressed;
            b.lastChangeMs = now;
        }
        if ((now - b.lastChangeMs) >= DEBOUNCE_MS && pressed != b.stablePressed) {
            b.stablePressed = pressed;
            if (pressed) {
                Serial.printf("[BUTTON] %s\n", b.name);
                if (b.event == Event::SettingsValid) {
                    applySettings(PRESET_RATE_ML_H, PRESET_VOLUME_ML);
                } else {
                    fireEvent(b.event);
                }
            }
        }
    }
}

void setup() {
    Serial.begin(115200);
    pinMode(PIN_HEARTBEAT, OUTPUT);
    for (size_t i = 0; i < pump::STATE_COUNT; ++i) {
        pinMode(PIN_STATE_LED[i], OUTPUT);
    }
    for (size_t i = 0; i < BUTTON_COUNT; ++i) {
        pinMode(buttons[i].pin, INPUT_PULLUP);
    }
    showState();
    Serial.println("[BOOT] Mini Infusion Pump Simulator - Firmware v0.1");
    Serial.printf("[INFO] State: %s | type help for commands\n", pump::stateName(machine.state()));
}

void loop() {
    while (Serial.available()) {
        char c = (char)Serial.read();
        if (c == '\n' || c == '\r') {
            handleCommand(inputLine);
            inputLine = "";
        } else if (inputLine.length() < 64) {
            inputLine += c;
        }
    }

    uint32_t now = millis();
    pollButtons(now);

    if (now - lastBeatMs >= 500) {
        lastBeatMs = now;
        beatOn = !beatOn;
        digitalWrite(PIN_HEARTBEAT, beatOn ? HIGH : LOW);
    }
}
