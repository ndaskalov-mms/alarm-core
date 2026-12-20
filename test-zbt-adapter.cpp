// Test of ZbAdapter against a stand-in for the Alarm class (the real one was not available).
#include <stdio.h>
#include <string.h>
#include <stdint.h>

#define ZBT_TEST_MOCK
#define MAX_ALARM_ZONES 8
#define ERR_IDX_NOT_FND (-1)
enum { ZONE_OPEN_CMD = 1, ZONE_CLOSE_CMD, ZONE_TAMPER_ON_CMD, ZONE_TAMPER_OFF_CMD };
#define LOG_DEBUG(...) printf("      [log] " __VA_ARGS__)
static uint32_t g_now = 0;
static uint32_t millis() { return g_now; }

struct Alarm {
    const char* zones[3] = { "DoorSensor", "WindowMagnet", "PirHall" };
    int getZoneIndex(const char* n) { for (int i = 0; i < 3; i++) if (!strcmp(zones[i], n)) return i; return ERR_IDX_NOT_FND; }
    int modifyZn(void* idx, void* cmd, void*) {
        static const char* nm[] = {"", "OPEN", "CLOSE", "TAMPER_ON", "TAMPER_OFF"};
        printf("      -> modifyZn(zone=%s, %s)\n", zones[*(int*)idx], nm[*(int*)cmd]); return 0; }
};
#include "zbt-adapter.h"

static Alarm alarm; static ZbAdapter ad(alarm);
static void feed(const char* title, const char* json) {
    printf("%s\n", title);
    ad.onSensorMessage(json, strlen(json));
}
#define DEV(addr, extra) "{\"ZbReceived\":{\"" addr "\":{\"Device\":\"" addr "\"," extra "}}}"

int main() {
    feed("1 door opens (Contact 1)",          DEV("0x4C84", "\"Name\":\"DoorSensor\",\"Contact\":1,\"LinkQuality\":90"));
    feed("2 same state repeated -> no call",  DEV("0x4C84", "\"Name\":\"DoorSensor\",\"Contact\":1,\"LinkQuality\":92"));
    feed("3 battery-only message -> no call", DEV("0x4C84", "\"Name\":\"DoorSensor\",\"BatteryPercentage\":99"));
    feed("4 door closes (Contact 0)",         DEV("0x4C84", "\"Name\":\"DoorSensor\",\"Contact\":0"));
    feed("5 tamper bit set in IAS status",    DEV("0x4C84", "\"Name\":\"DoorSensor\",\"0500?00\":\"040000010000\",\"Contact\":0"));
    feed("6 status without tamper -> clears", DEV("0x4C84", "\"Name\":\"DoorSensor\",\"0500?00\":\"000000010000\""));
    feed("7 name with leading space matches", DEV("0xBB81", "\"Name\":\" WindowMagnet\",\"Contact\":1"));
    feed("8 unknown name is ignored",         DEV("0x1111", "\"Name\":\"Garage\",\"Contact\":1"));
    feed("9 no name is ignored",              DEV("0x2222", "\"Contact\":1"));
    g_now = 1000;
    feed("10 PIR motion at t=1000 (no Occupancy:0 follows)", DEV("0xF885", "\"Name\":\"PirHall\",\"Occupancy\":1"));
    printf("   tick at t=20000 (before clear time)\n"); ad.tick(20000);
    printf("   tick at t=40000 (after 30 s)\n");        ad.tick(40000);
    printf("   tick again -> nothing\n");               ad.tick(41000);
    // clock wrap-around check: motion just before the 32-bit counter wraps
    g_now = 0xFFFFFF00u;
    feed("11 PIR motion near counter wrap",   DEV("0xF885", "\"Name\":\"PirHall\",\"Occupancy\":1"));
    printf("   tick shortly after wrap\n");              ad.tick(0x00000100u);
    printf("   tick after 30 s past wrap\n");            ad.tick(0x00008000u);
    return 0;
}
