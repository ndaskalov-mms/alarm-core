#pragma once

#include "../alarm-core.h"

class AlarmAdapterZoneState {
public:
	enum class Observation {
		Open,
		Closed,
		TamperOn,
		TamperOff,
		AntiMaskOn,
		AntiMaskOff,
		DerivedClose
	};

	enum class Result {
		CommandDispatched,
		IgnoredDerivedClose,
		InvalidZone,
		AlreadyInitialized,
		NotInitialized,
		InvalidObservation
	};

	enum class Availability { Unknown, Current, Stale };

	struct Status {
		Availability availability;
		bool contactKnown;
		bool contactOpen;
		bool tamper;
		bool antiMask;
		bool awaitingFreshContact;
		// Adapter's desired state; modifyZn is void and cannot confirm acceptance.
		byte desiredConditions;
	};

	explicit AlarmAdapterZoneState(Alarm& alarm) : alarm_(alarm) {
		for (int i = 0; i < MAX_ALARM_ZONES; ++i) zones_[i] = ZoneState();
	}

	// Initializes adapter state and sends exclusive AMASK through modifyZn.
	// CommandDispatched means the void core API was called, not acknowledged.
	Result initializeZone(int zone) {
		if (!validIndex(zone)) return error(zone, Result::InvalidZone, "invalid zone index");
		ZoneState& state = zones_[zone];
		if (state.initialized) return error(zone, Result::AlreadyInitialized, "already initialized");
		state = ZoneState();
		state.initialized = true;
		state.desiredConditions = ZONE_AMASK;
		dispatch(zone, ZONE_AMASK_ON_CMD);
		return Result::CommandDispatched;
	}

	// Stale status is deliberately exclusive AMASK. No reconnect or timer
	// callback restores the previous contact state; a fresh report must do so.
	Result markStale(int zone) {
		if (!validIndex(zone)) return error(zone, Result::InvalidZone, "invalid zone index");
		if (!zones_[zone].initialized) return error(zone, Result::NotInitialized, "zone is not initialized");
		ZoneState& state = zones_[zone];
		state.availability = Availability::Stale;
		state.desiredConditions = ZONE_AMASK;
		dispatch(zone, ZONE_AMASK_ON_CMD);
		return Result::CommandDispatched;
	}

	Result observe(int zone, Observation observation) {
		if (!validIndex(zone)) return error(zone, Result::InvalidZone, "invalid zone index");
		if (!zones_[zone].initialized) return error(zone, Result::NotInitialized, "zone is not initialized");
		ZoneState* state = &zones_[zone];
		if (observation == Observation::DerivedClose) {
			if (state->availability != Availability::Current) return Result::IgnoredDerivedClose;
			state->contactKnown = true;
			state->contactOpen = false;
			state->desiredConditions = effectiveConditions(*state);
			dispatch(zone, commandFor(state->desiredConditions));
			return Result::CommandDispatched;
		}

		switch (observation) {
		case Observation::Open:
			state->contactKnown = true;
			state->contactOpen = true;
			state->availability = Availability::Current;
			state->awaitingFreshContact = false;
			break;
		case Observation::Closed:
			state->contactKnown = true;
			state->contactOpen = false;
			state->availability = Availability::Current;
			state->awaitingFreshContact = false;
			break;
		case Observation::TamperOn:
			state->tamper = true;
			state->availability = Availability::Current;
			state->awaitingFreshContact = false;
			break;
		case Observation::TamperOff:
			state->tamper = false;
			state->awaitingFreshContact = true;
			break;
		case Observation::AntiMaskOn:
			state->antiMask = true;
			state->availability = Availability::Current;
			break;
		case Observation::AntiMaskOff:
			state->antiMask = false;
			state->awaitingFreshContact = true;
			break;
		default:
			return error(zone, Result::InvalidObservation, "invalid observation");
		}

		state->desiredConditions = effectiveConditions(*state);
		dispatch(zone, commandFor(state->desiredConditions));
		return Result::CommandDispatched;
	}

	bool getStatus(int zone, Status& status) const {
		if (!validIndex(zone)) {
			logError(zone, "invalid zone index");
			return false;
		}
		const ZoneState& state = zones_[zone];
		if (!state.initialized) {
			logError(zone, "zone is not initialized");
			return false;
		}
		status.availability = state.availability;
		status.contactKnown = state.contactKnown;
		status.contactOpen = state.contactOpen;
		status.tamper = state.tamper;
		status.antiMask = state.antiMask;
		status.awaitingFreshContact = state.awaitingFreshContact;
		status.desiredConditions = state.desiredConditions;
		return true;
	}

	void logAdapterError(uint32_t zone, const char* reason) const {
		alarm_.ErrWrite(LOG_ERR_WARNING, "Hardware adapter zone %lu: %s\n", static_cast<unsigned long>(zone), reason);
	}

private:
	struct ZoneState {
		bool initialized;
		Availability availability;
		bool contactKnown;
		bool contactOpen;
		bool tamper;
		bool antiMask;
		bool awaitingFreshContact;
		byte desiredConditions;

		ZoneState() : initialized(false), availability(Availability::Unknown), contactKnown(false),
			contactOpen(false), tamper(false), antiMask(false), awaitingFreshContact(false),
			desiredConditions(ZONE_AMASK) {}
	};

	bool validIndex(int zone) const {
		byte state;
		return alarm_.getZoneState(zone, state);
	}

	Result error(int zone, Result result, const char* reason) {
		logError(zone, reason);
		return result;
	}

	void logError(int zone, const char* reason) const {
		alarm_.ErrWrite(LOG_ERR_WARNING, "Hardware zone %d: %s\n", zone, reason);
	}

	static byte effectiveConditions(const ZoneState& state) {
		if (state.availability != Availability::Current) return ZONE_AMASK;
		if (state.antiMask) return ZONE_AMASK;
		if (state.tamper) return ZONE_TAMPER;
		if (state.awaitingFreshContact || !state.contactKnown) return ZONE_AMASK;
		return state.contactOpen ? ZONE_OPEN : ZONE_CLOSE;
	}

	static int commandFor(byte conditions) {
		if (conditions == ZONE_OPEN) return ZONE_OPEN_CMD;
		if (conditions == ZONE_TAMPER) return ZONE_TAMPER_ON_CMD;
		if (conditions == ZONE_CLOSE) return ZONE_CLOSE_CMD;
		return ZONE_AMASK_ON_CMD;
	}

	void dispatch(int zone, int command) {
		int zoneIndex = zone;
		alarm_.modifyZn(&zoneIndex, &command, 0);
	}

	Alarm& alarm_;
	ZoneState zones_[MAX_ALARM_ZONES];
};
