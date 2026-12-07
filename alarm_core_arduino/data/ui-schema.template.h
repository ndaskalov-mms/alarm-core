// ui-schema.template.h
//
// Preprocessed on the PC to generate ui-schema.json (see gen-ui-schema.ps1
// under alarm-core\generate-web-content\). JSON keys/enum values come from
// alarm-core-public-defs.h string #defines; numeric limits (name length,
// partition/zone/pgm/keyswitch counts) come from alarm-core-internal-defs.h
// so the UI schema stays in sync with the firmware's actual constraints.
//
// Run through a plain C preprocessor, e.g.:
//   cl /EP /TC ui-schema.template.h > ui-schema.json
//   gcc -E -P -x c ui-schema.template.h -o ui-schema.json

#include "../../alarm-core-public-defs.h"
#include "../../src/alarm-core-internal-defs.h"

{
    "limits": {
        "maxRecords": {
            "zones"      : MAX_ALARM_ZONES,
                "partitions" : MAX_PARTITION,
                "pgms" : MAX_ALARM_PGM,
                "keyswitches" : MAX_KEYSW_CNT
        },
            "nameLen"      : NAME_LEN,
            "maxFollowPart" : MAX_FOLLOW_PART
    },

        "zones": {
    ZN_NAME_KEY_STR: { "label": "Zone name", "type" : "string", "maxLength" : NAME_LEN },
        ZN_TYPE_KEY_STR : { "label": "Zone type", "type" : "enum", "values" : [
            ZONE_DISABLED_VAL_STR, INSTANT_VAL_STR, ENTRY_DELAY1_VAL_STR, ENTRY_DELAY2_VAL_STR,
            FOLLOW_VAL_STR, STAY_DLY1_VAL_STR, STAY_DLY2_ANTI_MASK_VAL_STR, H24_BUZZER_VAL_STR,
            H24_BURGLAR_VAL_STR, H24_HOLDUP_VAL_STR, H24_GAS_VAL_STR, H24_HEAT_VAL_STR,
            H24_WATER_VAL_STR, H24_FREEZE_VAL_STR, H24_FIRE_DELAYED_VAL_STR, H24_FIRE_STANDARD_VAL_STR
        ] },
        ZN_PRT_KEY_STR : { "label": "Partition", "type" : "number", "min" : 1, "max" : MAX_PARTITION },
        ZN_BRD_ID_KEY_STR : { "label": "Board ID", "type" : "number", "min" : 0, "max" : 255 },
        ZN_ID_KEY_STR : { "label": "Zone ID", "type" : "number", "min" : 0, "max" : MAX_ALARM_ZONES, "readonly" : true  },
        ZN_ALARM_KEY_STR : { "label": "Alarm type", "type" : "enum", "values" : [
            STEADY_ALARM_VAL_STR, SILENT_ALARM_VAL_STR, PULSED_ALARM_VAL_STR, REPORT_ALARM_VAL_STR
        ] },
        ZN_SHD_EN_KEY_STR : { "label": "Shutdown enabled", "type" : "boolean" },
        ZN_BYP_EN_KEY_STR : { "label": "Bypass enabled", "type" : "boolean" },
        ZN_STAY_KEY_STR : { "label": "Stay zone", "type" : "boolean" },
        ZN_FORCE_EN_KEY_STR : { "label": "Force enabled", "type" : "boolean" },
        ZN_INTEL_KEY_STR : { "label": "Intelligent zone", "type" : "boolean" },
        ZN_DLYTRM_KEY_STR : { "label": "Delay termination", "type" : "boolean" },
        ZN_TMPR_GLB_KEY_STR : { "label": "Global tamper", "type" : "boolean" },
        ZN_TMPR_OPT_KEY_STR : { "label": "Tamper option", "type" : "enum", "values" : [
            LINE_ERR_OPT_DISABLED_VAL_STR, LINE_ERR_OPT_TROUBLE_ONLY_VAL_STR,
            LINE_ERR_OPT_ALARM_WHEN_ARMED_VAL_STR, LINE_ERR_OPT_ALARM_ONLY_VAL_STR
        ] },
        ZN_AMSK_GLB_KEY_STR : { "label": "Global anti-mask", "type" : "boolean" },
        ZN_AMSK_OPT_KEY_STR : { "label": "Anti-mask option", "type" : "enum", "values" : [
            LINE_ERR_OPT_DISABLED_VAL_STR, LINE_ERR_OPT_TROUBLE_ONLY_VAL_STR,
            LINE_ERR_OPT_ALARM_WHEN_ARMED_VAL_STR, LINE_ERR_OPT_ALARM_ONLY_VAL_STR
        ] }
    },

        "partitions": {
    PT_NAME_KEY_STR: { "label": "Partition name", "type" : "string", "maxLength" : NAME_LEN },
        PT_IDX_KEY_STR : { "label": "Partition index", "type" : "number", "min" : 1, "max" : MAX_PARTITION, "readonly" : true },
        PT_VALID_KEY_STR : { "label": "Valid", "type" : "boolean" },
        PT_FORCE_ON_REG_ARM_KEY_STR : { "label": "Force on regular arm", "type" : "boolean" },
        PT_FORCE_ON_STAY_ARM_KEY_STR : { "label": "Force on stay arm", "type" : "boolean" },
        PT_ED2_FOLLOW_KEY_STR : { "label": "Entry delay 2 zone follow", "type" : "boolean" },
        PT_ALRM_OUT_EN_KEY_STR : { "label": "Alarm output enabled", "type" : "boolean" },
        PT_ALRM_LENGHT_KEY_STR : { "label": "Alarm time (s)", "type" : "number", "min" : 1, "max" : 255 },
        PT_NO_CUT_ON_FIRE_KEY_STR : { "label": "Do not cut on fire", "type" : "boolean" },
        PT_ALARM_RECYC_TIME_KEY_STR : { "label": "Alarm recovery time (s)", "type" : "number", "min" : 1, "max" : 255 },
        PT_ED1_INTERVAL_KEY_STR : { "label": "Entry delay 1 interval (s)", "type" : "number", "min" : 1, "max" : 255 },
        PT_ED2_INTERVAL_KEY_STR : { "label": "Entry delay 2 interval (s)", "type" : "number", "min" : 1, "max" : 255 },
        PT_EXIT_DLY_KEY_STR : { "label": "Exit delay (s)", "type" : "number", "min" : 1, "max" : 255 },
        PT_FOLLOW_1_KEY_STR : { "label": "Follow zone 1", "type" : "number", "min" : 0, "max" : MAX_FOLLOW_PART },
        PT_FOLLOW_2_KEY_STR : { "label": "Follow zone 2", "type" : "number", "min" : 0, "max" : MAX_FOLLOW_PART },
        PT_FOLLOW_3_KEY_STR : { "label": "Follow zone 3", "type" : "number", "min" : 0, "max" : MAX_FOLLOW_PART },
        PT_FOLLOW_4_KEY_STR : { "label": "Follow zone 4", "type" : "number", "min" : 0, "max" : MAX_FOLLOW_PART },
        PT_FOLLOW_5_KEY_STR : { "label": "Follow zone 5", "type" : "number", "min" : 0, "max" : MAX_FOLLOW_PART },
        PT_FOLLOW_6_KEY_STR : { "label": "Follow zone 6", "type" : "number", "min" : 0, "max" : MAX_FOLLOW_PART },
        PT_FOLLOW_7_KEY_STR : { "label": "Follow zone 7", "type" : "number", "min" : 0, "max" : MAX_FOLLOW_PART },
        PT_FOLLOW_8_KEY_STR : { "label": "Follow zone 8", "type" : "number", "min" : 0, "max" : MAX_FOLLOW_PART }
    },

        "pgms": {
    PGM_NAME_KEY_STR: { "label": "Output name", "type" : "string", "maxLength" : NAME_LEN },
        PGM_BRD_ID_KEY_STR : { "label": "Board ID", "type" : "number", "min" : 0, "max" : 255 },
        PGM_ID_KEY_STR : { "label": "Output ID", "type" : "number", "min" : 0, "max" : MAX_ALARM_PGM },
        PGM_PULSE_LEN_KEY_STR : { "label": "Pulse length (s)", "type" : "number", "min" : 0, "max" : 255 },
        PGM_VALID_KEY_STR : { "label": "Valid", "type" : "boolean" }
    },

        "globalOptions": {
    GO_MAX_SLAVES_KEY_STR: { "label": "Max slave boards", "type" : "number", "min" : 0, "max" : 255 },
        GO_RESTR_SPRVS_LOSS_KEY_STR : { "label": "Restrict on supervision loss", "type" : "boolean" },
        GO_RESTR_TAMPER_KEY_STR : { "label": "Restrict on tamper", "type" : "boolean" },
        GO_RESTR_AC_FAIL_KEY_STR : { "label": "Restrict on AC fail", "type" : "boolean" },
        GO_RESTR_BAT_FAIL_KEY_STR : { "label": "Restrict on battery fail", "type" : "boolean" },
        GO_RESTR_BELL_KEY_STR : { "label": "Restrict on bell fail", "type" : "boolean" },
        GO_RESTR_BOARD_FAIL_KEY_STR : { "label": "Restrict on board fail", "type" : "boolean" },
        GO_RESTR_AMASK_KEY_STR : { "label": "Restrict on anti-mask", "type" : "boolean" },
        GO_TROUBLE_LATCH_KEY_STR : { "label": "Trouble latch", "type" : "boolean" },
        GO_TAMPER_BPS_OPT_KEY_STR : { "label": "Tamper bypass option", "type" : "boolean" },
        GO_TAMPER_OPTS_KEY_STR : { "label": "Tamper option", "type" : "enum", "values" : [
            LINE_ERR_OPT_DISABLED_VAL_STR, LINE_ERR_OPT_TROUBLE_ONLY_VAL_STR,
            LINE_ERR_OPT_ALARM_WHEN_ARMED_VAL_STR, LINE_ERR_OPT_ALARM_ONLY_VAL_STR
        ] },
        GO_AMASK_OPTS_KEY_STR : { "label": "Anti-mask option", "type" : "enum", "values" : [
            LINE_ERR_OPT_DISABLED_VAL_STR, LINE_ERR_OPT_TROUBLE_ONLY_VAL_STR,
            LINE_ERR_OPT_ALARM_WHEN_ARMED_VAL_STR, LINE_ERR_OPT_ALARM_ONLY_VAL_STR
        ] },
        GO_RF_SPRVS_OPT_KEY_STR : { "label": "RF supervision option", "type" : "enum", "values" : [
            LINE_ERR_OPT_DISABLED_VAL_STR, LINE_ERR_OPT_TROUBLE_ONLY_VAL_STR,
            LINE_ERR_OPT_ALARM_WHEN_ARMED_VAL_STR, LINE_ERR_OPT_ALARM_ONLY_VAL_STR
        ] },
        "SprvsLoss" : { "label": "Supervision loss count", "type" : "number", "min" : 0, "max" : 255, "readonly" : true },
        "ACfail" : { "label": "AC fail count", "type" : "number", "min" : 0, "max" : 255, "readonly" : true },
        "BatFail" : { "label": "Battery fail count", "type" : "number", "min" : 0, "max" : 255, "readonly" : true },
        "BellFail" : { "label": "Bell fail count", "type" : "number", "min" : 0, "max" : 255, "readonly" : true },
        "BrdFail" : { "label": "Board fail count", "type" : "number", "min" : 0, "max" : 255, "readonly" : true }
    },

        // NOTE: no firmware #defines exist yet for keyswitch JSON keys/values.
        // Numeric limits reuse internal defs (NAME_LEN, MAX_ALARM_ZONES) where applicable.
        "keyswitches": {
        "kswName"  : { "label": "Keyswitch name", "type" : "string", "maxLength" : NAME_LEN },
            "partition" : { "label": "Partition", "type" : "number", "min" : 0, "max" : MAX_PARTITION },
            "type" : { "label": "Type", "type" : "enum", "values" : ["MAINTAINED", "MOMENTARY"] },
            "action" : { "label": "Action", "type" : "enum", "values" : [
                "DISARM_ONLY", "STAY_INSTANT_DISARM_ONLY", "ARM_ONLY", "REGULAR_ARM_ONLY",
                "STAY_ARM_ONLY", "FORCE_ARM_ONLY", "INSTANT_ARM_ONLY"
            ] },
            "boardID" : { "label": "Board ID", "type" : "number", "min" : 0, "max" : 255 },
            "zoneID" : { "label": "Zone ID", "type" : "number", "min" : 0, "max" : MAX_ALARM_ZONES, "readonly" : true }
    },

        // appSettings field keys come from alarm-core-public-defs.h JSON_TAG_* defines
        // (app-config section). maxLength values reflect AppConfig struct char[] sizes
        // defined in alarm-core-app.h.
        "appSettings": {
    JSON_TAG_MQTT_SERVER: { "label": "MQTT server", "type" : "string", "maxLength" : 64 },
        JSON_TAG_MQTT_PORT : { "label": "MQTT port", "type" : "number", "min" : 1, "max" : 65535 },
        JSON_TAG_MQTT_USER : { "label": "MQTT username", "type" : "string", "maxLength" : 32 },
        JSON_TAG_MQTT_PASSWORD : { "label": "MQTT password", "type" : "password", "maxLength" : 32 },
        JSON_TAG_MQTT_CLIENT_ID : { "label": "MQTT client ID", "type" : "string", "maxLength" : 32 },
        JSON_TAG_WLAN_SSID : { "label": "Wi-Fi SSID", "type" : "string", "maxLength" : 32 },
        JSON_TAG_WLAN_PWD : { "label": "Wi-Fi password", "type" : "password", "maxLength" : 64 },
        JSON_TAG_MASTER_DATA_PREFIX : { "label": "Master data prefix", "type" : "string", "maxLength" : 64 },
        JSON_TAG_JSON_CONFIG_FNAME : { "label": "Alarm JSON filename", "type" : "string", "maxLength" : 64 },

        JSON_TAG_LOG_LEVEL : { "label": "Log level", "type" : "number", "min" : 0, "max" : 5 },
        JSON_TAG_MQTT_RECONNECT_MS : { "label": "MQTT reconnect interval (ms)", "type" : "number", "min" : 0, "max" : 4294967295 },
        JSON_TAG_WIFI_RETRY_MS : { "label": "Wi-Fi retry interval (ms)", "type" : "number", "min" : 0, "max" : 4294967295 },
        JSON_TAG_MQTT_KEEPALIVE : { "label": "MQTT keep-alive interval (s)", "type" : "number", "min" : 0, "max" : 65535 },
        JSON_TAG_MQTT_BUFFER_SIZE : { "label": "MQTT buffer size", "type" : "number", "min" : 0, "max" : 65535 },
        JSON_TAG_MQTT_QOS : { "label": "MQTT QoS", "type" : "enum", "values" : [0, 1, 2] },
        JSON_TAG_CSV_CONFIG_FNAME : { "label": "CSV configuration filename", "type" : "string", "maxLength" : 64, "hidden" : true },
        JSON_TAG_MQTT_TEST_VECTORS_FNAME : { "label": "MQTT test vectors filename", "type" : "string", "maxLength" : 64 },

        JSON_TAG_MQTT_TOPIC_PREFIX : { "label": "MQTT topic prefix", "type" : "string", "maxLength" : 32, "default" : "/alarm" },
        JSON_TAG_MQTT_USE_TLS : { "label": "Use MQTT TLS", "type" : "boolean" },
        JSON_TAG_MQTT_CA_CERT_PATH : { "label": "CA certificate path", "type" : "string", "maxLength" : 64 },

        JSON_TAG_MQTT_LWT_TOPIC : { "label": "MQTT LWT topic", "type" : "string", "maxLength" : 64, "default" : "/alarm/status" },
        JSON_TAG_MQTT_ONLINE_PAYLOAD : { "label": "MQTT online payload", "type" : "string", "maxLength" : 16, "default" : "online" },
        JSON_TAG_MQTT_OFFLINE_PAYLOAD : { "label": "MQTT offline payload", "type" : "string", "maxLength" : 16, "default" : "offline" },
        JSON_TAG_MQTT_LWT_QOS : { "label": "MQTT LWT QoS", "type" : "enum", "values" : [0, 1, 2], "default" : 1 },
        JSON_TAG_MQTT_LWT_RETAIN : { "label": "MQTT LWT retain", "type" : "boolean", "default" : true }
    }
}