#pragma once

#include <assert.h>
#include "../alarm-core.h"
#include "../src/alarm-core-hardware-sink.h"
#include "../src/alarm-core-zigbee-adapter.h"

// Run with assertions enabled: setup and update calls are deliberately checked.
inline void runHardwareZoneTests() {
	static Alarm alarm;
	ALARM_PARTITION_t partition = {};
	partition.valid = true;
	assert(alarm.addPartition(partition) == 0);

	ALARM_ZONE zone = {};
	zone.zoneType = INSTANT;
	zone.zonePartition = 0;
	zone.zoneAlarmType = STEADY_ALARM;
	zone.zoneAmaskOpts = LINE_ERR_OPT_TROUBLE_ONLY;
	zone.zoneTamperOpts = LINE_ERR_OPT_ALARM;
	zone.zoneBypassEn = true;
	assert(alarm.addZone(zone) == 0);
	assert(alarm.addZone(zone) == 1);
	assert(alarm.addZone(zone) == 2);

	AlarmHardwareSink sink(alarm);
	using ZoneResult = AlarmAdapterZoneState::Result;
	using ZoneStatus = AlarmAdapterZoneState::Status;
	using Availability = AlarmAdapterZoneState::Availability;
	ZoneStatus status = {};

	// Reject out-of-range and unconfigured zones; startup must set the core's
	// effective state to exclusive anti-mask before a sensor report arrives.
	assert(sink.initializeZone(-1) == ZoneResult::InvalidZone);
	assert(sink.initializeZone(3) == ZoneResult::InvalidZone);
	assert(sink.failed());
	sink.clearError();
	assert(sink.initializeZone(0) == ZoneResult::CommandDispatched);
	assert(sink.initializeZone(1) == ZoneResult::CommandDispatched);
	assert(sink.initializeZone(0) == ZoneResult::AlreadyInitialized);
	sink.clearError();
	assert(sink.getZoneStatus(0, status));
	assert(status.availability == Availability::Unknown);
	assert(status.desiredConditions == ZONE_AMASK);
	assert(!status.contactKnown);
	byte coreState = 0;
	assert(alarm.getZoneState(0, coreState) && coreState == ZONE_AMASK);

	// Stale status cannot be restored by a timer-derived close; while current,
	// a PIR timer can still close the contact without claiming a fresh report.
	assert(sink.observeZone(0, AlarmAdapterZoneState::Observation::Open) == ZoneResult::CommandDispatched);
	assert(sink.getZoneStatus(0, status));
	assert(status.availability == Availability::Current);
	assert(status.desiredConditions == ZONE_OPEN);
	assert(sink.markZoneStale(0) == ZoneResult::CommandDispatched);
	AlarmHardwareSink::onRfEvent(&sink, 0, AlarmRfAdapter::Event::Close, false);
	assert(sink.getZoneStatus(0, status));
	assert(status.availability == Availability::Stale);
	assert(status.desiredConditions == ZONE_AMASK);
	assert(status.contactOpen);
	assert(alarm.getZoneState(0, coreState) && coreState == ZONE_AMASK);

	// A fresh tamper report can recover stale status; clearing a fault does not
	// manufacture a new contact report. Recovery to contact waits for fresh I/O.
	assert(sink.observeTamper(0, true) == ZoneResult::CommandDispatched);
	assert(sink.getZoneStatus(0, status));
	assert(status.availability == Availability::Current);
	assert(status.tamper && status.desiredConditions == ZONE_TAMPER);
	assert(sink.observeTamper(0, false) == ZoneResult::CommandDispatched);
	assert(sink.getZoneStatus(0, status));
	assert(!status.tamper && status.awaitingFreshContact);
	assert(status.desiredConditions == ZONE_AMASK);
	assert(sink.observeZone(0, AlarmAdapterZoneState::Observation::Closed) == ZoneResult::CommandDispatched);
	assert(sink.getZoneStatus(0, status));
	assert(!status.awaitingFreshContact && status.desiredConditions == ZONE_CLOSE);

	// Physical anti-mask and tamper are tracked independently from contact.
	// Active anti-mask dominates the exclusive effective state; clear reports
	// continue to fail safe until another fresh contact arrives.
	assert(sink.observeAntiMask(0, true) == ZoneResult::CommandDispatched);
	assert(sink.observeTamper(0, true) == ZoneResult::CommandDispatched);
	assert(sink.getZoneStatus(0, status));
	assert(status.antiMask && status.tamper && status.desiredConditions == ZONE_AMASK);
	assert(sink.observeTamper(0, false) == ZoneResult::CommandDispatched);
	assert(sink.getZoneStatus(0, status));
	assert(status.antiMask && !status.tamper && status.desiredConditions == ZONE_AMASK);
	assert(sink.observeAntiMask(0, false) == ZoneResult::CommandDispatched);
	assert(sink.getZoneStatus(0, status));
	assert(!status.antiMask && status.awaitingFreshContact);
	assert(status.desiredConditions == ZONE_AMASK);
	assert(sink.observeZone(0, AlarmAdapterZoneState::Observation::Open) == ZoneResult::CommandDispatched);
	assert(sink.getZoneStatus(0, status));
	assert(status.contactOpen && !status.antiMask && !status.tamper);
	assert(status.desiredConditions == ZONE_OPEN);
	assert(alarm.getZoneState(0, coreState) && coreState == ZONE_OPEN);

	// A fresh physical anti-mask report also establishes sensor availability.
	assert(sink.markZoneStale(0) == ZoneResult::CommandDispatched);
	assert(sink.observeAntiMask(0, true) == ZoneResult::CommandDispatched);
	assert(sink.getZoneStatus(0, status));
	assert(status.availability == Availability::Current && status.antiMask);
	assert(alarm.getZoneState(0, coreState) && coreState == ZONE_AMASK);

	// RF PIR wiring: observed motion opens and refreshes the stale zone. A
	// timer close is ignored during staleness and applied once current again.
	AlarmRfAdapter::Slot slots[1] = {};
	AlarmRfAdapter rf(slots, 1, &AlarmHardwareSink::onRfEvent, &sink);
	const AlarmRfAdapter::SensorConfig rfSensorConfig = { 1, AlarmRfAdapter::Sensor::Pir, "MOTION", nullptr, 1000 };
	assert(rf.configure(&rfSensorConfig, 1) == AlarmRfAdapter::Result::Ok);
	assert(sink.markZoneStale(1) == ZoneResult::CommandDispatched);
	assert(rf.processRfCode("MOTION", 100) == AlarmRfAdapter::Result::Ok);
	assert(sink.getZoneStatus(1, status));
	assert(status.availability == Availability::Current && status.desiredConditions == ZONE_OPEN);
	assert(sink.markZoneStale(1) == ZoneResult::CommandDispatched);
	assert(rf.tick(1100) == AlarmRfAdapter::Result::Ok);
	assert(sink.getZoneStatus(1, status));
	assert(status.availability == Availability::Stale && status.desiredConditions == ZONE_AMASK);
	assert(rf.processRfCode("MOTION", 1200) == AlarmRfAdapter::Result::Ok);
	assert(rf.tick(2199) == AlarmRfAdapter::Result::Ok);
	assert(alarm.isZoneOpen(1));
	assert(rf.tick(2200) == AlarmRfAdapter::Result::Ok);
	assert(!alarm.isZoneOpen(1));

	// Zigbee partial reports use the same state manager: battery-only traffic
	// cannot restore stale status, but a fresh mapped contact report can.
	const alarm_zigbee::Mapping zigbeeMapping = { 0x4C84, 1, 1, alarm_zigbee::ContactPolarity::OneIsOpen };
	alarm_zigbee::Adapter<> zigbee(&zigbeeMapping, 1, &AlarmHardwareSink::onZigbeeContact, nullptr, &sink);
	assert(sink.markZoneStale(1) == ZoneResult::CommandDispatched);
	const char battery[] = "{\"ZbReceived\":{\"0x4C84\":{\"Device\":\"0x4C84\",\"BatteryPercentage\":100,\"Endpoint\":1}}}";
	assert(zigbee.process(battery, sizeof(battery) - 1) == alarm_zigbee::Result::Applied);
	assert(sink.getZoneStatus(1, status));
	assert(status.availability == Availability::Stale);
	const char contact[] = "{\"ZbReceived\":{\"0x4C84\":{\"Device\":\"0x4C84\",\"Contact\":1,\"Endpoint\":1}}}";
	assert(zigbee.process(contact, sizeof(contact) - 1) == alarm_zigbee::Result::Applied);
	assert(sink.getZoneStatus(1, status));
	assert(status.availability == Availability::Current && status.desiredConditions == ZONE_OPEN);
	assert(!sink.failed());

	// Wired zones are not initialized by the adapter sink and retain the normal
	// direct command path and close behavior.
	int wiredZone = 2;
	int command = ZONE_OPEN_CMD;
	alarm.modifyZn(&wiredZone, &command, nullptr);
	assert(alarm.isZoneOpen(wiredZone));
	command = ZONE_CLOSE_CMD;
	alarm.modifyZn(&wiredZone, &command, nullptr);
	assert(!alarm.isZoneOpen(wiredZone));
	command = ZONE_BYPASS_CMD;
	alarm.modifyZn(&wiredZone, &command, nullptr);
	assert(alarm.isZoneBypassed(wiredZone));
	command = ZONE_UNBYPASS_CMD;
	alarm.modifyZn(&wiredZone, &command, nullptr);
	assert(!alarm.isZoneBypassed(wiredZone));
	assert(!sink.getZoneStatus(wiredZone, status));
}
