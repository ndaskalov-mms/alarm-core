#pragma once
#include <stdio.h>
#include <string.h>

typedef unsigned char byte;

// global storage definitions
char prnBuf[1024];
char token[256];
char jsonBuffer[32768];
char tempJsonBuf[8192];         // used for publishing MQTT messages

#include "alarm-core-config.h"
#include "src/alarm-core-debug.h"
#include "alarm-FS-wrapper.h"
#include "alarm-core.h"
#include "src/alarm-core-JSON.h"
#include "src/alarm-core-printer.h"// Include the new header-only parser
#include "alarm-core-mqtt.h"
//#include "..\esp-json-parser\include\json_parser-code.h"
#include "alarm-core-public-defs.h"
#include "zbt-adapter.h"

inline void debugPrinter(const char* message, size_t length) {
    printf("[DEBUG] %.*s\n", (int)length, message);
}

// -------------------- APP CONFIG (loaded from alarm-app-config.json) --------------------

// Fixed bootstrap path: this one filename cannot itself be configurable,
// since it's needed to find the configuration that would configure it.
#define APP_CONFIG_FNAME "/alarm-app-config.json"

//// JSON tags for alarm-app-config.json (top-level, flat object)
//#define JSON_TAG_MQTT_SERVER          "mqttServer"
//#define JSON_TAG_MQTT_PORT            "mqttPort"
//#define JSON_TAG_MQTT_USER            "mqttUser"
//#define JSON_TAG_MQTT_PASSWORD        "mqttPassword"
//#define JSON_TAG_MQTT_CLIENT_ID       "mqttClientId"
//#define JSON_TAG_WLAN_SSID            "WLAN_ssid"
//#define JSON_TAG_WLAN_PWD             "WLAN_pwd"
//#define JSON_TAG_MASTER_DATA_PREFIX   "masterDataPrefix"
//#define JSON_TAG_JSON_CONFIG_FNAME    "jsonConfigFname"
//
//#define JSON_TAG_LOG_LEVEL               "logLevel"
//#define JSON_TAG_MQTT_RECONNECT_MS       "mqttReconnectIntervalMs"
//#define JSON_TAG_WIFI_RETRY_MS           "wifiRetryIntervalMs"
//#define JSON_TAG_MQTT_KEEPALIVE          "mqttKeepAliveInterval"
//#define JSON_TAG_MQTT_BUFFER_SIZE        "mqttBufferSize"
//#define JSON_TAG_MQTT_QOS                "mqttQos"
//#define JSON_TAG_CSV_CONFIG_FNAME        "csvConfigFname"
//#define JSON_TAG_MQTT_TEST_VECTORS_FNAME "jsonMqttTestVectorsFname"
//
//// Second level (topic prefix + TLS) - see design notes, not yet fully wired in
//#define JSON_TAG_MQTT_TOPIC_PREFIX  "mqttTopicPrefix"
//.#define JSON_TAG_MQTT_USE_TLS       "mqttUseTLS"
//.#define JSON_TAG_MQTT_CA_CERT_PATH  "mqttCaCertPath"

struct AppConfig {
    char mqttServer[64]            = { 0 };
    int  mqttPort                  = 1883;
    char mqttUser[32]              = { 0 };
    char mqttPassword[32]          = { 0 };
    char mqttClientId[32]          = { 0 };
    char WLAN_ssid[32]             = { 0 };
    char WLAN_pwd[64]              = { 0 };
    char masterDataPrefix[64]      = { 0 };
    char jsonConfigFname[64]       = { 0 };

    int  logLevel                     = LOG_ERR_DEBUG;
    uint32_t mqttReconnectIntervalMs  = 3000;
    uint32_t wifiRetryIntervalMs      = 10000;
    int  mqttKeepAliveInterval        = 20;
    int  mqttBufferSize               = 1024;
    int  mqttQos                      = 1;
    char csvConfigFname[64]           = { 0 };
    char jsonMqttTestVectorsFname[64] = { 0 };

    char mqttTopicPrefix[32] = "/alarm";   // default matches current hardcoded MQTT_TOPIC_PREFIX
    bool mqttUseTLS          = false;
    char mqttCaCertPath[64]  = { 0 };

    char mqttLwtTopic[64]       = { 0 };      // e.g. "/alarm/device1/status"
    char mqttOnlinePayload[16]  = "online";
    char mqttOfflinePayload[16] = "offline";
    int  mqttLwtQos             = 1;          // 0..2
    bool mqttLwtRetain          = true;

    bool loaded = false;
};

AppConfig g_appConfig;

// Helpers: read an optional field, keep existing default if missing/invalid
static inline void getOptString(jparse_ctx_t* jctx, const char* tag, char* dest, int size) {
    json_obj_get_string(jctx, tag, dest, size);  // leaves dest untouched (its default) on failure
}
static inline void getOptInt(jparse_ctx_t* jctx, const char* tag, int* dest) {
    int tmp;
    if (json_obj_get_int(jctx, tag, &tmp) == OS_SUCCESS) *dest = tmp;
}
static inline void getOptUInt32(jparse_ctx_t* jctx, const char* tag, uint32_t* dest) {
    int tmp;
    if (json_obj_get_int(jctx, tag, &tmp) == OS_SUCCESS && tmp >= 0) *dest = (uint32_t)tmp;
}
static inline void getOptBool(jparse_ctx_t* jctx, const char* tag, bool* dest) {
    bool tmp;
    if (json_obj_get_bool(jctx, tag, &tmp) == OS_SUCCESS) *dest = tmp;
}

// Loads and parses APP_CONFIG_FNAME into g_appConfig. Must be called once,
// early in alarm_setup() (before WiFi connect / MQTT init / alarm config load).
inline bool loadAppConfig() {
    static char buf[1536];

    LOG_INFO("Loading app config from %s\n", APP_CONFIG_FNAME);

    int len = loadConfig(APP_CONFIG_FNAME, (byte*)buf, sizeof(buf));
    if (len <= 0) {
        LOG_CRITICAL("Failed to read app config file %s\n", APP_CONFIG_FNAME);
        return false;
    }

    jparse_ctx_t jctx;
    if (json_parse_start(&jctx, buf, len) != OS_SUCCESS) {
        LOG_CRITICAL("Failed to parse app config JSON\n");
        return false;
    }

    // Required fields: fail the whole load if any of these are missing
    bool ok = true;
    ok &= (json_obj_get_string(&jctx, JSON_TAG_MQTT_SERVER, g_appConfig.mqttServer, sizeof(g_appConfig.mqttServer)) == OS_SUCCESS);
    ok &= (json_obj_get_int(&jctx, JSON_TAG_MQTT_PORT, &g_appConfig.mqttPort) == OS_SUCCESS);
    ok &= (json_obj_get_string(&jctx, JSON_TAG_MQTT_USER, g_appConfig.mqttUser, sizeof(g_appConfig.mqttUser)) == OS_SUCCESS);
    ok &= (json_obj_get_string(&jctx, JSON_TAG_MQTT_PASSWORD, g_appConfig.mqttPassword, sizeof(g_appConfig.mqttPassword)) == OS_SUCCESS);
    ok &= (json_obj_get_string(&jctx, JSON_TAG_MQTT_CLIENT_ID, g_appConfig.mqttClientId, sizeof(g_appConfig.mqttClientId)) == OS_SUCCESS);
    ok &= (json_obj_get_string(&jctx, JSON_TAG_WLAN_SSID, g_appConfig.WLAN_ssid, sizeof(g_appConfig.WLAN_ssid)) == OS_SUCCESS);
    ok &= (json_obj_get_string(&jctx, JSON_TAG_WLAN_PWD, g_appConfig.WLAN_pwd, sizeof(g_appConfig.WLAN_pwd)) == OS_SUCCESS);
    ok &= (json_obj_get_string(&jctx, JSON_TAG_MASTER_DATA_PREFIX, g_appConfig.masterDataPrefix, sizeof(g_appConfig.masterDataPrefix)) == OS_SUCCESS);
    ok &= (json_obj_get_string(&jctx, JSON_TAG_JSON_CONFIG_FNAME, g_appConfig.jsonConfigFname, sizeof(g_appConfig.jsonConfigFname)) == OS_SUCCESS);

    if (!ok) {
        LOG_CRITICAL("One or more required fields missing/invalid in app config JSON\n");
        json_parse_end(&jctx);
        return false;
    }

    // Optional fields: fall back to the struct's compiled-in defaults if absent
    getOptInt(&jctx, JSON_TAG_LOG_LEVEL, &g_appConfig.logLevel);
    getOptUInt32(&jctx, JSON_TAG_MQTT_RECONNECT_MS, &g_appConfig.mqttReconnectIntervalMs);
    getOptUInt32(&jctx, JSON_TAG_WIFI_RETRY_MS, &g_appConfig.wifiRetryIntervalMs);
    getOptInt(&jctx, JSON_TAG_MQTT_KEEPALIVE, &g_appConfig.mqttKeepAliveInterval);
    getOptInt(&jctx, JSON_TAG_MQTT_BUFFER_SIZE, &g_appConfig.mqttBufferSize);
    getOptInt(&jctx, JSON_TAG_MQTT_QOS, &g_appConfig.mqttQos);
    getOptString(&jctx, JSON_TAG_CSV_CONFIG_FNAME, g_appConfig.csvConfigFname, sizeof(g_appConfig.csvConfigFname));
    getOptString(&jctx, JSON_TAG_MQTT_TEST_VECTORS_FNAME, g_appConfig.jsonMqttTestVectorsFname, sizeof(g_appConfig.jsonMqttTestVectorsFname));

    getOptString(&jctx, JSON_TAG_MQTT_TOPIC_PREFIX, g_appConfig.mqttTopicPrefix, sizeof(g_appConfig.mqttTopicPrefix));
    getOptBool(&jctx, JSON_TAG_MQTT_USE_TLS, &g_appConfig.mqttUseTLS);
    getOptString(&jctx, JSON_TAG_MQTT_CA_CERT_PATH, g_appConfig.mqttCaCertPath, sizeof(g_appConfig.mqttCaCertPath));

    getOptString(&jctx, JSON_TAG_MQTT_LWT_TOPIC, g_appConfig.mqttLwtTopic, sizeof(g_appConfig.mqttLwtTopic));
    getOptString(&jctx, JSON_TAG_MQTT_ONLINE_PAYLOAD, g_appConfig.mqttOnlinePayload, sizeof(g_appConfig.mqttOnlinePayload));
    getOptString(&jctx, JSON_TAG_MQTT_OFFLINE_PAYLOAD, g_appConfig.mqttOfflinePayload, sizeof(g_appConfig.mqttOfflinePayload));
    getOptInt(&jctx, JSON_TAG_MQTT_LWT_QOS, &g_appConfig.mqttLwtQos);
    getOptBool(&jctx, JSON_TAG_MQTT_LWT_RETAIN, &g_appConfig.mqttLwtRetain);

    json_parse_end(&jctx);

    g_appConfig.loaded = true;
    LOG_INFO("App config loaded: mqttServer=%s:%d, clientId=%s, logLevel=%d, topicPrefix=%s, TLS=%s\n",
        g_appConfig.mqttServer, g_appConfig.mqttPort, g_appConfig.mqttClientId,
        g_appConfig.logLevel, g_appConfig.mqttTopicPrefix, g_appConfig.mqttUseTLS ? "yes" : "no");
    return true;
}

// One Zigbee sensor extension per zone, indexed by zone database index.
ZbTsensor zbtSensors[MAX_ALARM_ZONES];

// instance of the Alarm class
Alarm my_alarm;
alarmPrinter m_printer(my_alarm);
alarmJSON parser(my_alarm, m_printer);
MqttProcessor myMqttProcessor(parser, my_alarm);

// global/static
mqttContext g_mqttCtx;

// Wrapper to allow calling into myMqttProcessor without exposing MqttProcessor's
// full definition to translation units that don't need it (e.g. alarm-core-tests.h)
bool dispatchMqttTestMessage(const char* topic, const char* payload, size_t length) {
    return myMqttProcessor.processIncomingMQTTmsg(topic, payload, length);
}

int alarm_setup() {
    LOG_DEBUG("Starting Alarm Core setup.\n");

    for (int i = 0; i < MAX_ALARM_ZONES; ++i)
        zbtInit(&zbtSensors[i]);

    if (!loadAppConfig()) {
        printf("Failed to load app config, aborting setup\n");
        return -1;
    }
    SetLogLevel((LogLevel_t)g_appConfig.logLevel);

    my_alarm.setDebugCallback(GlobalDebugLogger);
    my_alarm.debugCallback(LOG_ERR_OK, "test\n");

    if (!loadConfig(g_appConfig.jsonConfigFname, (byte*)jsonBuffer, sizeof(jsonBuffer))) {
        printf("Failed to load config file\n");
        return -1;
    }

    if (parser.processConfigJsonPld(jsonBuffer, strlen(jsonBuffer))) {
        printf("Failed to parse config JSON\n");
        return -1;
    }
    m_printer.printAlarmOptions();
    m_printer.printAlarmPartitions(0, MAX_PARTITION);
    m_printer.printAlarmZones(0, MAX_ALARM_ZONES);
    m_printer.printAlarmPgms(0, MAX_ALARM_PGM);

    char zoneStatusJson[256];
    if (parser.buildZoneStatusJson(0, zoneStatusJson, sizeof(zoneStatusJson))) {
        printf("Zone status JSON: %s\n", zoneStatusJson);
    }
    // MQTT

    MQTT_INIT(
        g_mqttCtx, myMqttProcessor,
        g_appConfig.mqttServer,
        g_appConfig.mqttClientId,
        g_appConfig.mqttUser,
        g_appConfig.mqttPassword,
        g_appConfig.mqttLwtTopic,
        g_appConfig.mqttOnlinePayload,
        g_appConfig.mqttOfflinePayload,
        g_appConfig.mqttLwtQos,
        g_appConfig.mqttLwtRetain
    );

    return 0;
}

