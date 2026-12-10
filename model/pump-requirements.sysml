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
	}
}