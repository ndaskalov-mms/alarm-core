// Standalone host test; compile as C++ with alarm-core/src on the include path.
#include "alarm-core-rf-adapter.h"
#include <stdio.h>
#include <stdlib.h>

#define CHECK(expr) do { if (!(expr)) { \
	fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #expr); exit(1); \
} } while (0)

using Adapter = AlarmRfAdapter;
using Result = Adapter::Result;
using Event = Adapter::Event;
using Sensor = Adapter::Sensor;

struct RecordedEvent { uint32_t zone; Event event; bool observed; };
struct Recorder { RecordedEvent events[64]; size_t count; };
static void record(void* context, uint32_t zone, Event event, bool observed) {
	Recorder* r = static_cast<Recorder*>(context);
	CHECK(r && r->count < 64);
	r->events[r->count++] = RecordedEvent{zone, event, observed};
}
static void expect(const Recorder& r, size_t index, uint32_t zone, Event event, bool observed) {
	CHECK(index < r.count);
	CHECK(r.events[index].zone == zone);
	CHECK(r.events[index].event == event);
	CHECK(r.events[index].observed == observed);
}

int main() {
	Recorder r = {};
	Adapter::Slot slots[3];
	Adapter a(slots, 3, record, &r);
	CHECK(a.tick(0) == Result::NotConfigured);
	CHECK(a.processRfCode("x", 0) == Result::NotConfigured);
	Adapter::SensorConfig sensorConfigs[] = {
		{1, Sensor::Contact, "00ABCD", "00ABCE", 0},
		{2, Sensor::Pir, "ABCD01", 0, 100},
		{3, Sensor::Pir, "ABCD02", 0, 30}
	};
	CHECK(a.configure(sensorConfigs, 3) == Result::Ok);
	CHECK(a.processRfCode(0, 0) == Result::InvalidArgument);
	CHECK(a.processRfCode("", 0) == Result::InvalidArgument);
	CHECK(a.processRfCode("00abcd", 0) == Result::NotFound);
	CHECK(a.processRfCode("ABCD", 0) == Result::NotFound);
	CHECK(a.processRfCode("00ABCD", 0) == Result::Ok);
	CHECK(a.processRfCode("00ABCD", 0) == Result::Ok);
	CHECK(a.processRfCode("00ABCE", 0) == Result::Ok);
	CHECK(r.count == 3);
	expect(r, 0, 1, Event::Open, true);
	expect(r, 1, 1, Event::Open, true);
	expect(r, 2, 1, Event::Close, true);

	CHECK(a.processRfCode("ABCD01", 1000) == Result::Ok);
	CHECK(a.processRfCode("ABCD01", 1050) == Result::Ok);
	CHECK(a.processRfCode("ABCD02", 1051) == Result::Ok);
	Adapter::SensorConfig replacement = {9, Sensor::Contact, "new-open", "new-close", 0};
	CHECK(a.configure(sensorConfigs, 3) == Result::ActiveTimer);
	CHECK(a.configure(&replacement, 1) == Result::ActiveTimer);
	CHECK(a.configure(0, 0) == Result::ActiveTimer);
	CHECK(a.processRfCode("new-open", 1052) == Result::NotFound);
	CHECK(a.tick(1080) == Result::Ok);
	CHECK(r.count == 6);
	CHECK(a.tick(1081) == Result::Ok);
	expect(r, 3, 2, Event::Open, true);
	expect(r, 4, 2, Event::Open, true);
	expect(r, 5, 3, Event::Open, true);
	expect(r, 6, 3, Event::Close, false);
	CHECK(a.configure(0, 0) == Result::ActiveTimer);
	CHECK(a.tick(1149) == Result::Ok);
	CHECK(r.count == 7);
	CHECK(a.tick(1150) == Result::Ok);
	expect(r, 7, 2, Event::Close, false);
	CHECK(a.tick(1151) == Result::Ok);
	CHECK(r.count == 8);

	CHECK(a.processRfCode("ABCD01", UINT32_MAX - 49) == Result::Ok);
	CHECK(a.tick(49) == Result::Ok);
	CHECK(r.count == 9);
	CHECK(a.tick(50) == Result::Ok);
	expect(r, 9, 2, Event::Close, false);
	CHECK(a.processRfCode("ABCD01", 100) == Result::Ok);
	CHECK(a.processRfCode("ABCD01", 200) == Result::Ok);
	expect(r, 10, 2, Event::Open, true);
	expect(r, 11, 2, Event::Close, false);
	expect(r, 12, 2, Event::Open, true);
	CHECK(a.processRfCode("unknown", 300) == Result::NotFound);
	expect(r, 13, 2, Event::Close, false);

	Adapter::SensorConfig bad = sensorConfigs[0];
	bad.openCode = 0;
	CHECK(a.configure(&bad, 1) == Result::InvalidConfig);
	bad = sensorConfigs[0]; bad.closeCode = "";
	CHECK(a.configure(&bad, 1) == Result::InvalidConfig);
	bad = sensorConfigs[0]; bad.closeCode = bad.openCode;
	CHECK(a.configure(&bad, 1) == Result::DuplicateCode);
	bad = sensorConfigs[0]; bad.holdMs = 1;
	CHECK(a.configure(&bad, 1) == Result::InvalidConfig);
	bad = sensorConfigs[1]; bad.holdMs = 0;
	CHECK(a.configure(&bad, 1) == Result::InvalidConfig);
	bad = sensorConfigs[1]; bad.closeCode = "other";
	CHECK(a.configure(&bad, 1) == Result::InvalidConfig);
	bad = sensorConfigs[0]; bad.sensor = static_cast<Sensor>(99);
	CHECK(a.configure(&bad, 1) == Result::InvalidConfig);
	Adapter::SensorConfig duplicate[] = {sensorConfigs[0], sensorConfigs[1]};
	duplicate[1].zoneId = 1;
	CHECK(a.configure(duplicate, 2) == Result::DuplicateZone);
	duplicate[1] = sensorConfigs[1]; duplicate[1].openCode = sensorConfigs[0].closeCode;
	CHECK(a.configure(duplicate, 2) == Result::DuplicateCode);
	CHECK(a.configure(sensorConfigs, 4) == Result::TooManySensorConfigs);
	CHECK(a.configure(0, 1) == Result::InvalidArgument);
	CHECK(a.processRfCode("ABCD01", 400) == Result::Ok);
	CHECK(a.configure(&bad, 1) == Result::ActiveTimer);
	CHECK(a.tick(500) == Result::Ok);
	expect(r, 15, 2, Event::Close, false);
	CHECK(a.configure(&bad, 1) == Result::InvalidConfig);

	Adapter noCallback(slots, 3, 0);
	CHECK(noCallback.configure(sensorConfigs, 3) == Result::InvalidCallback);
	Adapter noStorage(0, 1, record, &r);
	CHECK(noStorage.configure(0, 0) == Result::InvalidArgument);
	Adapter empty(0, 0, record, &r);
	CHECK(empty.configure(0, 0) == Result::Ok);
	CHECK(empty.processRfCode("anything", 0) == Result::NotFound);
	CHECK(a.processRfCode("ABCD01", 600) == Result::Ok);
	size_t before = r.count;
	CHECK(a.configure(0, 0) == Result::ActiveTimer);
	CHECK(a.tick(699) == Result::Ok);
	CHECK(r.count == before);
	CHECK(a.configure(0, 0) == Result::ActiveTimer);
	CHECK(a.tick(700) == Result::Ok);
	CHECK(r.count == before + 1);
	expect(r, before, 2, Event::Close, false);
	CHECK(a.configure(0, 0) == Result::Ok);
	CHECK(a.processRfCode("ABCD01", 701) == Result::NotFound);

	Adapter::SensorConfig longest = {4, Sensor::Pir, "long", 0, UINT32_MAX};
	CHECK(a.configure(&longest, 1) == Result::Ok);
	CHECK(a.processRfCode("long", 42) == Result::Ok);
	before = r.count;
	CHECK(a.tick(40) == Result::Ok);
	CHECK(r.count == before);
	CHECK(a.tick(41) == Result::Ok);
	CHECK(r.count == before + 1);
	expect(r, before, 4, Event::Close, false);
	puts("RF adapter tests passed");
	return 0;
}
