package Package1 {
	view view1 : StandardViewDefinitions::GeneralView {
		expose pumpSpecification;
	}
	requirement pumpSpecification {
		requirement REQ_001_flowRate {
			doc /* Flow rate shall be settable from 0.1 to 10.0 mL/h. Out-of-range values shall be rejected. */
		}
		requirement REQ_002_vtbi {
			doc /* Volume to be infused shall be settable from 0.1 to 100 mL. */
		}
		requirement REQ_003_accuracy {
			doc /* Delivered volume shall be within +/-5% of programmed volume. */
		}
		requirement REQ_004_occlusion {
			doc /* An occlusion shall stop the motor within 1 s and raise a high-priority alarm. */
		}
		requirement REQ_005_validStart {
			doc /* The pump shall not start unless rate and volume are valid. */
		}
		requirement REQ_006_endOfInfusion {
			doc /* On completion the pump shall stop and raise an end-of-infusion alarm. */
		}
		requirement REQ_007_noAutoResume {
			doc /* After a power cycle the pump shall not resume infusing automatically. */
		}
		requirement REQ_008_bleDisconnect {
			doc /* A BLE disconnect shall not interrupt delivery. */
		}
		requirement REQ_009_eventLog {
			doc /* State changes and alarms shall be logged with timestamps. */
		}
		requirement REQ_010_alarmRecovery {
			doc /* After an alarm is cleared the pump shall enter the paused state and shall not resume infusing until a deliberate resume command is given. */
		}
		requirement REQ_011_invalidCommandIgnored {
			doc /* A command or event that is not a valid transition from the current state shall be ignored and shall not change the pump state or the event log. */
		}
	}
	part def InfusionPump {
		part controller;
		part stepperMotor;
		part occlusionSensor;
		part buzzer;
		part statusLed;
		part startPauseButton;
		part silenceButton;
		part bleInterface;
	}
	item def SettingsValid;
	item def StartCommand;
	item def PauseCommand;
	item def ResumeCommand;
	item def OcclusionDetected;
	item def VolumeReached;
	item def AlarmCleared;
	item def EndAcknowledged;
	state def PumpStates {
		entry ;
		transition then idle;
		state idle;
		state programmed;
		state infusing;
		state paused;
		state alarm;
		state complete;
		transition idle_to_programmed first idle accept SettingsValid then programmed;
		transition programmed_to_infusing first programmed accept StartCommand then infusing;
		transition infusing_to_paused first infusing accept PauseCommand then paused;
		transition paused_to_infusing first paused accept ResumeCommand then infusing;
		transition infusing_to_alarm first infusing accept OcclusionDetected then alarm;
		transition infusing_to_complete first infusing accept VolumeReached then complete;
		transition alarm_to_paused first alarm accept AlarmCleared then paused;
		transition complete_to_idle first complete accept EndAcknowledged then idle;
		view 'diagram view' : StandardViewDefinitions::StateTransitionView {
			expose Package1::PumpStates;
			expose paused_to_infusing;
			expose InfusionPump;
			expose InfusionPump::controller;
		}
	}
	item def BleDisconnected {
		doc /* Intentionally has no transition: a BLE disconnect must not change the pump state (REQ_008). */
	}
}