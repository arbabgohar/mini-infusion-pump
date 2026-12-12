#include <unity.h>
#include "pump_state_machine.h"

using pump::Event;
using pump::PumpStateMachine;
using pump::State;

void setUp(void) {}
void tearDown(void) {}

// Compares states by name so a failure prints 
#define ASSERT_STATE(expected, actual) \
    TEST_ASSERT_EQUAL_STRING(pump::stateName(expected), pump::stateName(actual))

// Drives a new machine into the target state using only legal events
static void moveTo(PumpStateMachine& sm, State target) {
    switch (target) {
        case State::Idle:
            break;
        case State::Programmed:
            sm.handleEvent(Event::SettingsValid, 0);
            break;
        case State::Infusing:
            sm.handleEvent(Event::SettingsValid, 0);
            sm.handleEvent(Event::StartCommand, 0);
            break;
        case State::Paused:
            sm.handleEvent(Event::SettingsValid, 0);
            sm.handleEvent(Event::StartCommand, 0);
            sm.handleEvent(Event::PauseCommand, 0);
            break;
        case State::Alarm:
            sm.handleEvent(Event::SettingsValid, 0);
            sm.handleEvent(Event::StartCommand, 0);
            sm.handleEvent(Event::OcclusionDetected, 0);
            break;
        case State::Complete:
            sm.handleEvent(Event::SettingsValid, 0);
            sm.handleEvent(Event::StartCommand, 0);
            sm.handleEvent(Event::VolumeReached, 0);
            break;
    }
    ASSERT_STATE(target, sm.state());
}

// The eight legal transitions, typed in independently from the SysML model
struct LegalTransition {
    State from;
    Event event;
    State to;
};

static const LegalTransition LEGAL[] = {
    {State::Idle, Event::SettingsValid, State::Programmed},
    {State::Programmed, Event::StartCommand, State::Infusing},
    {State::Infusing, Event::PauseCommand, State::Paused},
    {State::Paused, Event::ResumeCommand, State::Infusing},
    {State::Infusing, Event::OcclusionDetected, State::Alarm},
    {State::Infusing, Event::VolumeReached, State::Complete},
    {State::Alarm, Event::AlarmCleared, State::Paused},
    {State::Complete, Event::EndAcknowledged, State::Idle},
};
static const size_t LEGAL_COUNT = sizeof(LEGAL) / sizeof(LEGAL[0]);

static bool findLegal(State from, Event event, State& to) {
    for (size_t i = 0; i < LEGAL_COUNT; ++i) {
        if (LEGAL[i].from == from && LEGAL[i].event == event) {
            to = LEGAL[i].to;
            return true;
        }
    }
    return false;
}

static void expectTransition(State from, Event event, State to) {
    PumpStateMachine sm;
    moveTo(sm, from);
    TEST_ASSERT_TRUE(sm.handleEvent(event, 100));
    ASSERT_STATE(to, sm.state());
}

// ---- REQ-007: starts in idle, never resumes by itself ----
void test_REQ_007_starts_in_idle(void) {
    PumpStateMachine sm;
    ASSERT_STATE(State::Idle, sm.state());
}

void test_REQ_007_new_machine_after_infusing_starts_in_idle(void) {
    {
        PumpStateMachine before;
        moveTo(before, State::Infusing);
    }
    PumpStateMachine afterPowerCycle;  // simulated power cycle
    ASSERT_STATE(State::Idle, afterPowerCycle.state());
}

// ---- The eight legal transitions ----
void test_REQ_005_idle_settings_valid_goes_programmed(void) {
    expectTransition(State::Idle, Event::SettingsValid, State::Programmed);
}
void test_REQ_005_programmed_start_goes_infusing(void) {
    expectTransition(State::Programmed, Event::StartCommand, State::Infusing);
}
void test_MODEL_infusing_pause_goes_paused(void) {
    expectTransition(State::Infusing, Event::PauseCommand, State::Paused);
}
void test_MODEL_paused_resume_goes_infusing(void) {
    expectTransition(State::Paused, Event::ResumeCommand, State::Infusing);
}
void test_REQ_004_infusing_occlusion_goes_alarm(void) {
    expectTransition(State::Infusing, Event::OcclusionDetected, State::Alarm);
}
void test_REQ_006_infusing_volume_reached_goes_complete(void) {
    expectTransition(State::Infusing, Event::VolumeReached, State::Complete);
}
void test_MODEL_alarm_cleared_goes_paused(void) {
    expectTransition(State::Alarm, Event::AlarmCleared, State::Paused);
}
void test_REQ_006_complete_acknowledged_goes_idle(void) {
    expectTransition(State::Complete, Event::EndAcknowledged, State::Idle);
}

// ---- Illegal events must be ignored ----
void test_REQ_005_start_ignored_in_idle(void) {
    PumpStateMachine sm;
    TEST_ASSERT_FALSE(sm.handleEvent(Event::StartCommand, 10));
    ASSERT_STATE(State::Idle, sm.state());
}

// Every state with every event: 6 x 9 = 54 pairs, 8 legal, 46 must be ignored
void test_REQ_011_all_other_state_event_pairs_are_ignored(void) {
    int taken = 0;
    int ignored = 0;
    for (size_t s = 0; s < pump::STATE_COUNT; ++s) {
        for (size_t e = 0; e < pump::EVENT_COUNT; ++e) {
            State from = static_cast<State>(s);
            Event event = static_cast<Event>(e);
            PumpStateMachine sm;
            moveTo(sm, from);
            uint32_t logBefore = (uint32_t)sm.logCount();
            State expectedTo = State::Idle;
            if (findLegal(from, event, expectedTo)) {
                TEST_ASSERT_TRUE(sm.handleEvent(event, 1));
                ASSERT_STATE(expectedTo, sm.state());
                ++taken;
            } else {
                TEST_ASSERT_FALSE(sm.handleEvent(event, 1));
                ASSERT_STATE(from, sm.state());
                TEST_ASSERT_EQUAL_UINT32(logBefore, (uint32_t)sm.logCount());
                ++ignored;
            }
        }
    }
    TEST_ASSERT_EQUAL_INT(8, taken);
    TEST_ASSERT_EQUAL_INT(46, ignored);
}

// ---- REQ-008: a BLE disconnect must not change the pump state ----
void test_REQ_008_ble_disconnect_ignored_in_every_state(void) {
    for (size_t s = 0; s < pump::STATE_COUNT; ++s) {
        State st = static_cast<State>(s);
        PumpStateMachine sm;
        moveTo(sm, st);
        TEST_ASSERT_FALSE(sm.handleEvent(Event::BleDisconnected, 5));
        ASSERT_STATE(st, sm.state());
    }
}

// ---- Design decision with no numbered requirement yet ----
void test_REQ_010_alarm_requires_clear_then_deliberate_resume(void) {
    PumpStateMachine sm;
    moveTo(sm, State::Alarm);
    TEST_ASSERT_FALSE(sm.handleEvent(Event::ResumeCommand, 1));
    ASSERT_STATE(State::Alarm, sm.state());
    TEST_ASSERT_TRUE(sm.handleEvent(Event::AlarmCleared, 2));
    ASSERT_STATE(State::Paused, sm.state());
    TEST_ASSERT_TRUE(sm.handleEvent(Event::ResumeCommand, 3));
    ASSERT_STATE(State::Infusing, sm.state());
}

// ---- REQ-009: state changes are logged with timestamps ----
void test_REQ_009_transition_logged_with_timestamp(void) {
    PumpStateMachine sm;
    TEST_ASSERT_TRUE(sm.handleEvent(Event::SettingsValid, 1234));
    TEST_ASSERT_EQUAL_UINT32(1, (uint32_t)sm.logCount());
    const pump::LogEntry& entry = sm.logEntry(0);
    TEST_ASSERT_EQUAL_UINT32(1234, entry.timestamp_ms);
    ASSERT_STATE(State::Idle, entry.from);
    ASSERT_STATE(State::Programmed, entry.to);
    TEST_ASSERT_EQUAL_STRING("SettingsValid", pump::eventName(entry.event));
}

void test_REQ_009_ignored_event_is_not_logged(void) {
    PumpStateMachine sm;
    sm.handleEvent(Event::StartCommand, 10);
    TEST_ASSERT_EQUAL_UINT32(0, (uint32_t)sm.logCount());
}

void test_REQ_009_entering_alarm_is_logged(void) {
    PumpStateMachine sm;
    moveTo(sm, State::Infusing);
    uint32_t before = (uint32_t)sm.logCount();
    sm.handleEvent(Event::OcclusionDetected, 5000);
    TEST_ASSERT_EQUAL_UINT32(before + 1, (uint32_t)sm.logCount());
    const pump::LogEntry& entry = sm.logEntry(before);
    ASSERT_STATE(State::Alarm, entry.to);
    TEST_ASSERT_EQUAL_UINT32(5000, entry.timestamp_ms);
}

void test_REQ_009_full_log_counts_dropped_entries(void) {
    PumpStateMachine sm;
    moveTo(sm, State::Infusing);  // 2 log entries
    uint32_t total = 2;
    for (int i = 0; i < 40; ++i) {
        sm.handleEvent(Event::PauseCommand, (uint32_t)i);
        sm.handleEvent(Event::ResumeCommand, (uint32_t)i);
        total += 2;
    }
    TEST_ASSERT_EQUAL_UINT32(pump::LOG_CAPACITY, (uint32_t)sm.logCount());
    TEST_ASSERT_EQUAL_UINT32(total - pump::LOG_CAPACITY, sm.droppedLogEntries());
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_REQ_007_starts_in_idle);
    RUN_TEST(test_REQ_007_new_machine_after_infusing_starts_in_idle);
    RUN_TEST(test_REQ_005_idle_settings_valid_goes_programmed);
    RUN_TEST(test_REQ_005_programmed_start_goes_infusing);
    RUN_TEST(test_MODEL_infusing_pause_goes_paused);
    RUN_TEST(test_MODEL_paused_resume_goes_infusing);
    RUN_TEST(test_REQ_004_infusing_occlusion_goes_alarm);
    RUN_TEST(test_REQ_006_infusing_volume_reached_goes_complete);
    RUN_TEST(test_MODEL_alarm_cleared_goes_paused);
    RUN_TEST(test_REQ_006_complete_acknowledged_goes_idle);
    RUN_TEST(test_REQ_005_start_ignored_in_idle);
    RUN_TEST(test_REQ_011_all_other_state_event_pairs_are_ignored);
    RUN_TEST(test_REQ_008_ble_disconnect_ignored_in_every_state);
    RUN_TEST(test_REQ_010_alarm_requires_clear_then_deliberate_resume);
    RUN_TEST(test_REQ_009_transition_logged_with_timestamp);
    RUN_TEST(test_REQ_009_ignored_event_is_not_logged);
    RUN_TEST(test_REQ_009_entering_alarm_is_logged);
    RUN_TEST(test_REQ_009_full_log_counts_dropped_entries);
    return UNITY_END();
}
