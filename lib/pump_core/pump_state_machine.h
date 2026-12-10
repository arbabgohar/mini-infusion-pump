#pragma once

#include <stddef.h>
#include <stdint.h>

namespace pump {


enum class State : uint8_t { Idle, Programmed, Infusing, Paused, Alarm, Complete };


enum class Event : uint8_t {
    SettingsValid,
    StartCommand,
    PauseCommand,
    ResumeCommand,
    OcclusionDetected,
    VolumeReached,
    AlarmCleared,
    EndAcknowledged,
    BleDisconnected
};

constexpr size_t STATE_COUNT = 6;
constexpr size_t EVENT_COUNT = 9;
constexpr size_t LOG_CAPACITY = 32;

const char* stateName(State s);
const char* eventName(Event e);

// REQ-009: one record per state change
struct LogEntry {
    uint32_t timestamp_ms;
    State from;
    State to;
    Event event;
};

class PumpStateMachine {
public:
    PumpStateMachine();

    State state() const { return state_; }


    bool handleEvent(Event event, uint32_t now_ms);

    size_t logCount() const { return logCount_; }
    // How many log entries were lost because the log was full
    uint32_t droppedLogEntries() const { return dropped_; }
    // index must be less than logCount()
    const LogEntry& logEntry(size_t index) const { return log_[index]; }

private:
    static bool nextState(State from, Event event, State& to);

    State state_;
    LogEntry log_[LOG_CAPACITY];
    size_t logCount_;
    uint32_t dropped_;
};

}  // namespace pump
