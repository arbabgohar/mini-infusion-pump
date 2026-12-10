# Mini Infusion Pump Simulator
A infusion pump simulator on an ESP32-S3

## Simulation Demo (Software in the loop)
The pump state machine from the SysML v2 model running on a simulated ESP32-S3 in Wokwi: each command moves the pump through idle, programmed, infusing, paused, alarm, and complete (one LED per state), while commands that aren't allowed in the current state are ignored and logged.


https://github.com/user-attachments/assets/d6db828c-8dbd-474e-b617-8d5e33035521



## State Machine

Modeled in SysML v2 (see `model/pump-model.sysml`). The pump always starts in `idle`, so it never resumes infusing on its own after a power cycle. A BLE disconnect has no transition, so it cannot interrupt delivery.

```mermaid
stateDiagram-v2
    direction LR
    [*] --> idle
    idle --> programmed: SettingsValid
    programmed --> infusing: StartCommand
    infusing --> paused: PauseCommand
    paused --> infusing: ResumeCommand
    infusing --> alarm: OcclusionDetected
    infusing --> complete: VolumeReached
    alarm --> paused: AlarmCleared
    complete --> idle: EndAcknowledged
```
