#pragma once

#include "alarm-core-adapter-zone-state.h"
#include "alarm-core-rf-adapter.h"

class AlarmHardwareSink {
public:
	explicit AlarmHardwareSink(Alarm& alarm) : zones_(alarm), failed_(false) {}

	AlarmAdapterZoneState::Result initializeZone(int zone) {
		return record(zones_.initializeZone(zone));
	}

	AlarmAdapterZoneState::Result markZoneStale(int zone) {
		return record(zones_.markStale(zone));
	}

	AlarmAdapterZoneState::Result observeTamper(int zone, bool active) {
		return observe(zone, active ? AlarmAdapterZoneState::Observation::TamperOn : AlarmAdapterZoneState::Observation::TamperOff);
	}

	AlarmAdapterZoneState::Result observeAntiMask(int zone, bool active) {
		return observe(zone, active ? AlarmAdapterZoneState::Observation::AntiMaskOn : AlarmAdapterZoneState::Observation::AntiMaskOff);
	}

	AlarmAdapterZoneState::Result observeZone(int zone, AlarmAdapterZoneState::Observation observation) {
		return record(zones_.observe(zone, observation));
	}

	bool getZoneStatus(int zone, AlarmAdapterZoneState::Status& status) const {
		return zones_.getStatus(zone, status);
	}

	static void onZigbeeContact(void* context, uint32_t zone, bool open) {
		if (!context) return;
		AlarmHardwareSink& sink = *static_cast<AlarmHardwareSink*>(context);
		sink.observe(zone, open ? AlarmAdapterZoneState::Observation::Open : AlarmAdapterZoneState::Observation::Closed);
	}

	static void onRfEvent(void* context, uint32_t zone, AlarmRfAdapter::Event event, bool observed) {
		if (!context) return;
		AlarmHardwareSink& sink = *static_cast<AlarmHardwareSink*>(context);
		if (event == AlarmRfAdapter::Event::Open && observed)
			sink.observe(zone, AlarmAdapterZoneState::Observation::Open);
		else if (event == AlarmRfAdapter::Event::Close)
			sink.observe(zone, observed ? AlarmAdapterZoneState::Observation::Closed : AlarmAdapterZoneState::Observation::DerivedClose);
		else {
			sink.failed_ = true;
			sink.zones_.logAdapterError(zone, "invalid RF hardware event");
		}
	}

	bool failed() const { return failed_; }
	void clearError() { failed_ = false; }

private:
	AlarmAdapterZoneState::Result observe(uint32_t zone, AlarmAdapterZoneState::Observation observation) {
		if (zone >= static_cast<uint32_t>(MAX_ALARM_ZONES)) {
			failed_ = true;
			zones_.logAdapterError(zone, "zone index is out of range");
			return AlarmAdapterZoneState::Result::InvalidZone;
		}
		return record(zones_.observe(static_cast<int>(zone), observation));
	}

	AlarmAdapterZoneState::Result record(AlarmAdapterZoneState::Result result) {
		if (result != AlarmAdapterZoneState::Result::CommandDispatched &&
			result != AlarmAdapterZoneState::Result::IgnoredDerivedClose)
			failed_ = true;
		return result;
	}

	AlarmAdapterZoneState zones_;
	bool failed_;
};
