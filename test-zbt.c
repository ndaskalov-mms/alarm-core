#include <stdio.h>
#include "zbt-decode.h"

static const char* msgs[] = {
 /* 0 battery only (SNZB-04P) */
 "{\"ZbReceived\":{\"0x4C84\":{\"Device\":\"0x4C84\",\"Name\":\"DoorSensor\",\"BatteryPercentage\":100,\"Endpoint\":1,\"LinkQuality\":100}}}",
 /* 1 Aqara contact, name with leading space */
 "{\"ZbReceived\":{\"0xBB81\":{\"Device\":\"0xBB81\",\"Name\":\" WindowMagnet\",\"Contact\":1,\"Endpoint\":1,\"LinkQuality\":139}}}",
 /* 2 Aqara raw FF01 only */
 "{\"ZbReceived\":{\"0xBB81\":{\"Device\":\"0xBB81\",\"Name\":\" WindowMagnet\",\"0000/FF01\":\"0421A8130A210000\",\"Endpoint\":1,\"LinkQuality\":141}}}",
 /* 3 Aqara full report, no Name */
 "{\"ZbReceived\":{\"0xBB81\":{\"Device\":\"0xBB81\",\"ModelId\":\"lumi.sensor_magnet.aq2\",\"0000/FF01\":\"0121EF0B03281B0421A80105211900062400000200000A210000641001\",\"BatteryVoltage\":3.05,\"BatteryPercentage\":100,\"AqaraTemperature\":27,\"Contact\":1,\"Endpoint\":1,\"LinkQuality\":131}}}",
 /* 4 SNZB-04P state change */
 "{\"ZbReceived\":{\"0x4C84\":{\"Device\":\"0x4C84\",\"Name\":\"DoorSensor\",\"0500?00\":\"010000010000\",\"ZoneStatusChange\":1,\"ZoneStatusChangeZone\":1,\"Contact\":1,\"Endpoint\":1,\"LinkQuality\":92}}}",
 /* 5 two devices in one message (synthetic) */
 "{\"ZbReceived\":{\"0x4C84\":{\"Device\":\"0x4C84\",\"Contact\":0,\"LinkQuality\":90},\"0xBB81\":{\"Device\":\"0xBB81\",\"Contact\":1,\"LinkQuality\":120}}}",
 /* 6 PIR (synthetic, shaped like the forum samples) */
 "{\"ZbReceived\":{\"0xF885\":{\"Device\":\"0xF885\",\"Name\":\"PirHall\",\"Illuminance\":123,\"Occupancy\":1,\"Endpoint\":1,\"LinkQuality\":80}}}",
 /* 7 no Device and no Name (synthetic): decodes, but the adapter cannot match it */
 "{\"ZbReceived\":{\"0x1234\":{\"Contact\":0,\"LinkQuality\":50}}}",
 /* 8 not a ZbReceived message */
 "{\"ZbState\":{\"Status\":30,\"IEEEAddr\":\"0x28DBA7FFFE748BFA\",\"ShortAddr\":\"0x4C84\"}}",
 /* 9 garbage */
 "{\"ZbReceived\":{\"0x4C84\":{\"Device\":",
};

int main(void) {
    ZbtDevice d[4];
    for (unsigned m = 0; m < sizeof msgs / sizeof msgs[0]; m++) {
        int n = zbtDecode(msgs[m], strlen(msgs[m]), d, 4);
        printf("msg %u -> %d device(s)\n", m, n);
        for (int i = 0; i < n; i++) {
            ZbTsensor* s = &d[i].sensor;
            printf("   addr=0x%04X name='%s' model='%s'", s->shortAddr, d[i].name_c, s->modelId);
            if (s->contact    != ZBT_NONE)   printf(" contact=%u", s->contact);
            if (s->occupancy  != ZBT_NONE)   printf(" occ=%u", s->occupancy);
            if (s->iasStatus  != ZBT_NONE16) printf(" ias=0x%04X(tamper=%d,batlow=%d)", s->iasStatus, !!(s->iasStatus & ZBT_IAS_TAMPER), !!(s->iasStatus & ZBT_IAS_BATLOW));
            if (s->batPct     != ZBT_NONE)   printf(" bat=%u%%", s->batPct);
            if (s->batMv      != ZBT_NONE16) printf(" batmV=%u", s->batMv);
            if (s->tempC      != ZBT_NONE_I16) printf(" temp=%d", s->tempC);
            if (s->lux        != ZBT_NONE32) printf(" lux=%lu", (unsigned long)s->lux);
            if (s->linkQ      != ZBT_NONE)   printf(" lqi=%u", s->linkQ);
            printf("\n");
        }
    }
    return 0;
}
