![CI](https://github.com/arbabgohar/mini-infusion-pump/actions/workflows/ci.yml/badge.svg)
# Purpose 
I am currently working with the MediCoat stent coating machine, which integrates a Harvard syringe pump and an ultrasonic spray system. The MediCoat software communicates with the pump by sending control signals to pump fluid delivery. This led me to create a automated fluid delivery systems and inspired me to develop a miniature infusion pump prototype as an independent project, exploring software-controlled dosing, flow rate regulation, and hardware software integration.

# Mini Infusion Pump Simulator
A infusion pump simulator on an ESP32-S3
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


## Software-in-the-loop Demonstration of pump state
The pump state machine from the SysML v2 model running on a simulated ESP32-S3 in Wokwi: each command moves the pump through idle, programmed, infusing, paused, alarm, and complete (one LED per state), while commands that aren't allowed in the current state are ignored and logged.
<img width="496" height="448" alt="Demo-ezgif com-optimize" src="https://github.com/user-attachments/assets/ae563cf7-8894-4c98-af90-e5aef27cccbe" />


