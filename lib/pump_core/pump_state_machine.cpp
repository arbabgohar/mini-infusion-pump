#include "pump_state_machine.h"

namespace pump {

const char* stateName(State s) {
    switch (s) {
        case State::Idle:       return "idle";
        case State::Programmed: return "programmed";
        case State::Infusing:   return "infusing";
        case State::Paused:     return "paused";
        case State::Alarm:      return "alarm";
        case State::Complete:   return "complete";
    }
    return "unknown";
}

const char* eventName(Event e) {
    switch (e) {
        case Event::SettingsValid:     return "SettingsValid";
        case Event::StartCommand:      return "StartCommand";
        case Event::PauseCommand:      return "PauseCommand";
        case Event::ResumeCommand:     return "ResumeCommand";
        case Event::OcclusionDetected: return "OcclusionDetected";
        case Event::VolumeReached:     return "VolumeReached";
        case Event::AlarmCleared:      return "AlarmCleared";
        case Event::EndAcknowledged:   return "EndAcknowledged";
        case Event::BleDisconnected:   return "BleDisconnected";
    }
    return "unknown";
}

// REQ-007: a new machine always starts in idle, so a power cycle never resumes infusing
PumpStateMachine::PumpStateMachine()
    : state_(State::Idle), log_{}, logCount_(0), dropped_(0) {}

// The transition table. Only these eight transitions exist (see SysML model).
bool PumpStateMachine::nextState(State from, Event event, State& to) {
    switch (from) {
        case State::Idle:
            if (event == Event::SettingsValid) { to = State::Programmed; return true; }
            break;
        case State::Programmed:
            if (event == Event::StartCommand) { to = State::Infusing; return true; }
            break;
        case State::Infusing:
            if (event == Event::PauseCommand)      { to = State::Paused;   return true; }
            if (event == Event::OcclusionDetected) { to = State::Alarm;    return true; }
            if (event == Event::VolumeReached)     { to = State::Complete; return true; }
            break;
        case State::Paused:
            if (event == Event::ResumeCommand) { to = State::Infusing; return true; }
            break;
        case State::Alarm:
            if (event == Event::AlarmCleared) { to = State::Paused; return true; }
            break;
        case State::Complete:
            if (event == Event::EndAcknowledged) { to = State::Idle; return true; }
            break;
    }
    return false;
}

bool PumpStateMachine::handleEvent(Event event, uint32_t now_ms) {
    State to = state_;
    if (!nextState(state_, event, to)) {
        return false;  // not a legal transition: ignore it
    }
    // REQ-009: log every state change with a timestamp
    if (logCount_ < LOG_CAPACITY) {
        log_[logCount_] = LogEntry{now_ms, state_, to, event};
        ++logCount_;
    } else {
        ++dropped_;  
    }
    state_ = to;
    return true;
}

}  // namespace pump
