#pragma once

// Zigbee2Tasmota ZbReceived partial updates; no Alarm/core dependency.
// Each instance represents one bridge. The caller routes its MQTT messages.
// Example: Mapping m[] = {{0x1234, 1, 7, ContactPolarity::OneIsOpen}};
// Adapter<> a(m, 1, onZone, onBattery, userContext);
// Result r = a.process(payload, payloadLength);
// Mapping storage and callback context must outlive the adapter. Endpoint 0
// matches only a report with no Endpoint; it is not a wildcard. Short addresses
// may change after rejoining: update the mapping externally. IEEE discovery,
// tamper interpretation, topics, persistence and state caching are not handled.

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <limits.h>

// Isolate the existing jsmn implementation from other users of its include guard,
// options and C-linkage function names, so this header can stand alone or be
// included alongside the project's JSON parser in either order.
#pragma push_macro("jsmn_init")
#pragma push_macro("jsmn_parse")
#pragma push_macro("jsmn_alloc_token")
#pragma push_macro("jsmn_fill_token")
#pragma push_macro("jsmn_parse_primitive")
#pragma push_macro("jsmn_parse_string")
#pragma push_macro("JSMN_H")
#pragma push_macro("JSMN_HEADER")
#pragma push_macro("JSMN_STATIC")
#pragma push_macro("JSMN_STRICT")
#pragma push_macro("JSMN_PARENT_LINKS")
#pragma push_macro("JSMN_API")
#undef JSMN_H
#undef JSMN_HEADER
#undef JSMN_STATIC
#undef JSMN_STRICT
#undef JSMN_PARENT_LINKS
#undef JSMN_API
#undef jsmn_init
#define jsmn_init alarm_zigbee_private_jsmn_init
#undef jsmn_parse
#define jsmn_parse alarm_zigbee_private_jsmn_parse
#undef jsmn_alloc_token
#define jsmn_alloc_token alarm_zigbee_private_jsmn_alloc_token
#undef jsmn_fill_token
#define jsmn_fill_token alarm_zigbee_private_jsmn_fill_token
#undef jsmn_parse_primitive
#define jsmn_parse_primitive alarm_zigbee_private_jsmn_parse_primitive
#undef jsmn_parse_string
#define jsmn_parse_string alarm_zigbee_private_jsmn_parse_string
#define JSMN_STATIC
#define JSMN_STRICT
#define JSMN_PARENT_LINKS
namespace alarm_zigbee_json {
#include "../../esp-json-parser/jsmn/jsmn.h"
}
#pragma pop_macro("jsmn_parse_string")
#pragma pop_macro("jsmn_parse_primitive")
#pragma pop_macro("jsmn_fill_token")
#pragma pop_macro("jsmn_alloc_token")
#pragma pop_macro("jsmn_parse")
#pragma pop_macro("jsmn_init")
#pragma pop_macro("JSMN_API")
#pragma pop_macro("JSMN_PARENT_LINKS")
#pragma pop_macro("JSMN_STRICT")
#pragma pop_macro("JSMN_STATIC")
#pragma pop_macro("JSMN_HEADER")
#pragma pop_macro("JSMN_H")

namespace alarm_zigbee {

enum class ContactPolarity { OneIsOpen, OneIsClosed };
enum class BatteryKind { Percentage, Voltage };
enum class Result { Applied, NoRecognizedState, Unmapped, InvalidPayload, InvalidConfiguration, TooManyTokens };

struct Mapping {
    uint16_t shortAddress;
    uint8_t endpoint;
    uint32_t zone;
    ContactPolarity polarity;
};

typedef void (*ZoneCallback)(void* context, uint32_t zone, bool open);
typedef void (*BatteryCallback)(void* context, uint32_t zone, BatteryKind kind, double value);

// MaxTokens bounds stack use and also bounds JSON nesting (maximum 32).
// BatteryPercentage is 0..100 percent; BatteryVoltage is in volts. Contact
// accepts only JSON booleans or numeric 0/1. No callback is made for absent
// fields. A payload is validated in full before any callback is invoked.
// Do not mutate mappings or payload during process/callbacks. A contact
// callback is required for configured mappings; a null battery callback skips
// battery diagnostics. Applied means a mapped recognized field was present.
template <unsigned MaxTokens = 128>
class Adapter {
    typedef alarm_zigbee_json::jsmntok_t Token;
    const Mapping* mappings_;
    size_t count_;
    ZoneCallback zoneCallback_;
    BatteryCallback batteryCallback_;
    void* context_;

    struct Update {
        bool contact, percentage, voltage;
        bool contactValue;
        double percentageValue, voltageValue;
        const Mapping* mapping;
        Update() : contact(false), percentage(false), voltage(false), contactValue(false),
                   percentageValue(0), voltageValue(0), mapping(0) {}
    };

    static int hex(char c) {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    }
    static int character(const char* s, int& p, int end) {
        if (p >= end) return -1;
        unsigned char c = static_cast<unsigned char>(s[p++]);
        if (c < 0x20) return -1;
        if (c != '\\') return c;
        if (p >= end) return -1;
        c = static_cast<unsigned char>(s[p++]);
        if (c == 'u') {
            int v = 0;
            for (int j = 0; j < 4; ++j) {
                if (p >= end) return -1;
                int d = hex(s[p++]); if (d < 0) return -1;
                v = v * 16 + d;
            }
            return v;
        }
        if (c == '"' || c == '\\' || c == '/') return c;
        if (c == 'b') return 8;
        if (c == 'f') return 12;
        if (c == 'n') return 10;
        if (c == 'r') return 13;
        if (c == 't') return 9;
        return -1;
    }
    static bool equal(const char* json, const Token& t, const char* text) {
        if (t.type != alarm_zigbee_json::JSMN_STRING) return false;
        int p = t.start;
        while (*text && p < t.end) if (character(json, p, t.end) != static_cast<unsigned char>(*text++)) return false;
        return !*text && p == t.end;
    }
    static void whitespace(const char* s, size_t len, size_t& pos) {
        while (pos < len && (s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\n' || s[pos] == '\r')) ++pos;
    }
    static bool number(const char* s, int start, int end, double* value) {
        int p = start;
        bool negative = false;
        if (p < end && s[p] == '-') { negative = true; ++p; }
        if (p == end) return false;
        double v = 0;
        if (s[p] == '0') ++p;
        else {
            if (s[p] < '1' || s[p] > '9') return false;
            while (p < end && s[p] >= '0' && s[p] <= '9') {
                if (value) { v = v * 10 + (s[p] - '0'); if (v > 1e100) return false; }
                ++p;
            }
        }
        if (p < end && s[p] == '.') {
            ++p; if (p == end || s[p] < '0' || s[p] > '9') return false;
            double place = 0.1;
            while (p < end && s[p] >= '0' && s[p] <= '9') {
                if (value) { v += (s[p] - '0') * place; place *= 0.1; }
                ++p;
            }
        }
        if (p < end && (s[p] == 'e' || s[p] == 'E')) {
            ++p; bool minus = false;
            if (p < end && (s[p] == '+' || s[p] == '-')) { minus = s[p] == '-'; ++p; }
            if (p == end || s[p] < '0' || s[p] > '9') return false;
            int exponent = 0;
            while (p < end && s[p] >= '0' && s[p] <= '9') {
                if (exponent <= 100) exponent = exponent * 10 + (s[p] - '0');
                ++p;
            }
            if (value && exponent > 100) return false;
            if (value) while (exponent--) v = minus ? v / 10 : v * 10;
        }
        if (p != end) return false;
        if (value) *value = negative ? -v : v;
        return true;
    }
    static bool literal(const char* s, const Token& t, const char* text) {
        size_t n = strlen(text);
        return t.type == alarm_zigbee_json::JSMN_PRIMITIVE &&
               static_cast<size_t>(t.end - t.start) == n && memcmp(s + t.start, text, n) == 0;
    }
    // jsmn tokenizes but does not check all JSON grammar, so verify separators,
    // complete root consumption and primitive syntax before inspecting fields.
    static bool validate(const char* s, size_t len, const Token* tokens, int n,
                         int& i, size_t& pos, unsigned depth) {
        if (depth > 32 || i >= n) return false;
        whitespace(s, len, pos);
        const Token& t = tokens[i++];
        if (t.type == alarm_zigbee_json::JSMN_STRING) {
            if (pos >= len || s[pos] != '"' || t.start != static_cast<int>(pos + 1)) return false;
            if (t.end < t.start || static_cast<size_t>(t.end) >= len) return false;
            int p = t.start;
            while (p < t.end) if (character(s, p, t.end) < 0) return false;
            pos = static_cast<size_t>(t.end) + 1;
            return s[pos - 1] == '"';
        }
        if (t.start < 0 || static_cast<size_t>(t.start) != pos || t.end < t.start) return false;
        if (t.type == alarm_zigbee_json::JSMN_PRIMITIVE) {
            if (!(literal(s, t, "true") || literal(s, t, "false") || literal(s, t, "null") ||
                  number(s, t.start, t.end, 0))) return false;
            pos = static_cast<size_t>(t.end); return true;
        }
        bool object = t.type == alarm_zigbee_json::JSMN_OBJECT;
        if (!object && t.type != alarm_zigbee_json::JSMN_ARRAY) return false;
        if (pos >= len || s[pos++] != (object ? '{' : '[')) return false;
        whitespace(s, len, pos);
        if (pos < len && s[pos] == (object ? '}' : ']')) { ++pos; return pos == static_cast<size_t>(t.end); }
        for (;;) {
            if (object) {
                if (i >= n || tokens[i].type != alarm_zigbee_json::JSMN_STRING ||
                    !validate(s, len, tokens, n, i, pos, depth + 1)) return false;
                whitespace(s, len, pos);
                if (pos >= len || s[pos++] != ':') return false;
            }
            if (!validate(s, len, tokens, n, i, pos, depth + 1)) return false;
            whitespace(s, len, pos);
            if (pos >= len) return false;
            if (s[pos] == (object ? '}' : ']')) { ++pos; return pos == static_cast<size_t>(t.end); }
            if (s[pos++] != ',') return false;
        }
    }
    static int next(const Token* t, int n, int i) {
        int end = t[i].end;
        ++i;
        while (i < n && t[i].start < end) ++i;
        return i;
    }
    static bool address(const char* s, const Token& t, uint16_t& out) {
        if (t.type != alarm_zigbee_json::JSMN_STRING) return false;
        int p = t.start;
        if (character(s, p, t.end) != '0') return false;
        int x = character(s, p, t.end);
        if (x != 'x' && x != 'X') return false;
        unsigned v = 0;
        for (int i = 0; i < 4; ++i) {
            int c = character(s, p, t.end);
            if (c < 0 || c > 127) return false;
            int d = hex(static_cast<char>(c));
            if (d < 0) return false;
            v = v * 16 + d;
        }
        if (p != t.end) return false;
        out = static_cast<uint16_t>(v); return true;
    }
    static bool integer(const char* s, const Token& t, unsigned max, unsigned& result) {
        if (t.type != alarm_zigbee_json::JSMN_PRIMITIVE || t.start == t.end) return false;
        unsigned v = 0;
        for (int p = t.start; p < t.end; ++p) {
            if (s[p] < '0' || s[p] > '9') return false;
            unsigned digit = s[p] - '0';
            if (v > (max - digit) / 10 || digit > max) return false;
            v = v * 10 + digit;
        }
        if (v > max) return false;
        result = v; return true;
    }
    Result device(const char* s, const Token* t, int n, int key, Update& u) const {
        const int obj = key + 1;
        if (t[obj].type != alarm_zigbee_json::JSMN_OBJECT) return Result::InvalidPayload;
        uint16_t keyAddr = 0, deviceAddr = 0;
        bool hasKeyAddr = address(s, t[key], keyAddr), hasDevice = false, hasEndpoint = false;
        unsigned endpoint = 0;
        for (int k = obj + 1; k < n && t[k].start < t[obj].end;) {
            int v = k + 1;
            if (equal(s, t[k], "Device")) {
                if (hasDevice || !address(s, t[v], deviceAddr)) return Result::InvalidPayload;
                hasDevice = true;
            } else if (equal(s, t[k], "Endpoint")) {
                if (hasEndpoint || !integer(s, t[v], 240, endpoint) || endpoint == 0) return Result::InvalidPayload;
                hasEndpoint = true;
            } else if (equal(s, t[k], "Contact")) {
                if (u.contact) return Result::InvalidPayload;
                if (literal(s, t[v], "true") || literal(s, t[v], "1")) u.contactValue = true;
                else if (literal(s, t[v], "false") || literal(s, t[v], "0")) u.contactValue = false;
                else return Result::InvalidPayload;
                u.contact = true;
            } else if (equal(s, t[k], "BatteryPercentage") || equal(s, t[k], "BatteryVoltage")) {
                bool percent = equal(s, t[k], "BatteryPercentage");
                double value = 0;
                if ((percent ? u.percentage : u.voltage) || t[v].type != alarm_zigbee_json::JSMN_PRIMITIVE ||
                    !number(s, t[v].start, t[v].end, &value) || value < 0 || (percent && value > 100)) return Result::InvalidPayload;
                if (percent) { u.percentage = true; u.percentageValue = value; }
                else { u.voltage = true; u.voltageValue = value; }
            }
            k = next(t, n, v);
        }
        if (hasDevice && hasKeyAddr && deviceAddr != keyAddr) return Result::InvalidPayload;
        if (!u.contact && !u.percentage && !u.voltage) return Result::NoRecognizedState;
        if (!hasDevice && !hasKeyAddr) return Result::Unmapped;
        uint16_t addr = hasDevice ? deviceAddr : keyAddr;
        for (size_t i = 0; i < count_; ++i)
            if (mappings_[i].shortAddress == addr && mappings_[i].endpoint == endpoint) { u.mapping = &mappings_[i]; break; }
        return u.mapping ? Result::Applied : Result::Unmapped;
    }

public:
    Adapter(const Mapping* mappings, size_t count, ZoneCallback zoneCallback,
            BatteryCallback batteryCallback, void* context = 0)
        : mappings_(mappings), count_(count), zoneCallback_(zoneCallback),
          batteryCallback_(batteryCallback), context_(context) {}

    Result process(const char* json, size_t length) const {
        if ((!mappings_ && count_) || (count_ && !zoneCallback_) || MaxTokens == 0) return Result::InvalidConfiguration;
        for (size_t i = 0; i < count_; ++i) {
            if (mappings_[i].endpoint > 240 ||
                (mappings_[i].polarity != ContactPolarity::OneIsOpen && mappings_[i].polarity != ContactPolarity::OneIsClosed)) return Result::InvalidConfiguration;
            for (size_t j = 0; j < i; ++j)
                if (mappings_[i].shortAddress == mappings_[j].shortAddress && mappings_[i].endpoint == mappings_[j].endpoint) return Result::InvalidConfiguration;
        }
        if (!json || !length || length > INT_MAX) return Result::InvalidPayload;
        Token tokens[MaxTokens ? MaxTokens : 1];
        alarm_zigbee_json::jsmn_parser parser;
        alarm_zigbee_json::alarm_zigbee_private_jsmn_init(&parser);
        int n = alarm_zigbee_json::alarm_zigbee_private_jsmn_parse(&parser, json, length, tokens, MaxTokens);
        if (n == alarm_zigbee_json::JSMN_ERROR_NOMEM) return Result::TooManyTokens;
        if (n <= 0) return Result::InvalidPayload;
        int index = 0; size_t pos = 0;
        if (!validate(json, length, tokens, n, index, pos, 0)) return Result::InvalidPayload;
        whitespace(json, length, pos);
        if (index != n || pos != length || tokens[0].type != alarm_zigbee_json::JSMN_OBJECT) return Result::InvalidPayload;
        int received = -1;
        for (int k = 1; k < n && tokens[k].start < tokens[0].end;) {
            int v = k + 1;
            if (equal(json, tokens[k], "ZbReceived")) {
                if (received >= 0 || tokens[v].type != alarm_zigbee_json::JSMN_OBJECT) return Result::InvalidPayload;
                received = v;
            }
            k = next(tokens, n, v);
        }
        if (received < 0) return Result::NoRecognizedState;
        bool found = false;
        for (int pass = 0; pass < 2; ++pass) {
            for (int k = received + 1; k < n && tokens[k].start < tokens[received].end;) {
                Update u;
                Result r = device(json, tokens, n, k, u);
                if (r != Result::Applied && r != Result::NoRecognizedState) return r;
                if (r == Result::Applied) {
                    found = true;
                    if (pass) {
                        if (u.contact && zoneCallback_) zoneCallback_(context_, u.mapping->zone,
                            u.mapping->polarity == ContactPolarity::OneIsOpen ? u.contactValue : !u.contactValue);
                        if (u.percentage && batteryCallback_) batteryCallback_(context_, u.mapping->zone, BatteryKind::Percentage, u.percentageValue);
                        if (u.voltage && batteryCallback_) batteryCallback_(context_, u.mapping->zone, BatteryKind::Voltage, u.voltageValue);
                    }
                }
                k = next(tokens, n, k + 1);
            }
        }
        return found ? Result::Applied : Result::NoRecognizedState;
    }
};
} // namespace alarm_zigbee
