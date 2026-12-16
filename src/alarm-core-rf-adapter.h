#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

// Standalone, allocation-free adapter for already-extracted Tasmota RF Data
// strings. No MQTT topic, JSON parser, or alarm-core dependency is assumed.
class AlarmRfAdapter {
public:
	enum class Sensor { Contact, Pir };
	enum class Event { Open, Close };
	enum class Result {
		Ok, NotConfigured, NotFound, InvalidArgument, InvalidCallback,
		InvalidConfig, DuplicateZone, DuplicateCode, TooManySensorConfigs, ActiveTimer
	};

	// Configuration for one zone: maps its sensor's RF codes to zone events.
	struct SensorConfig {
		uint32_t zoneId;       // Zone to notify when a code matches.
		Sensor sensor;         // Contact or PIR sensor.
		const char* openCode;  // Contact open or PIR motion code.
		const char* closeCode; // Contact close code; null for PIR.
		uint32_t holdMs;       // PIR motion hold time; zero for contact sensors.
	};

	// observed is false only for a timer-derived PIR Close.
	typedef void (*Callback)(void* context, uint32_t zoneId, Event event, bool observed);

	// Each slot stores one zone's sensor configuration and, for a PIR, its timer state.
	// Create an array of slots before constructing the adapter. Keep the array
	// alive and do not use or change it elsewhere while the adapter exists.
	// The adapter copies the sensor configuration, but not the text of its RF codes.
	// Keep those strings alive and unchanged until configure() successfully replaces
	// the sensor configurations, or until the adapter is destroyed.
	struct Slot {
		SensorConfig sensorConfig; // Configuration copied from the caller.
		uint32_t lastMotionMs;      // Time of the most recent PIR motion.
		bool active;               // True while the PIR hold timer is active.
	};

	// Create an adapter; configure() must be called before processing RF codes.
	// storage: Caller-owned array of slots, reserved for this adapter's lifetime.
	// capacity: Number of slots in storage, not its size in bytes.
	// callback: Receives the context, zone ID, event, and whether it was observed.
	// context: Optional caller-owned state passed to callback; defaults to null.
	//          If supplied, it must remain valid whenever callback is invoked.
	// Initially there are no sensor configurations and the adapter is not configured.
	AlarmRfAdapter(Slot* storage, size_t capacity, Callback callback, void* context = 0)
		: slots_(storage), capacity_(capacity), count_(0), callback_(callback),
		  context_(context), configured_(false) {}

	AlarmRfAdapter(const AlarmRfAdapter&) = delete;
	AlarmRfAdapter& operator=(const AlarmRfAdapter&) = delete;

	// Replace all sensor configurations with the supplied array; count may be zero.
	// Each zone ID and RF code must be unique across the sensor configurations.
	// A contact needs different open and close codes and holdMs set to zero.
	// A PIR needs an open (motion) code, a null closeCode and a nonzero holdMs.
	//
	// Reconfiguration returns ActiveTimer while any PIR timer is active, even
	// if its hold time has passed but tick() has not yet processed its expiry.
	// If configuration fails, existing sensor configurations and timers remain unchanged.
	Result configure(const SensorConfig* sensorConfigs, size_t count) {
		// Check that events can be reported and the supplied arrays are usable.
		if (!callback_) return Result::InvalidCallback;
		if ((capacity_ && !slots_) || (count && !sensorConfigs)) return Result::InvalidArgument;
		if (count > capacity_) return Result::TooManySensorConfigs;

		// Do not discard a PIR timer before tick() has reported its close event.
		for (size_t i = 0; i < count_; ++i) {
			if (slots_[i].active) return Result::ActiveTimer;
		}

		// Check every new sensor configuration before changing the current configuration.
		for (size_t i = 0; i < count; ++i) {
			Result result = validateSensorConfig(sensorConfigs[i]);
			if (result != Result::Ok) return result;
			result = checkForDuplicates(sensorConfigs[i], sensorConfigs, i);
			if (result != Result::Ok) return result;
		}

		// Install the sensor configurations and start with no active PIR timers.
		for (size_t i = 0; i < count; ++i) {
			slots_[i].sensorConfig = sensorConfigs[i];
			slots_[i].lastMotionMs = 0;
			slots_[i].active = false;
		}
		count_ = count;
		configured_ = true;
		return Result::Ok;
	}

	// Call with the NUL-terminated Data value, not the JSON payload. Codes are
	// compared byte-for-byte, including case and leading zeros. Every contact
	// frame produces an observed event. Every PIR frame produces an observed
	// Open and refreshes the hold, even when already active.
	// Due timers are processed before every valid code, including unknown codes.
	Result processRfCode(const char* code, uint32_t now) {
		if (!configured_) return Result::NotConfigured;
		if (!nonempty(code)) return Result::InvalidArgument;
		tick(now);
		for (size_t i = 0; i < count_; ++i) {
			if (handleCode(slots_[i], code, now)) return Result::Ok;
		}
		return Result::NotFound;
	}

	// now is a monotonic modulo-2^32 millisecond counter (e.g. millis()).
	// Call often enough to observe each expiry before one complete counter
	// cycle has elapsed since its last trigger; late calls close late. Clock
	// resets/backward jumps and gaps of a full cycle cannot be distinguished.
	// Calls and callbacks must be serialized; callbacks must not reenter this
	// adapter, modify its storage, or change its code strings.
	Result tick(uint32_t now) {
		if (!configured_) return Result::NotConfigured;
		for (size_t i = 0; i < count_; ++i) {
			Slot& slot = slots_[i];
			if (slot.active && static_cast<uint32_t>(now - slot.lastMotionMs) >= slot.sensorConfig.holdMs) {
				slot.active = false;
				callback_(context_, slot.sensorConfig.zoneId, Event::Close, false);
			}
		}
		return Result::Ok;
	}

private:
	static bool nonempty(const char* s) { return s && *s; }
	static bool same(const char* a, const char* b) { return a && b && strcmp(a, b) == 0; }

	static Result validateSensorConfig(const SensorConfig& sensorConfig) {
		if (!nonempty(sensorConfig.openCode)) return Result::InvalidConfig;
		if (sensorConfig.sensor == Sensor::Contact) {
			if (!nonempty(sensorConfig.closeCode) || sensorConfig.holdMs != 0) return Result::InvalidConfig;
			if (same(sensorConfig.openCode, sensorConfig.closeCode)) return Result::DuplicateCode;
		} else if (sensorConfig.sensor == Sensor::Pir) {
			if (sensorConfig.closeCode || sensorConfig.holdMs == 0) return Result::InvalidConfig;
		} else {
			return Result::InvalidConfig;
		}
		return Result::Ok;
	}

	static Result checkForDuplicates(const SensorConfig& sensorConfig, const SensorConfig* sensorConfigs, size_t count) {
		for (size_t i = 0; i < count; ++i) {
			const SensorConfig& previous = sensorConfigs[i];
			if (sensorConfig.zoneId == previous.zoneId) return Result::DuplicateZone;
			if (same(sensorConfig.openCode, previous.openCode) ||
				same(sensorConfig.openCode, previous.closeCode) ||
				same(sensorConfig.closeCode, previous.openCode) ||
				same(sensorConfig.closeCode, previous.closeCode)) return Result::DuplicateCode;
		}
		return Result::Ok;
	}

	bool handleCode(Slot& slot, const char* code, uint32_t now) {
		const SensorConfig& sensorConfig = slot.sensorConfig;
		if (same(code, sensorConfig.openCode)) {
			if (sensorConfig.sensor == Sensor::Pir) {
				slot.active = true;
				slot.lastMotionMs = now;
			}
			callback_(context_, sensorConfig.zoneId, Event::Open, true);
			return true;
		}
		if (same(code, sensorConfig.closeCode)) {
			callback_(context_, sensorConfig.zoneId, Event::Close, true);
			return true;
		}
		return false;
	}

	Slot* slots_;
	size_t capacity_;
	size_t count_;
	Callback callback_;
	void* context_;
	bool configured_;
};
