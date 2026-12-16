#ifdef ZIGBEE_TEST_ADAPTER_FIRST
#include "../src/alarm-core-zigbee-adapter.h"
#include "../../esp-json-parser/include/json_parser-code.h"
#else
#include "../../esp-json-parser/include/json_parser-code.h"
#include "../src/alarm-core-zigbee-adapter.h"
#endif
#include <assert.h>
#include <string.h>
#include <stdio.h>

using namespace alarm_zigbee;
struct Events { int zones, batteries; uint32_t zone; bool open; BatteryKind kind; double value; };
static void zone(void* p, uint32_t z, bool open) {
	Events& e = *static_cast<Events*>(p); ++e.zones; e.zone = z; e.open = open;
}
static void battery(void* p, uint32_t z, BatteryKind kind, double value) {
	Events& e = *static_cast<Events*>(p); ++e.batteries; e.zone = z; e.kind = kind; e.value = value;
}
static Result send(Adapter<>& a, const char* s) { return a.process(s, strlen(s)); }
int main() {
	Mapping mappings[] = {{0x1234, 1, 7, ContactPolarity::OneIsOpen},
						  {0x1234, 2, 8, ContactPolarity::OneIsClosed},
						  {0x2222, 0, 9, ContactPolarity::OneIsOpen}};
	Events e = {}; Adapter<> a(mappings, 3, zone, battery, &e);
	assert(send(a, "{\"ZbReceived\":{\"0x1234\":{\"Device\":\"0x1234\",\"Contact\":1,\"Endpoint\":1,\"LinkQuality\":120}}}") == Result::Applied);
	assert(e.zones == 1 && e.batteries == 0 && e.zone == 7 && e.open);
	assert(send(a, "{\"ZbReceived\":{\"front\":{\"Device\":\"0x1234\",\"Endpoint\":2,\"Contact\":true}}}") == Result::Applied);
	assert(e.zones == 2 && e.zone == 8 && !e.open);
	assert(send(a, "{\"ZbReceived\":{\"0x1234\":{\"Endpoint\":1,\"BatteryPercentage\":85}}}") == Result::Applied);
	assert(e.zones == 2 && e.batteries == 1 && e.kind == BatteryKind::Percentage && e.value == 85);
	assert(send(a, "{\"ZbReceived\":{\"0x2222\":{\"BatteryVoltage\":3.1,\"Tamper\":1}}}") == Result::Applied);
	assert(e.zones == 2 && e.batteries == 2 && e.zone == 9 && e.kind == BatteryKind::Voltage && e.value > 3.09 && e.value < 3.11);
	assert(send(a, "{\"ZbReceived\":{\"0x1234\":{\"Endpoint\":1,\"Tamper\":true,\"foo\":{\"Contact\":1}}}}") == Result::NoRecognizedState);
	assert(send(a, "{\"ZbState\":{\"Contact\":1}}") == Result::NoRecognizedState);
	assert(send(a, "{\"ZbReceived\":{\"0x1234\":{\"Contact\":1}}}") == Result::Unmapped);
	assert(send(a, "{\"ZbReceived\":{\"0x1234\":{\"Endpoint\":1,\"Contact\":\"1\"}}}") == Result::InvalidPayload);
	assert(send(a, "{\"ZbReceived\":{\"0x1234\":{\"Endpoint\":1,\"Contact\":2}}}") == Result::InvalidPayload);
	assert(send(a, "{\"ZbReceived\":{\"0x1234\":{\"Endpoint\":1,\"BatteryPercentage\":101}}}") == Result::InvalidPayload);
	assert(send(a, "{\"ZbReceived\":{\"0x1234\":{\"Endpoint\":\"1\",\"Contact\":1}}}") == Result::InvalidPayload);
	assert(send(a, "{\"ZbReceived\":{\"0x1234\":{\"Device\":\"0x4321\",\"Endpoint\":1,\"Contact\":1}}}") == Result::InvalidPayload);
	assert(send(a, "{\"ZbReceived\":{\"0x1234\":{\"Endpoint\":1,\"Contact\":0},\"0x2222\":{\"Contact\":null}}}") == Result::InvalidPayload);
	assert(e.zones == 2 && e.batteries == 2);
	assert(send(a, "{\"ZbReceived\":{\"0x1234\":{\"Endpoint\":1 \"Contact\":1}}}") == Result::InvalidPayload);
	assert(send(a, "{\"ZbReceived\":{}}{}") == Result::InvalidPayload);
	assert(send(a, "{\"ZbReceived\":{\"0x1234\":{\"Endpoint\":1,\"Contact\":0,\"Contact\":1}}}") == Result::InvalidPayload);
	assert(send(a, "{\"ZbReceived\":{\"0x1234\":{\"Endpoint\":1,\"\\u0043ontact\":false,\"extra\":1e9999}}}") == Result::Applied);
	assert(e.zones == 3 && !e.open);
	assert(send(a, "{\"ZbReceived\":{\"0x1234\":{\"Endpoint\":1,\"Contact\":0},\"0x9999\":{\"Contact\":1}}}") == Result::Unmapped);
	assert(e.zones == 3);
	assert(send(a, "{\"ZbReceived\":{\"0x1234\":{\"Endpoint\":1,\"Contact\":0,\"BatteryVoltage\":3,\"BatteryPercentage\":60}}}") == Result::Applied);
	assert(e.zones == 4 && !e.open && e.batteries == 4 && e.kind == BatteryKind::Voltage && e.value == 3);
	assert(send(a, "{\"ZbReceived\":{},\"bad\":\"a\nb\"}") == Result::InvalidPayload);
	Adapter<3> small(mappings, 3, zone, battery, &e);
	const char* msg = "{\"ZbReceived\":{\"0x1234\":{\"Endpoint\":1,\"Contact\":1}}}";
	assert(small.process(msg, strlen(msg)) == Result::TooManyTokens);
	Mapping duplicate[] = {{1,1,1,ContactPolarity::OneIsOpen},{1,1,2,ContactPolarity::OneIsClosed}};
	Adapter<> bad(duplicate, 2, zone, battery, &e);
	assert(send(bad, msg) == Result::InvalidConfiguration);
	puts("zigbee adapter tests passed");
}
