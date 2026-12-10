# Mini Infusion Pump Simulator
A infusion pump simulator on an ESP32-S3

## Simulation Demo (Software in the loop)
Firmware running on a virtual ESP32-S3 in Wokwi. The heartbeat LED blinks every 500 ms and the serial monitor logs each event.
<img width="1000" height="1000" alt="demo" src="https://github.com/user-attachments/assets/bcb583bd-382e-4664-9726-52a6b4c3dce5" />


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
