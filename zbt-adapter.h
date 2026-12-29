// zbt-adapter.h - Zigbee (Tasmota) -> alarm zone adapter.
// Matching is by zone name only: the Tasmota friendly name (ZbName) must equal the zone name.
// All state per sensor lives in a slot indexed by the zone index, so there is no search and
// no copy of the name. Everything runs in the main loop (no threads, no queue needed).
#pragma once
#include <stdint.h>
#include <stddef.h>
#include "zbt-decode.h"

#ifndef ZBT_TEST_MOCK
#include "alarm-core.h"            // Alarm, ERR_IDX_NOT_FND, MAX_ALARM_ZONES, ZONE_*_CMD, LOG_*, millis()
#endif

// Value of "Contact" that means OPEN. UNCONFIRMED for the SNZB-04P and the Aqara magnet:
// TODO - verify with a real door before relying on it (set to 0 if the sensor turns out inverted).
#ifndef ZBT_CONTACT_OPEN_VALUE
#define ZBT_CONTACT_OPEN_VALUE  1
#endif

// A PIR that only reports "motion" returns to closed after this time (a real "Occupancy":0 cancels it).
#ifndef ZBT_PIR_CLEAR_MS
#define ZBT_PIR_CLEAR_MS        30000UL
#endif

class ZbAdapter {
public:
    explicit ZbAdapter(Alarm& alarm) : m_alarm(alarm) {}

    // MQTT route handler body for tele/<bridge>/SENSOR. Returns false if it was not a ZbReceived message.
    bool onSensorMessage(const char* payload, size_t length) {
        ZbtDevice d[4];                                             // temp storage for data of up to 4 devices
        for (int i = 0; i < 4; i++)                                 // which can be presented in payload
			zbtInit(&d[i].sensor);                                  // clear all fields to ZBT_NONE* sentinels
        const int n = zbtDecode(payload, length, d, 4);              // process JSON payload
        if (n < 0) return false;

        const uint32_t now = millis();                               // get current time
        for (int i = 0; i < n; i++) {                                // check what was received
            ZbTsensor& sensor = d[i].sensor;
            const char* name_c = d[i].name_c;
            if (name_c[0] == '\0') continue;                         // no name: cannot be matched
            const int idx = m_alarm.getZoneIndex(name_c);
            if (idx == ERR_IDX_NOT_FND || idx >= MAX_ALARM_ZONES) {
                LOG_DEBUG("ZB: no zone named '%s' (device 0x%04X)\n", name_c, (unsigned)sensor.shortAddr);
                continue;                                            // unknown sensor: never acts
            }

			//sensor.lastSeen = now;                                   // remember when we last heard from this sensor
            
            Slot& s = m_slot[idx];
            //s.lastHeard = now;                                       // any matched message = alive

            if (sensor.contact != ZBT_NONE) {                             // door / window sensor
                s.clearAt = 0;
                sendOpen(idx, s, sensor.contact == ZBT_CONTACT_OPEN_VALUE);
            }
            if (sensor.occupancy != ZBT_NONE) {                           // PIR
                sendOpen(idx, s, sensor.occupancy != 0);
                s.clearAt = sensor.occupancy ? (now + ZBT_PIR_CLEAR_MS) : 0;
                if (sensor.occupancy && s.clearAt == 0) s.clearAt = 1;    // 0 means "no timer"
            }
            if (sensor.iasStatus != ZBT_NONE16)                           // only when the message carries it
                sendTamper(idx, s, (sensor.iasStatus & ZBT_IAS_TAMPER) != 0);

            zbtMerge(&zbtSensors[idx], &sensor);                                 // keep last known battery, link quality, ...
            // TODO supervision: s.lastHeard older than a per-sensor limit -> per-sensor loss flag.
            // Global BatFail / SprvsLoss reflect the alarm HW status and are not set from sensors.
        }
        return true;
    }

    // Last known data of the sensor bound to a zone (batPct, batMv, linkQ, iasStatus incl. ZBT_IAS_BATLOW, ...).
    // Fields never reported are still at their ZBT_NONE* sentinels. nullptr if zoneIdx is out of range.
    //const ZbTsensor* sensor(int zoneIdx) const {
    //    return (zoneIdx >= 0 && zoneIdx < MAX_ALARM_ZONES) ? &m_slot[zoneIdx].sensor : nullptr;
    //}

    // Call every main-loop pass: PIR auto-clear.
    void tick(uint32_t nowMs) {
        for (int i = 0; i < MAX_ALARM_ZONES; i++) {
            Slot& s = m_slot[i];
            if (s.clearAt != 0 && (int32_t)(nowMs - s.clearAt) >= 0) {   // wrap-safe compare
                s.clearAt = 0;
                sendOpen(i, s, false);
            }
        }
    }

private:
    struct Slot {
        uint8_t  sentOpen   = ZBT_NONE;   // what we last told the alarm (ZBT_NONE = nothing yet)
        uint8_t  sentTamper = ZBT_NONE;
        uint32_t clearAt    = 0;          // PIR auto-clear deadline, 0 = none
        //uint32_t lastHeard  = 0;
    };

    Alarm& m_alarm;
    Slot   m_slot[MAX_ALARM_ZONES];

    void cmd(int zoneIdx, ZONE_CMDS_t command) { m_alarm.modifyWlsZn(zoneIdx, command); }

    void sendOpen(int idx, Slot& s, bool open) {
        const uint8_t v = open ? 1 : 0;
        if (s.sentOpen == v) return;                                 // alarm already knows
        s.sentOpen = v;
        cmd(idx, open ? ZONE_OPEN_CMD : ZONE_CLOSE_CMD);
    }

    void sendTamper(int idx, Slot& s, bool on) {
        const uint8_t v = on ? 1 : 0;
        if (s.sentTamper == v) return;
        s.sentTamper = v;
        cmd(idx, on ? ZONE_TAMPER_ON_CMD : ZONE_TAMPER_OFF_CMD);
    }
};
