# Mini Infusion Pump Simulator
A infusion pump simulator on an ESP32-S3

## Simulation Demo (Software in the loop)
The pump state machine from the SysML v2 model running on a simulated ESP32-S3 in Wokwi: each command moves the pump through idle, programmed, infusing, paused, alarm, and complete (one LED per state), while commands that aren't allowed in the current state are ignored and logged.
<img width="640" height="404" alt="lowquality" src="https://github.com/user-attachments/assets/8054614d-2f29-4476-a5bc-64fc30a45344" />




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
