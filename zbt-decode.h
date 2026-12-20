/* zbt-decode.h - decoder for Tasmota Zigbee "ZbReceived" MQTT payloads.
 * Uses jsmn directly (the Espressif key-lookup wrapper cannot walk the
 * changing device key). Plain C99, no heap, not re-entrant (static token array).
 *
 * If the project already contains a jsmn copy (e.g. inside esp-json-parser),
 * include that one instead of adding a second copy of jsmn.h.
 */
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>

// Use the existing parser when already included; otherwise provide a local
// static implementation with the same options as the project's JSON parser.
#ifndef JSMN_H
#ifndef JSMN_STATIC
#define JSMN_STATIC
#define ZBT_UNDEF_JSMN_STATIC
#endif
#ifndef JSMN_PARENT_LINKS
#define JSMN_PARENT_LINKS
#define ZBT_UNDEF_JSMN_PARENT_LINKS
#endif
#ifndef JSMN_STRICT
#define JSMN_STRICT
#define ZBT_UNDEF_JSMN_STRICT
#endif
#include "..\esp-json-parser\jsmn\jsmn.h"
#ifdef ZBT_UNDEF_JSMN_STATIC
#undef JSMN_STATIC
#undef ZBT_UNDEF_JSMN_STATIC
#endif
#ifdef ZBT_UNDEF_JSMN_PARENT_LINKS
#undef JSMN_PARENT_LINKS
#undef ZBT_UNDEF_JSMN_PARENT_LINKS
#endif
#ifdef ZBT_UNDEF_JSMN_STRICT
#undef JSMN_STRICT
#undef ZBT_UNDEF_JSMN_STRICT
#endif
#endif

#ifndef NAME_LEN
#define NAME_LEN 16
#endif
#ifndef ZBT_MAX_TOKENS
#define ZBT_MAX_TOKENS 128      /* ~16 bytes each; enough for several devices per message */
#endif

/* "Not in this message" markers for the fields where 0 is a real value */
#define ZBT_NONE    0xFF        /* contact, occupancy, batPct */
#define ZBT_NONE16  0xFFFF      /* iasStatus */

/* IAS zone status word bits */
#define ZBT_IAS_ALARM1  (1u << 0)
#define ZBT_IAS_TAMPER  (1u << 2)
#define ZBT_IAS_BATLOW  (1u << 3)

typedef struct ZbTsensor {
    uint16_t shortAddr;         /* "Device": "0x4C84" -> 0x4C84; 0 = absent. For logs and the
                                   "unknown devices" list only: matching is by name */
    char     modelId[32];       /* "ModelId"; "" = absent */

    uint8_t  contact;           /* "Contact": 0/1, ZBT_NONE if absent (raw, before any invert) */
    uint8_t  occupancy;         /* "Occupancy": 0/1, ZBT_NONE if absent */
    uint16_t iasStatus;         /* "0500?00" decoded status word, ZBT_NONE16 if absent */
    uint8_t  batPct;            /* "BatteryPercentage": 0..100, ZBT_NONE if absent */

    /* diagnostics only, 0 if absent, never used for decisions */
    uint16_t batMv;             /* "BatteryVoltage" in millivolts */
    uint32_t lux;               /* "Illuminance" */
    int16_t  tempC;             /* "AqaraTemperature" (chip temperature) */
    uint8_t  linkQ;             /* "LinkQuality" */
} ZbTsensor;

/* One decoded device: the message name (the match key against the zone name; "" = absent, such
 * a message cannot be matched) is kept next to, not inside, the per-zone ZbTsensor. */
typedef struct ZbtDevice {
    char      name_c[NAME_LEN];
    ZbTsensor sensor;
} ZbtDevice;

static void zbtInit(ZbTsensor* s)
{
    memset(s, 0, sizeof *s);
    s->contact = s->occupancy = s->batPct = ZBT_NONE;
    s->iasStatus = ZBT_NONE16;
}

/* ---------- helpers ---------- */

static int zbtSkip(const jsmntok_t* t, int i)       /* index after the subtree starting at i */
{
    int n = t[i].size, j = i + 1;
    while (n-- > 0) j = zbtSkip(t, j);
    return j;
}

static int zbtKeyIs(const char* js, const jsmntok_t* t, const char* key)
{
    size_t n = strlen(key);
    return t->type == JSMN_STRING && (size_t)(t->end - t->start) == n &&
           memcmp(js + t->start, key, n) == 0;
}

static long zbtToLong(const char* v, int n, int base)
{
    char b[24];
    if (n <= 0 || n >= (int)sizeof b) return 0;
    memcpy(b, v, (size_t)n); b[n] = 0;
    return strtol(b, NULL, base);               /* base 16 accepts a 0x prefix */
}

static long zbtToMilli(const char* v, int n)    /* "3.05" -> 3050 */
{
    char b[24];
    double d;
    if (n <= 0 || n >= (int)sizeof b) return 0;
    memcpy(b, v, (size_t)n); b[n] = 0;
    d = strtod(b, NULL) * 1000.0;
    return (long)(d < 0 ? d - 0.5 : d + 0.5);
}

static int zbtHex(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/* ---------- key handlers: void fn(sensor, value text, value length) ---------- */

typedef void (*ZbtHandler)(ZbTsensor* s, const char* v, int n);

static void zbtHDevice(ZbTsensor* s, const char* v, int n)
{ s->shortAddr = (uint16_t)zbtToLong(v, n, 16); }

static void zbtHName(char* name_c, const char* v, int n)    /* not in the key table: needs the device name buffer */
{
    while (n > 0 && (*v == ' ' || *v == '\t')) { v++; n--; }          /* trim leading  */
    while (n > 0 && (v[n - 1] == ' ' || v[n - 1] == '\t')) n--;       /* trim trailing */
    if (n <= 0) return;
    if (n >= NAME_LEN) n = NAME_LEN - 1;
    memcpy(name_c, v, (size_t)n); name_c[n] = 0;
}

static void zbtHModel(ZbTsensor* s, const char* v, int n)
{
    if (n <= 0) return;
    if (n >= (int)sizeof s->modelId) n = (int)sizeof s->modelId - 1;
    memcpy(s->modelId, v, (size_t)n); s->modelId[n] = 0;
}

static void zbtHContact(ZbTsensor* s, const char* v, int n)
{ s->contact = zbtToLong(v, n, 10) ? 1 : 0; }

static void zbtHOccup(ZbTsensor* s, const char* v, int n)
{ s->occupancy = zbtToLong(v, n, 10) ? 1 : 0; }

static void zbtHIas(ZbTsensor* s, const char* v, int n)     /* "010000010000" -> 0x0001 */
{
    int h0, h1, h2, h3;
    if (n < 4) return;
    h0 = zbtHex(v[0]); h1 = zbtHex(v[1]); h2 = zbtHex(v[2]); h3 = zbtHex(v[3]);
    if (h0 < 0 || h1 < 0 || h2 < 0 || h3 < 0) return;
    s->iasStatus = (uint16_t)(((h0 << 4) | h1) | (((h2 << 4) | h3) << 8));   /* little-endian */
}

static void zbtHBatPct(ZbTsensor* s, const char* v, int n)
{ long x = zbtToLong(v, n, 10); s->batPct = (uint8_t)(x < 0 ? 0 : x > 100 ? 100 : x); }

static void zbtHBatV(ZbTsensor* s, const char* v, int n)
{ long x = zbtToMilli(v, n); s->batMv = (uint16_t)(x < 0 ? 0 : x > 65535 ? 65535 : x); }

static void zbtHLux(ZbTsensor* s, const char* v, int n)
{ long x = zbtToLong(v, n, 10); s->lux = (uint32_t)(x < 0 ? 0 : x); }

static void zbtHTemp(ZbTsensor* s, const char* v, int n)
{ s->tempC = (int16_t)zbtToLong(v, n, 10); }

static void zbtHLqi(ZbTsensor* s, const char* v, int n)
{ long x = zbtToLong(v, n, 10); s->linkQ = (uint8_t)(x < 0 ? 0 : x > 255 ? 255 : x); }

/* ---------- JSON key -> handler table (keys not listed are ignored) ---------- */

typedef struct { const char* key; ZbtHandler fn; } ZbtKeyHandler;

static const ZbtKeyHandler zbtTable[] = {
    { "Device",            zbtHDevice  },
    { "ModelId",           zbtHModel   },
    { "Contact",           zbtHContact },
    { "Occupancy",         zbtHOccup   },
    { "0500?00",           zbtHIas     },
    { "BatteryPercentage", zbtHBatPct  },
    { "BatteryVoltage",    zbtHBatV    },
    { "Illuminance",       zbtHLux     },
    { "AqaraTemperature",  zbtHTemp    },
    { "LinkQuality",       zbtHLqi     },
};
#define ZBT_TABLE_N (sizeof zbtTable / sizeof zbtTable[0])

/* ---------- decoder ---------- */

static void zbtDecodeDevice(const char* js, const jsmntok_t* t, int obj, ZbtDevice* dev)
{
    int pairs = t[obj].size, j = obj + 1;
    dev->name_c[0] = '\0';
    zbtInit(&dev->sensor);
    while (pairs-- > 0) {
        const jsmntok_t* v = &t[j + 1];
        size_t h;
        if (zbtKeyIs(js, &t[j], "Name")) {
            zbtHName(dev->name_c, js + v->start, v->end - v->start);
        } else {
            for (h = 0; h < ZBT_TABLE_N; h++) {
                if (zbtKeyIs(js, &t[j], zbtTable[h].key)) {
                    zbtTable[h].fn(&dev->sensor, js + v->start, v->end - v->start);
                    break;
                }
            }
        }
        j = zbtSkip(t, j);                      /* key + its value subtree */
    }
}

/* Decodes a tele/<bridge>/SENSOR payload.
 * Returns the number of devices written to out[] (max maxOut), or -1 if the
 * payload is not valid JSON, has no "ZbReceived" object, or is too large.
 * Several devices can share one message. */
static int zbtDecode(const char* js, size_t len, ZbtDevice* out, int maxOut)
{
    static jsmntok_t t[ZBT_MAX_TOKENS];
    jsmn_parser p;
    int nt, j, pairs, found = -1, n = 0;

    jsmn_init(&p);
    nt = jsmn_parse(&p, js, len, t, ZBT_MAX_TOKENS);
    if (nt < 1 || t[0].type != JSMN_OBJECT) return -1;

    j = 1;
    for (pairs = t[0].size; pairs > 0; pairs--) {           /* find "ZbReceived" at top level */
        if (zbtKeyIs(js, &t[j], "ZbReceived")) { found = j + 1; break; }
        j = zbtSkip(t, j);
    }
    if (found < 0 || t[found].type != JSMN_OBJECT) return -1;

    j = found + 1;
    for (pairs = t[found].size; pairs > 0; pairs--) {       /* one entry per device */
        int vi = j + 1;
        if (t[vi].type == JSMN_OBJECT && n < maxOut) {
            ZbtDevice* dev = &out[n];
            zbtDecodeDevice(js, t, vi, dev);
            n++;
        }
        j = zbtSkip(t, j);
    }
    return n;
}
