#include <stdio.h>
#include <string.h>

typedef unsigned char byte;

#include "alarm-core-app.h"

int setup() {
    alarm_setup();
    return 0;
}

void alarm_loop() {
    my_alarm.alarm_loop();
    MQTT_SERVICE(g_mqttCtx, MQTT_RECONNECT_mS);
}

#ifndef ARDUINO
void runJsonMQTTTests(Alarm& alarm, const char* fileName, const char* outFileName = nullptr);

static bool checkZbtZone(const alarmJSON& json, int zone, const char* expectedState, const char* expectedError) {
    char status[256];
    if (!json.buildZoneStatusJson(zone, status, sizeof(status))) {
        printf("FAIL: cannot build status for zone %d\n", zone);
        return false;
    }
    char stateField[64];
    char errorField[64];
    snprintf(stateField, sizeof(stateField), "\"%s\":\"%s\"", ZN_ZONE_STAT_KEY_STR, expectedState);
    snprintf(errorField, sizeof(errorField), "\"%s\":\"%s\"", ZN_ERROR_KEY_STR, expectedError);
    if (!strstr(status, stateField) || !strstr(status, errorField)) {
        printf("FAIL: expected %s and %s; got %s\n", stateField, errorField, status);
        return false;
    }
    printf("PASS: %s\n", status);
    return true;
}

static bool feedZbtTest(ZbAdapter& adapter, const char* description, const char* payload) {
    printf("%s\n", description);
    if (!adapter.onSensorMessage(payload, strlen(payload))) {
        printf("FAIL: message was not accepted\n");
        return false;
    }
    return true;
}

static int runZbtAdapterTests() {
    static Alarm testAlarm;
    alarmPrinter testPrinter(testAlarm);
    alarmJSON testJson(testAlarm, testPrinter);
    ZbAdapter adapter(testAlarm);
    ALARM_PARTITION_t partition = {};
    partition.valid = true;
    if (testAlarm.addPartition(partition) != 0) {
        printf("FAIL: cannot add test partition\n");
        return 1;
    }

    const char* names[] = { "DoorSensor", "WindowMagnet", "PirHall" };
    for (int i = 0; i < 3; ++i) {
        ALARM_ZONE zone = {};
        snprintf(zone.zoneName, sizeof(zone.zoneName), "%s", names[i]);
        zone.zoneType = INSTANT;
        zone.zonePartition = 0;
        if (testAlarm.addZone(zone) != i) {
            printf("FAIL: cannot add test zone %s\n", names[i]);
            return 1;
        }
    }

    bool passed = true;
#define ZBT_TEST_MESSAGE(addr, extra) "{\"ZbReceived\":{\"" addr "\":{\"Device\":\"" addr "\"," extra "}}}"
#define CHECK_ZBT_FEED(title, payload) do { if (!feedZbtTest(adapter, title, payload)) passed = false; } while (0)
#define CHECK_ZBT_ZONE(zone, state, error) do { if (!checkZbtZone(testJson, zone, state, error)) passed = false; } while (0)

    CHECK_ZBT_FEED("1 door opens", ZBT_TEST_MESSAGE("0x4C84", "\"Name\":\"DoorSensor\",\"Contact\":1"));
    CHECK_ZBT_ZONE(0, ZN_OPEN_VAL, ZN_NO_ERROR_VAL);
    CHECK_ZBT_FEED("2 repeated open", ZBT_TEST_MESSAGE("0x4C84", "\"Name\":\"DoorSensor\",\"Contact\":1"));
    CHECK_ZBT_ZONE(0, ZN_OPEN_VAL, ZN_NO_ERROR_VAL);
    CHECK_ZBT_FEED("3 battery-only report", ZBT_TEST_MESSAGE("0x4C84", "\"Name\":\"DoorSensor\",\"BatteryPercentage\":99"));
    CHECK_ZBT_ZONE(0, ZN_OPEN_VAL, ZN_NO_ERROR_VAL);
    CHECK_ZBT_FEED("4 door closes", ZBT_TEST_MESSAGE("0x4C84", "\"Name\":\"DoorSensor\",\"Contact\":0"));
    CHECK_ZBT_ZONE(0, ZN_CLOSE_VAL, ZN_NO_ERROR_VAL);
    //if (!adapter.sensor(0) || adapter.sensor(0)->batPct != 99 || adapter.sensor(0)->linkQ != ZBT_NONE) {
    //    printf("FAIL: battery 99 should be kept after a contact-only message, link quality never reported\n");
    //    passed = false;
    //}
    CHECK_ZBT_FEED("5 tamper set", ZBT_TEST_MESSAGE("0x4C84", "\"Name\":\"DoorSensor\",\"0500?00\":\"040000010000\",\"Contact\":0"));
    CHECK_ZBT_ZONE(0, ZN_ERROR_VAL, ZN_TAMPER_VAL);
    CHECK_ZBT_FEED("6 tamper cleared", ZBT_TEST_MESSAGE("0x4C84", "\"Name\":\"DoorSensor\",\"0500?00\":\"000000010000\""));
    CHECK_ZBT_ZONE(0, ZN_CLOSE_VAL, ZN_NO_ERROR_VAL);
    CHECK_ZBT_FEED("7 name with leading space", ZBT_TEST_MESSAGE("0xBB81", "\"Name\":\" WindowMagnet\",\"Contact\":1"));
    CHECK_ZBT_ZONE(1, ZN_OPEN_VAL, ZN_NO_ERROR_VAL);
    CHECK_ZBT_FEED("8 unknown name", ZBT_TEST_MESSAGE("0x1111", "\"Name\":\"Garage\",\"Contact\":1"));
    CHECK_ZBT_FEED("9 missing name", ZBT_TEST_MESSAGE("0x2222", "\"Contact\":1"));
    CHECK_ZBT_ZONE(1, ZN_OPEN_VAL, ZN_NO_ERROR_VAL);
    CHECK_ZBT_ZONE(2, ZN_CLOSE_VAL, ZN_NO_ERROR_VAL);
    CHECK_ZBT_FEED("10 PIR motion", ZBT_TEST_MESSAGE("0xF885", "\"Name\":\"PirHall\",\"Occupancy\":1"));
    CHECK_ZBT_ZONE(2, ZN_OPEN_VAL, ZN_NO_ERROR_VAL);
    const uint32_t now = static_cast<uint32_t>(millis());
    adapter.tick(now);
    CHECK_ZBT_ZONE(2, ZN_OPEN_VAL, ZN_NO_ERROR_VAL);
    adapter.tick(now + static_cast<uint32_t>(ZBT_PIR_CLEAR_MS) + 1U);
    CHECK_ZBT_ZONE(2, ZN_CLOSE_VAL, ZN_NO_ERROR_VAL);
    adapter.tick(now + static_cast<uint32_t>(ZBT_PIR_CLEAR_MS) + 2U);
    CHECK_ZBT_ZONE(2, ZN_CLOSE_VAL, ZN_NO_ERROR_VAL);

#undef CHECK_ZBT_ZONE
#undef CHECK_ZBT_FEED
#undef ZBT_TEST_MESSAGE
    printf("Zigbee adapter tests %s\n", passed ? "passed" : "failed");
    return passed ? 0 : 1;
}

int main(int argc, char* argv[]) {
    if (argc == 2 && strcmp(argv[1], "--test-zbt") == 0)
        return runZbtAdapterTests();
    if (argc != 1) {
        printf("Usage: alarm-core [--test-zbt]\n");
        return 1;
    }
    LOG_DEBUG("Starting Alarm...\n");
    setup();

    //for (;;)
        alarm_loop();


    MQTT_DESTROY(g_mqttCtx);
    runJsonMQTTTests(my_alarm, jsonMqttTestVectorsFname);
    return 0;
}
//
#include "alarm-core-tests.h"
//
#endif
