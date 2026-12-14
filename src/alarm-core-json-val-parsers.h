// file: my_alarm-core-json-val-parsers.h
#pragma once
#define _CRT_SECURE_NO_WARNINGS
extern char token[256];

//#define CSV_COMMENT_CHAR '#'

//
#ifdef ARDUINO
#define _itoa itoa
#define _stricmp strcasecmp // Correct mapping for case-insensitive comparison
#endif

// ??????Str2val arrays contain list of all possible values which can be present in the config file cells different digit or true/false bool
//  the token read from parser when parsing the config file is string compared to match and corresponding integer value is retrieved
//
struct valStr2int {
    char    valStr[NAME_LEN];
    int     val;
};
/**
 * @brief   Arrays with string and int mapping of all possible content of the zone DATA lines which can be present in the config file cells different digit or true/false bool
 *          Used to map int value to string when parsing/printing configs
 */
static struct valStr2int zoneTypeInt2Str[] = {
{ZONE_DISABLED_VAL_STR			, ZONE_DISABLED},
{INSTANT_VAL_STR				, INSTANT},
{ENTRY_DELAY1_VAL_STR			, ENTRY_DELAY1},
{ENTRY_DELAY2_VAL_STR			, ENTRY_DELAY2},
{FOLLOW_VAL_STR					, FOLLOW},
{STAY_DLY1_VAL_STR			    , STAY_DELAY1},
{STAY_DLY2_ANTI_MASK_VAL_STR	, STAY_DELAY2_ANTI_MASK},
{H24_BUZZER_VAL_STR				, H24_BUZZER},
{H24_BURGLAR_VAL_STR			, H24_BURGLAR},
{H24_HOLDUP_VAL_STR				, H24_HOLDUP},
{H24_GAS_VAL_STR				, H24_GAS},
{H24_HEAT_VAL_STR				, H24_HEAT},
{H24_WATER_VAL_STR				, H24_WATER},
{H24_FREEZE_VAL_STR				, H24_FREEZE},
{H24_FIRE_DELAYED_VAL_STR		, H24_FIRE_DELAYED},
{H24_FIRE_STANDARD_VAL_STR		, H24_FIRE_STANDARD}
};
#define ZONE_TYPES_CNT (sizeof(zoneTypeInt2Str)/sizeof(struct valStr2int))
//
// partition commands integer mapping, defined in enum  ARM_METHODS_t
static struct valStr2int partitionCmdsInt2Str[] = {
{PT_DISARM_VAL_STR		,	DISARM      },
{PT_REG_ARM_VAL_STR		,	REGULAR_ARM },
{PT_FORCE_ARM_VAL_STR	,	FORCE_ARM   },
{PT_STAY_ARM_VAL_STR	,	INSTANT_ARM },
{PT_INSTANT_ARM_VAL_STR	,	STAY_ARM    }
};
#define PARTITION_CMDS_CNT (sizeof(partitionCmdsInt2Str)/sizeof(struct valStr2int))
//
// zone my_alarm types string to int mapping, defined in ALARM_TYPES_t
static struct valStr2int alarmTypeStr2int[] = { 
{STEADY_ALARM_VAL_STR	        , STEADY_ALARM},
{SILENT_ALARM_VAL_STR	        , SILENT_ALARM},
{PULSED_ALARM_VAL_STR	        , PULSED_ALARM},
{REPORT_ALARM_VAL_STR	        , REPORT_ALARM}
};
#define ALARMS_TITLE_CNT (sizeof(alarmTypeStr2int)/sizeof(struct valStr2int))
//
// zone line error options string to int mapping
static struct valStr2int lineErrStr2int[] = { 
{LINE_ERR_OPT_DISABLED_VAL_STR			    , LINE_ERR_OPT_DISABLED },
{LINE_ERR_OPT_TROUBLE_ONLY_VAL_STR		    , LINE_ERR_OPT_TROUBLE_ONLY},
{LINE_ERR_OPT_ALARM_WHEN_ARMED_VAL_STR	    , LINE_ERR_OPT_ALARM_WHEN_ARMED},
{LINE_ERR_OPT_ALARM_ONLY_VAL_STR		    , LINE_ERR_OPT_ALARM} };
//
#define ERRORS_TITLE_CNT (sizeof(lineErrStr2int)/sizeof(struct valStr2int))
//
static struct valStr2int pgmOutStr2int[] = {
    {PGM_ON_TTL                             , PGM_ON},
    {PGM_OFF_TTL                            , PGM_OFF},
    {PGM_PULSE_TTL                          , PGM_PULSE}
};
#define PGM_OUT_VALUES_CNT (sizeof(pgmOutStr2int)/sizeof(struct valStr2int))
//
// Family of peek/poke functions to store values read from config file to provided offset
// the offset points into corresponding struct field of the corresponding database (pgmDB[board][pgm], zonesDB[board][zone]...
// 

/**
 * @brief           Function to write string to memory
 * @param basePtr   Memory start
 * @param offset    Memory offset
 * @param len       Len of bytes to be written
 * @param token     String to be written
 * @return          Always true
*/
static int pokeString(byte* basePtr, int offset, int len, const parsedValue* token) {
    //strncpy((&((char*)basePtr)[offset]), token, len);
    if(len > NAME_LEN - 1)  // to avoid overflow of the target field
		len = NAME_LEN - 1;
    snprintf((char*)basePtr + offset, len, "%s", token->s);
    return true;
}

/**
 * @brief           Function to calc pointer used to read string from memory
 * @param basePtr   Memory start
 * @param offset    Memory offset
 * @param len       Not used
 * @return          pointer to string
*/
static byte* peekString(byte* basePtr, int offset, int len) {
    byte* ret;
    ret = &basePtr[offset];
    return ret;
}

/**
 * @brief           Function to write boolean val to memory
 * @param basePtr   Memory start
 * @param offset    Memory offset
 * @param len       Not used
 * @param token     shall be "true" or "false"
 * @return          Always true
*/
static int pokeBool(byte* basePtr, int offset, int len, const parsedValue* token) {
    //(basePtr[offset] = !_stricmp(token, "true"));
    (basePtr[offset] = token->b);
    return true;
}

/**
 * @brief           Function to read bool value from memory
 * @param basePtr   Memory start
 * @param offset    Memory offset
 * @param len       Not used
 * @return          pointer to "true" or "false" string
*/
static byte* peekBool(byte* basePtr, int offset, int len) {
    return (byte *)(basePtr[offset]? TRUE_t : FALSE_t);
}

/**
 * @brief           Function to write byte val to memory
 * @param basePtr   Memory start
 * @param offset    Memory offset
 * @param len       Not used
 * @param token     ASCII string to be converted to unsigned byte before write
 * @return          Always true
*/
static int pokeByte(byte* basePtr, int offset, int len, const parsedValue* token) {
    //unsigned res  = (unsigned int)atoi(token);
	int res = token->i;
    if (res > 255) {
        LOG_CRITICAL("Byte value % d larger than 255. Truncated\n", res);
        res = 255;
    }
    if (res < 0) {
        LOG_CRITICAL("Byte value % d lower than 0. Truncated\n", res);
        res = 0;
	}
    basePtr[offset] = res;
    return true;
}

/**
 * @brief           Function to read byte value from memory
 * @param basePtr   Memory start
 * @param offset    Memory offset
 * @param len       Not used
 * @return          Pointer to byte value converted to ASCII string in global var token[512]
*/
static byte* peekByte(byte* basePtr, int offset, int len) {
    snprintf(token, sizeof(token), "%d", basePtr[offset]);
    //_itoa(basePtr[offset], token, 10);
    return ((byte*)&token);
}

static int pokeUint16(byte* basePtr, int offset, int len, const parsedValue* token) {
    if (token->i < 0 || token->i > UINT16_MAX) {
        LOG_ERROR("16-bit value out of range: %d\n", token->i);
        return false;
    }
    const uint16_t value = (uint16_t)token->i;
    memcpy(basePtr + offset, &value, sizeof(value));
    return true;
}

static byte* peekUint16(byte* basePtr, int offset, int len) {
    uint16_t value;
    memcpy(&value, basePtr + offset, sizeof(value));
    snprintf(token, sizeof(token), "%u", (unsigned)value);
    return (byte*)&token;
}
//
#define pokeFollow   pokeByte
#define peekFollow   peekByte

/**
 * @brief           Function to read partition number from memory
 * @param basePtr   Memory start
 * @param offset    Memory offset
 * @param len       Not used
 * @return          Pointer to partition number converted to ASCII string in global var token[512]
*/
static byte* peekPrtnNo(byte* basePtr, int offset, int len) {
    //_itoa(basePtr[offset]+1, token, 10);                            // input partitions range starts at 1, but internally starts from 0
    snprintf(token, sizeof(token), "%d", basePtr[offset] + 1);
    return ((byte*)&token);
}

/**
 * @brief           Function to write partition number val to memory
 * @param basePtr   Memory start
 * @param offset    Memory offset
 * @param len       Not used
 * @param token     ASCII string to be converted to partition number before write
 * @return          Always true
*/
static int pokePrtNo(byte* basePtr, int offset, int len, const parsedValue* token) {
    int tmp;
    tmp = (unsigned int)token->i;
    tmp--;                                                          // input partitions range starts at 1, but internally starts from 0
    if (tmp < 0 || tmp >= MAX_PARTITION) {
        LOG_CRITICAL("Follows: Partition number %d out of range\n", tmp);
        return false;
    }
    basePtr[offset] = tmp;
    return true;
}

/**
 * @brief           Function to read LINE ERROR from memory
 * @param basePtr   Memory start
 * @param offset    Memory offset
 * @param len       Not used
 * @return          Pointer to LINE ERROR converted to ASCII string in global var token[512]
*/
static byte* peekLineErr(byte* basePtr, int offset, int len) {
    int i; char* ret = NULL;
    for (i = 0; i < ERRORS_TITLE_CNT; i++) {
        if (basePtr[offset] == lineErrStr2int[i].val) {
            ret = (lineErrStr2int[i].valStr);
            //lprintf("Line error read to %s\n", ret);
            break;
        }
    }
    if (i == ERRORS_TITLE_CNT) {
        LOG_ERROR(" peekLineErr: Invalid Line error type: %d\n", basePtr[offset]);
        return NULL;
    }
    return (byte*) ret;
}

/**
 * @brief           Function to read ZONE TYPE from memory
 * @param basePtr   Memory start
 * @param offset    Memory offset
 * @param len       Not used
 * @return          Pointer to ZONE TYPE converted to ASCII string in global var token[512]
*/
static byte* peekZoneType(byte* basePtr, int offset, int len) {
    int i; char* ret = NULL;
    for (i = 0; i < ZONE_TYPES_CNT; i++) {
        if (basePtr[offset] == zoneTypeInt2Str[i].val) {
            ret = (zoneTypeInt2Str[i].valStr);
            //lprintf("Zone type read to %s\n", ret);
            break;
        }
    }
    if (i == ZONE_TYPES_CNT) {
        LOG_ERROR(" peekZoneType: Invalid zone type: %d\n", basePtr[offset]);
        return NULL;
    }
    return (byte*)ret;
}
//
// TODO - combine all patch LineError, ZoneType and AlarmType in one function
// 

/**
 * @brief           Function to write LINE ERROR val to memory
 * @param basePtr   Memory start
 * @param offset    Memory offset
 * @param len       Not used
 * @param token     ASCII string to be converted to partition number before write
 * @return          Always true
*/
static int pokeLineErr(byte* basePtr, int offset, int len, const parsedValue* token) {
    int i;
    for (i = 0; i < ERRORS_TITLE_CNT; i++) {
        if (!_stricmp(token->s, lineErrStr2int[i].valStr)) {
            basePtr[offset] = lineErrStr2int[i].val;
            //lprintf("Line err set to %s\n", errKeys[i].title);
            break;
        }
    }
    if (i == ERRORS_TITLE_CNT) {
        LOG_ERROR(" Invalid Line error opts: %s\n", token->s);
        return false;
    }
    return true;
}

/**
 * @brief           Function to write ZONE TYPE val to memory
 * @param basePtr   Memory start
 * @param offset    Memory offset
 * @param len       Not used
 * @param token     ASCII string to be converted to partition number before write
 * @return          Always true
*/
static int pokeZoneType(byte* basePtr, int offset, int len, const parsedValue* token) {
    int i;
    for (i = 0; i < ZONE_TYPES_CNT; i++) {
        if (!_stricmp(token->s, zoneTypeInt2Str[i].valStr)) {
            basePtr[offset] = zoneTypeInt2Str[i].val;
            //lprintf("Zone type set to %s\n", zoneCfgKeys[i].title);
            break;
        }
    }
    if (i == ZONE_TYPES_CNT) {
        LOG_ERROR(" Invalid Zone type: %s\n", token->s);
        return false;
    }
    return true;
}

/**
 * @brief           Function to write ALARM TYPE val to memory
 * @param basePtr   Memory start
 * @param offset    Memory offset
 * @param len       Not used
 * @param token     ASCII string to be converted to partition number before write
 * @return          Always true
*/
static int pokeAlarmType(byte* basePtr, int offset, int len, const parsedValue* token) {
    int i;
    for (i = 0; i < ALARMS_TITLE_CNT; i++) {
        if (!_stricmp(token->s, alarmTypeStr2int[i].valStr)) {
            basePtr[offset] = alarmTypeStr2int[i].val;
            //lprintf("Alarm type set to %s\n", alarmTitles[i].title);
            break;
        }
    }
    if (i == ALARMS_TITLE_CNT) {
        LOG_ERROR( "Invalid Alarm type : % s\n", token->s);
        return false;
    }
    return true;
}
/**
 * @brief           Function to read ALARM TYPE from memory
 * @param basePtr   Memory start
 * @param offset    Memory offset
 * @param len       Not used
 * @return          Pointer to ALARM TYPE converted to ASCII string in global var token[512]
*/
static byte* peekAlarmType(byte* basePtr, int offset, int len) {
    int i; char* ret = NULL;
    for (i = 0; i < ALARMS_TITLE_CNT; i++) {
        if (basePtr[offset] == alarmTypeStr2int[i].val) {
            ret = (alarmTypeStr2int[i].valStr);
            //lprintf("Alarm type read to %s\n", ret);
            break;
        }
    }
    if (i == ALARMS_TITLE_CNT) {
        LOG_ERROR(" peekAlarm: Invalid Alarm type: %d\n", basePtr[offset]);
        return NULL;
    }
    return (byte*)ret;
}

static int pokePgmOut(byte* basePtr, int offset, int len, const parsedValue* token) {
    for (size_t i = 0; i < PGM_OUT_VALUES_CNT; ++i) {
        if (!_stricmp(token->s, pgmOutStr2int[i].valStr)) {
            basePtr[offset] = pgmOutStr2int[i].val;
            return true;
        }
    }
    LOG_ERROR(" Invalid PGM output: %s\n", token->s);
    return false;
}

static byte* peekPgmOut(byte* basePtr, int offset, int len) {
    for (size_t i = 0; i < PGM_OUT_VALUES_CNT; ++i) {
        if (basePtr[offset] == pgmOutStr2int[i].val) {
            return (byte*)pgmOutStr2int[i].valStr;
        }
    }
    LOG_ERROR(" Invalid PGM output value: %u\n", basePtr[offset]);
    return NULL;
}


/**
 * @brief           Function to write COMMAND boolean val to memory
 * @param basePtr   Memory start
 * @param offset    Memory offset
 * @param len       Not used
 * @param token     shall be "true" or "false"
 * @return          Always true
*/
static int pokeCmd(byte* basePtr, int offset, int len, const parsedValue* token) {
    //(basePtr[offset] = !_stricmp(token, "true"));
    (basePtr[offset] = token->b);
    return true;
}

// Define field types enumeration
typedef enum {
    VAL_TYP_INT,
    VAL_TYP_STR,
    VAL_TYP_BOOL,
    // Add other specialized types as needed
} field_type_t;

/**
 * @brief   Describes how to access specific parameter for zone, partition, pgm, etc
*/
struct jsonKeyValProcessor {
    const char* jsonKeyStr;
    int     pos;
    byte    patchOffset;
    byte    patchLen;
    int     (*patchCallBack)(byte* basePtr, int offset, int len, const parsedValue* src);
    field_type_t fieldType;

    // parse-only ctor
    constexpr jsonKeyValProcessor(const char* key, int p, byte off, byte len,
        int (*patch)(byte*, int, int, const parsedValue*), field_type_t ft)
        : jsonKeyStr(key), pos(p), patchOffset(off), patchLen(len), patchCallBack(patch), fieldType(ft) {}

    // compatibility ctor: accepts old printer args and ignores them
    constexpr jsonKeyValProcessor(const char* key, int p, byte off, byte len,
        int (*patch)(byte*, int, int, const parsedValue*),
        byte* (*)(byte*, int, int), size_t, byte, field_type_t ft)
        : jsonKeyStr(key), pos(p), patchOffset(off), patchLen(len), patchCallBack(patch), fieldType(ft) {}
};
/**
 * @brief Zone tags.  Contains tag as a string and corresponding offset from beginnig of struct ALARM_ZONE. Used to modify tag values direct in memory.
*/
struct jsonKeyValProcessor zoneCfgKeyValProcessors[] = {
{ZN_NAME_KEY_STR,     0, offsetof(struct ALARM_ZONE, zoneName),         sizeof(((struct ALARM_ZONE*)0)->zoneName),        &pokeString   , &peekString    , 16                         , PRTCLASS_GENERAL  , VAL_TYP_STR  },
{ZN_ID_KEY_STR,       0, offsetof(struct ALARM_ZONE, zoneID),           sizeof(((struct ALARM_ZONE*)0)->zoneID),          &pokeByte     , &peekByte      , strlen(ZN_ID_KEY_STR)      , PRTCLASS_GENERAL  , VAL_TYP_INT  },
{ZN_TYPE_KEY_STR,     0, offsetof(struct ALARM_ZONE, zoneType),         sizeof(((struct ALARM_ZONE*)0)->zoneType),        &pokeZoneType , &peekZoneType  , 12                         , PRTCLASS_GENERAL  , VAL_TYP_STR  },
{ZN_PRT_KEY_STR,      0, offsetof(struct ALARM_ZONE, zonePartition),    sizeof(((struct ALARM_ZONE*)0)->zonePartition),   &pokePrtNo    , &peekPrtnNo    , strlen(ZN_PRT_KEY_STR)     , PRTCLASS_GENERAL  , VAL_TYP_INT  },
{ZN_ALARM_KEY_STR,    0, offsetof(struct ALARM_ZONE, zoneAlarmType),    sizeof(((struct ALARM_ZONE*)0)->zoneAlarmType),   &pokeAlarmType, &peekAlarmType , 8                          , PRTCLASS_GENERAL  , VAL_TYP_STR  },
{ZN_SHD_EN_KEY_STR,   0, offsetof(struct ALARM_ZONE, zoneShdwnEn),      sizeof(((struct ALARM_ZONE*)0)->zoneShdwnEn),     &pokeBool     , &peekBool      , strlen(ZN_SHD_EN_KEY_STR)  , PRTCLASS_GENERAL  , VAL_TYP_BOOL },
{ZN_BYP_EN_KEY_STR,   0, offsetof(struct ALARM_ZONE, zoneBypassEn),     sizeof(((struct ALARM_ZONE*)0)->zoneBypassEn),    &pokeBool     , &peekBool      , strlen(ZN_BYP_EN_KEY_STR)  , PRTCLASS_GENERAL  , VAL_TYP_BOOL },
{ZN_STAY_KEY_STR,     0, offsetof(struct ALARM_ZONE, zoneStayZone),     sizeof(((struct ALARM_ZONE*)0)->zoneStayZone),    &pokeBool     , &peekBool      , strlen(ZN_STAY_KEY_STR)    , PRTCLASS_GENERAL  , VAL_TYP_BOOL },
{ZN_FORCE_EN_KEY_STR, 0, offsetof(struct ALARM_ZONE, zoneForceEn),      sizeof(((struct ALARM_ZONE*)0)->zoneForceEn),     &pokeBool     , &peekBool      , strlen(ZN_FORCE_EN_KEY_STR), PRTCLASS_GENERAL  , VAL_TYP_BOOL },
{ZN_INTEL_KEY_STR,    0, offsetof(struct ALARM_ZONE, zoneIntelizone),   sizeof(((struct ALARM_ZONE*)0)->zoneIntelizone),  &pokeBool     , &peekBool      , strlen(ZN_INTEL_KEY_STR)   , PRTCLASS_GENERAL  , VAL_TYP_BOOL },
{ZN_DLYTRM_KEY_STR,   0, offsetof(struct ALARM_ZONE, delayTrm),         sizeof(((struct ALARM_ZONE*)0)->delayTrm),        &pokeBool     , &peekBool      , strlen(ZN_DLYTRM_KEY_STR)  , PRTCLASS_GENERAL  , VAL_TYP_BOOL },
{ZN_TMPR_GLB_KEY_STR, 0, offsetof(struct ALARM_ZONE, zoneTamperFpanel), sizeof(((struct ALARM_ZONE*)0)->zoneTamperFpanel),&pokeBool     , &peekBool      , strlen(ZN_TMPR_GLB_KEY_STR), PRTCLASS_LINE_ERR , VAL_TYP_BOOL },
{ZN_TMPR_OPT_KEY_STR, 0, offsetof(struct ALARM_ZONE, zoneTamperOpts),   sizeof(((struct ALARM_ZONE*)0)->zoneTamperOpts),  &pokeLineErr  , &peekLineErr   , strlen(ZN_TMPR_OPT_KEY_STR), PRTCLASS_LINE_ERR , VAL_TYP_STR  },
{ZN_AMSK_GLB_KEY_STR, 0, offsetof(struct ALARM_ZONE, zoneAmaskFpanel),  sizeof(((struct ALARM_ZONE*)0)->zoneAmaskFpanel), &pokeBool     , &peekBool      , strlen(ZN_AMSK_GLB_KEY_STR), PRTCLASS_LINE_ERR , VAL_TYP_BOOL },
{ZN_AMSK_OPT_KEY_STR, 0, offsetof(struct ALARM_ZONE, zoneAmaskOpts),    sizeof(((struct ALARM_ZONE*)0)->zoneAmaskOpts),   &pokeLineErr  , &peekLineErr   , strlen(ZN_AMSK_OPT_KEY_STR), PRTCLASS_LINE_ERR , VAL_TYP_STR  },
}; 
#define ZONE_CFG_KEYS_CNT (sizeof(zoneCfgKeyValProcessors)/sizeof(struct jsonKeyValProcessor))

struct ALARM_ZONE_CMD_t {
    char    zoneName[NAME_LEN];  // param name e.g. zone name, partition name  etc
    short   bypass, tamper, antiMask, open;
    };



// Zone control (ZN_CONTROL_KEY_STR) supported JSON values (commands)
struct jsonKeyValProcessor zoneCmdKeyValProcessors[] = {
{ZN_NAME_KEY_STR,       0, offsetof(struct ALARM_ZONE_CMD_t, zoneName),  sizeof(((struct ALARM_ZONE_CMD_t*)0)->zoneName),  &pokeString, &peekString, 16, PRTCLASS_GENERAL, VAL_TYP_STR },
{ZONE_BYPASS_VAL_STR,   0, offsetof(struct ALARM_ZONE_CMD_t, bypass),    sizeof(((struct ALARM_ZONE_CMD_t*)0)->bypass),    &pokeBool,   &peekBool,   16, PRTCLASS_GENERAL, VAL_TYP_BOOL},
{ZONE_TAMPER_VAL_STR,   0, offsetof(struct ALARM_ZONE_CMD_t, tamper),    sizeof(((struct ALARM_ZONE_CMD_t*)0)->tamper),    &pokeBool,   &peekBool,   16, PRTCLASS_GENERAL, VAL_TYP_BOOL},
{ZONE_ANTI_MSK_VAL_STR, 0, offsetof(struct ALARM_ZONE_CMD_t, antiMask),  sizeof(((struct ALARM_ZONE_CMD_t*)0)->antiMask),  &pokeBool,   &peekBool,   16, PRTCLASS_GENERAL, VAL_TYP_BOOL},
{ZONE_OPEN_VAL_STR,     0, offsetof(struct ALARM_ZONE_CMD_t, open),      sizeof(((struct ALARM_ZONE_CMD_t*)0)->open),      &pokeBool,   &peekBool,   16, PRTCLASS_GENERAL, VAL_TYP_BOOL},
};
#define ZONE_CMD_KEYS_CNT (sizeof(zoneCmdKeyValProcessors)/sizeof(struct jsonKeyValProcessor))   

struct ALARM_PARTITION_CMD_t {
    char    partitionName[NAME_LEN];  // param name e.g. zone name, partition name  etc
    char    armMethod[NAME_LEN];
};
// Partition control supported JSON values (commands)
struct jsonKeyValProcessor partitionCmdKeyValProcessors[] = {
{PT_NAME_KEY_STR,       0, offsetof(struct ALARM_PARTITION_CMD_t, partitionName),   sizeof(((struct ALARM_PARTITION_CMD_t *)0)->partitionName), &pokeString, &peekString, 16, PRTCLASS_GENERAL, VAL_TYP_STR },
{PT_ARM_METHOD_KEY_STR, 0, offsetof(struct ALARM_PARTITION_CMD_t, armMethod),       sizeof(((struct ALARM_PARTITION_CMD_t *)0)->armMethod),     &pokeString, &peekString, 16, PRTCLASS_GENERAL, VAL_TYP_STR },
};
#define PARTITION_CMD_KEYS_CNT (sizeof(partitionCmdKeyValProcessors)/sizeof(struct jsonKeyValProcessor))  

/**
 * @brief Partition tags.  Contains tag as a string and corresponding offset from beginnig of struct ALARM_PARTITION_t. Used to modify tag values direct in memory.
*/
struct jsonKeyValProcessor partitionKeyValProcessors[] = {
{PT_NAME_KEY_STR			    , 0, offsetof(struct ALARM_PARTITION_t, partitionName)     ,   sizeof(((struct ALARM_PARTITION_t*)0)->partitionName)       ,   &pokeString, &peekString  , 16                                  , PRTCLASS_GENERAL , VAL_TYP_STR    },
{PT_IDX_KEY_STR					, 0, offsetof(struct ALARM_PARTITION_t, partIdx)           ,   sizeof(((struct ALARM_PARTITION_t*)0)->partIdx)             ,   &pokePrtNo,  &peekPrtnNo  , strlen(PT_IDX_KEY_STR)              , PRTCLASS_GENERAL , VAL_TYP_INT    },
{PT_FORCE_ON_REG_ARM_KEY_STR	, 0, offsetof(struct ALARM_PARTITION_t, forceOnRegularArm) ,   sizeof(((struct ALARM_PARTITION_t*)0)->forceOnRegularArm)   ,   &pokeBool,   &peekBool    , strlen(PT_FORCE_ON_REG_ARM_KEY_STR) , PRTCLASS_GENERAL , VAL_TYP_BOOL   },
{PT_FORCE_ON_STAY_ARM_KEY_STR	, 0, offsetof(struct ALARM_PARTITION_t, forceOnStayArm)    ,   sizeof(((struct ALARM_PARTITION_t*)0)->forceOnStayArm)      ,   &pokeBool,   &peekBool    , strlen(PT_FORCE_ON_STAY_ARM_KEY_STR), PRTCLASS_GENERAL , VAL_TYP_BOOL   },
{PT_ED2_FOLLOW_KEY_STR			, 0, offsetof(struct ALARM_PARTITION_t, followEntryDelay2) ,   sizeof(((struct ALARM_PARTITION_t*)0)->followEntryDelay2)   ,   &pokeBool,   &peekBool    , strlen(PT_ED2_FOLLOW_KEY_STR)       , PRTCLASS_GENERAL , VAL_TYP_BOOL   },
{PT_ALRM_OUT_EN_KEY_STR			, 0, offsetof(struct ALARM_PARTITION_t, alarmOutputEn)     ,   sizeof(((struct ALARM_PARTITION_t*)0)->alarmOutputEn)       ,   &pokeBool,   &peekBool    , strlen(PT_ALRM_OUT_EN_KEY_STR)      , PRTCLASS_GENERAL , VAL_TYP_BOOL   },
{PT_ALRM_LENGHT_KEY_STR			, 0, offsetof(struct ALARM_PARTITION_t, alarmCutOffTime)   ,   sizeof(((struct ALARM_PARTITION_t*)0)->alarmCutOffTime)     ,   &pokeByte,   &peekByte    , strlen(PT_ALRM_LENGHT_KEY_STR)      , PRTCLASS_GENERAL , VAL_TYP_INT    },
{PT_NO_CUT_ON_FIRE_KEY_STR		, 0, offsetof(struct ALARM_PARTITION_t, noCutOffOnFire)    ,   sizeof(((struct ALARM_PARTITION_t*)0)->noCutOffOnFire)      ,   &pokeBool,   &peekBool    , strlen(PT_NO_CUT_ON_FIRE_KEY_STR)   , PRTCLASS_GENERAL , VAL_TYP_BOOL   },
{PT_ALARM_RECYC_TIME_KEY_STR	, 0, offsetof(struct ALARM_PARTITION_t, alarmRecycleTime)  ,   sizeof(((struct ALARM_PARTITION_t*)0)->alarmRecycleTime)    ,   &pokeByte,   &peekByte    , strlen(PT_ALARM_RECYC_TIME_KEY_STR) , PRTCLASS_GENERAL , VAL_TYP_INT    },
{PT_ED1_INTERVAL_KEY_STR		, 0, offsetof(struct ALARM_PARTITION_t, entryDelay1Intvl)  ,   sizeof(((struct ALARM_PARTITION_t*)0)->entryDelay1Intvl)    ,   &pokeByte,   &peekByte    , strlen(PT_ED1_INTERVAL_KEY_STR)     , PRTCLASS_GENERAL , VAL_TYP_INT    },
{PT_ED2_INTERVAL_KEY_STR		, 0, offsetof(struct ALARM_PARTITION_t, entryDelay2Intvl)  ,   sizeof(((struct ALARM_PARTITION_t*)0)->entryDelay2Intvl)    ,   &pokeByte,   &peekByte    , strlen(PT_ED2_INTERVAL_KEY_STR)     , PRTCLASS_GENERAL , VAL_TYP_INT    },
{PT_EXIT_DLY_KEY_STR			, 0, offsetof(struct ALARM_PARTITION_t, exitDelay)         ,   sizeof(((struct ALARM_PARTITION_t*)0)->exitDelay)           ,   &pokeByte,   &peekByte    , strlen(PT_EXIT_DLY_KEY_STR)         , PRTCLASS_GENERAL , VAL_TYP_INT    },
{PT_VALID_KEY_STR				, 0, offsetof(struct ALARM_PARTITION_t, valid)             ,   sizeof(((struct ALARM_PARTITION_t*)0)->valid)               ,   &pokeBool,   &peekBool    , strlen(PT_VALID_KEY_STR	)           , PRTCLASS_GENERAL , VAL_TYP_BOOL   },
{PT_FOLLOW_1_KEY_STR			, 0, offsetof(struct ALARM_PARTITION_t, follows)           ,   sizeof(byte)                                                ,   &pokeFollow, &peekFollow  , strlen(PT_FOLLOW_1_KEY_STR)         , PRTCLASS_GENERAL , VAL_TYP_INT    },
{PT_FOLLOW_2_KEY_STR			, 0, offsetof(struct ALARM_PARTITION_t, follows) + 1       ,   sizeof(byte)                                                ,   &pokeFollow, &peekFollow  , strlen(PT_FOLLOW_2_KEY_STR)         , PRTCLASS_GENERAL , VAL_TYP_INT    },
{PT_FOLLOW_3_KEY_STR			, 0, offsetof(struct ALARM_PARTITION_t, follows) + 2       ,   sizeof(byte)                                                ,   &pokeFollow, &peekFollow  , strlen(PT_FOLLOW_3_KEY_STR)         , PRTCLASS_GENERAL , VAL_TYP_INT    },
{PT_FOLLOW_4_KEY_STR			, 0, offsetof(struct ALARM_PARTITION_t, follows) + 3       ,   sizeof(byte)                                                ,   &pokeFollow, &peekFollow  , strlen(PT_FOLLOW_4_KEY_STR)         , PRTCLASS_GENERAL , VAL_TYP_INT    },
{PT_FOLLOW_5_KEY_STR			, 0, offsetof(struct ALARM_PARTITION_t, follows) + 4       ,   sizeof(byte)                                                ,   &pokeFollow, &peekFollow  , strlen(PT_FOLLOW_5_KEY_STR)         , PRTCLASS_GENERAL , VAL_TYP_INT    },
{PT_FOLLOW_6_KEY_STR			, 0, offsetof(struct ALARM_PARTITION_t, follows) + 5       ,   sizeof(byte)                                                ,   &pokeFollow, &peekFollow  , strlen(PT_FOLLOW_6_KEY_STR)         , PRTCLASS_GENERAL , VAL_TYP_INT    },
{PT_FOLLOW_7_KEY_STR			, 0, offsetof(struct ALARM_PARTITION_t, follows) + 6       ,   sizeof(byte)                                                ,   &pokeFollow, &peekFollow  , strlen(PT_FOLLOW_7_KEY_STR)         , PRTCLASS_GENERAL , VAL_TYP_INT    },
{PT_FOLLOW_8_KEY_STR			, 0, offsetof(struct ALARM_PARTITION_t, follows) + 7       ,   sizeof(byte)                                                ,   &pokeFollow, &peekFollow  , strlen(PT_FOLLOW_8_KEY_STR)         , PRTCLASS_GENERAL , VAL_TYP_INT    },
};
#define PARTITION_KEYS_CNT (sizeof(partitionKeyValProcessors)/sizeof(partitionKeyValProcessors[0]))


/**
 * @brief Global options tags Contains tag as a string and corresponding offset from beginnig of struct ALARM_GLOBAL_OPTS_t. Used to modify tag values direct in memory.
*/
struct jsonKeyValProcessor gOptsKeyValProcessors[] = {
{GO_MAX_SLAVES_KEY_STR,		 0, offsetof(struct ALARM_GLOBAL_OPTS_t, maxSlaveBrds),      sizeof(((struct ALARM_GLOBAL_OPTS_t*)0)->maxSlaveBrds),     &pokeByte,    &peekByte   , strlen(GO_MAX_SLAVES_KEY_STR),		PRTCLASS_GENERAL , VAL_TYP_INT},
{GO_RESTR_SPRVS_LOSS_KEY_STR,0, offsetof(struct ALARM_GLOBAL_OPTS_t, restrOnSprvsLoss),  sizeof(((struct ALARM_GLOBAL_OPTS_t*)0)->restrOnSprvsLoss), &pokeBool,    &peekBool   , strlen(GO_RESTR_SPRVS_LOSS_KEY_STR),  PRTCLASS_GENERAL , VAL_TYP_BOOL},
{GO_RESTR_TAMPER_KEY_STR,	 0, offsetof(struct ALARM_GLOBAL_OPTS_t, restrOnTamper),     sizeof(((struct ALARM_GLOBAL_OPTS_t*)0)->restrOnTamper),    &pokeBool,    &peekBool   , strlen(GO_RESTR_TAMPER_KEY_STR),	    PRTCLASS_GENERAL , VAL_TYP_BOOL},
{GO_RESTR_AC_FAIL_KEY_STR,	 0, offsetof(struct ALARM_GLOBAL_OPTS_t, restrOnACfail),     sizeof(((struct ALARM_GLOBAL_OPTS_t*)0)->restrOnACfail),    &pokeBool,    &peekBool   , strlen(GO_RESTR_AC_FAIL_KEY_STR),	    PRTCLASS_GENERAL , VAL_TYP_BOOL},
{GO_RESTR_BAT_FAIL_KEY_STR,	 0, offsetof(struct ALARM_GLOBAL_OPTS_t, restrOnBatFail),    sizeof(((struct ALARM_GLOBAL_OPTS_t*)0)->restrOnBatFail),   &pokeBool,    &peekBool   , strlen(GO_RESTR_BAT_FAIL_KEY_STR),	PRTCLASS_GENERAL , VAL_TYP_BOOL},
{GO_RESTR_BELL_KEY_STR,		 0, offsetof(struct ALARM_GLOBAL_OPTS_t, restrOnBellFail),   sizeof(((struct ALARM_GLOBAL_OPTS_t*)0)->restrOnBellFail),  &pokeBool,    &peekBool   , strlen(GO_RESTR_BELL_KEY_STR),		PRTCLASS_GENERAL , VAL_TYP_BOOL},
{GO_RESTR_BOARD_FAIL_KEY_STR,0, offsetof(struct ALARM_GLOBAL_OPTS_t, restrOnBrdFail),    sizeof(((struct ALARM_GLOBAL_OPTS_t*)0)->restrOnBrdFail),   &pokeBool,    &peekBool   , strlen(GO_RESTR_BOARD_FAIL_KEY_STR),  PRTCLASS_GENERAL , VAL_TYP_BOOL},
{GO_RESTR_AMASK_KEY_STR,	 0, offsetof(struct ALARM_GLOBAL_OPTS_t, restrOnAntimask),   sizeof(((struct ALARM_GLOBAL_OPTS_t*)0)->restrOnAntimask),  &pokeBool,    &peekBool   , strlen(GO_RESTR_AMASK_KEY_STR),	    PRTCLASS_GENERAL , VAL_TYP_BOOL},
{GO_TROUBLE_LATCH_KEY_STR,	 0, offsetof(struct ALARM_GLOBAL_OPTS_t, troubleLatch),      sizeof(((struct ALARM_GLOBAL_OPTS_t*)0)->troubleLatch),     &pokeBool,    &peekBool   , strlen(GO_TROUBLE_LATCH_KEY_STR),	    PRTCLASS_GENERAL , VAL_TYP_BOOL},
{GO_TAMPER_BPS_OPT_KEY_STR,	 0, offsetof(struct ALARM_GLOBAL_OPTS_t, tamperBpsOpt),      sizeof(((struct ALARM_GLOBAL_OPTS_t*)0)->tamperBpsOpt),     &pokeBool,    &peekBool   , strlen(GO_TAMPER_BPS_OPT_KEY_STR),	PRTCLASS_GENERAL , VAL_TYP_BOOL},
{GO_TAMPER_OPTS_KEY_STR,	 0, offsetof(struct ALARM_GLOBAL_OPTS_t, tamperOpts),        sizeof(((struct ALARM_GLOBAL_OPTS_t*)0)->tamperOpts),       &pokeLineErr, &peekLineErr, strlen(GO_TAMPER_OPTS_KEY_STR),	    PRTCLASS_GENERAL , VAL_TYP_STR},
{GO_AMASK_OPTS_KEY_STR,		 0, offsetof(struct ALARM_GLOBAL_OPTS_t, antiMaskOpt),       sizeof(((struct ALARM_GLOBAL_OPTS_t*)0)->antiMaskOpt),      &pokeLineErr, &peekLineErr, strlen(GO_AMASK_OPTS_KEY_STR),		PRTCLASS_GENERAL , VAL_TYP_STR},
{GO_RF_SPRVS_OPT_KEY_STR,	 0, offsetof(struct ALARM_GLOBAL_OPTS_t, rfSprvsOpt),        sizeof(((struct ALARM_GLOBAL_OPTS_t*)0)->rfSprvsOpt),       &pokeLineErr, &peekLineErr, strlen(GO_RF_SPRVS_OPT_KEY_STR),	    PRTCLASS_GENERAL , VAL_TYP_STR},
};
#define GOPTS_KEYS_CNT (sizeof(gOptsKeyValProcessors)/sizeof(struct jsonKeyValProcessor))

/**
 * @brief PGM tags. Contains tag as a string and corresponding offset from beginnig of struct ALARM_PGM. Used to modify tag values direct in memory.
*/
struct jsonKeyValProcessor pgmKeyValProcessors[] = {
  {PGM_NAME_KEY_STR,     0, offsetof(struct ALARM_PGM, pgmName) ,  sizeof(((struct ALARM_PGM*)0)->pgmName) ,   &pokeString,  &peekString,  16                              ,   PRTCLASS_GENERAL , VAL_TYP_STR},
  {PGM_BRD_ID_KEY_STR,   0, offsetof(struct ALARM_PGM, boardID) ,  sizeof(((struct ALARM_PGM*)0)->boardID) ,   &pokeByte,    &peekByte,    strlen(PGM_BRD_ID_KEY_STR)      ,   PRTCLASS_GENERAL , VAL_TYP_INT},
  {PGM_ID_KEY_STR,       0, offsetof(struct ALARM_PGM, pgmID)   ,  sizeof(((struct ALARM_PGM*)0)->pgmID)   ,   &pokeByte,    &peekByte,    strlen(PGM_ID_KEY_STR)          ,   PRTCLASS_GENERAL , VAL_TYP_INT},
  {PGM_PULSE_LEN_KEY_STR,0, offsetof(struct ALARM_PGM, pulseLen),  sizeof(((struct ALARM_PGM*)0)->pulseLen),   &pokeUint16,  &peekUint16,  strlen(PGM_PULSE_LEN_KEY_STR)   ,   PRTCLASS_GENERAL , VAL_TYP_INT},
  {PGM_VALID_KEY_STR,    0, offsetof(struct ALARM_PGM, valid)   ,  sizeof(((struct ALARM_PGM*)0)->valid)   ,   &pokeBool,    &peekBool,    strlen(PGM_VALID_KEY_STR)       ,   PRTCLASS_GENERAL , VAL_TYP_BOOL},
  {PGM_INVERT_KEY_STR,   0, offsetof(struct ALARM_PGM, invert)  ,  sizeof(((struct ALARM_PGM*)0)->invert),     &pokeBool,    &peekBool,    strlen(PGM_INVERT_KEY_STR)      ,   PRTCLASS_GENERAL , VAL_TYP_BOOL},
  {PGM_OUT_KEY_STR,      0, offsetof(struct ALARM_PGM, pgmOut)   ,  sizeof(((struct ALARM_PGM*)0)->pgmOut),    &pokePgmOut,  &peekPgmOut,  strlen(PGM_OUT_KEY_STR)         ,   PRTCLASS_GENERAL , VAL_TYP_STR},
 };
#define PGM_KEYS_CNT (sizeof(pgmKeyValProcessors)/sizeof(struct jsonKeyValProcessor))


/**
 * @brief Flags used to mark what was imported so far from CSV file. Must be power of 2.
*/
enum parseFlags_t {
    CLEAR_FLAGS     = 0,
    HAVE_GOPT_HDR   = 1,
    HAVE_ZN_HDR     = 2,
    HAVE_PGM_HDR    = 4,
    HAVE_PRT_HDR    = 8,
    HAVE_G_OPT      = 16,
};

/**
 * @brief Contains all data needed to process line header
*/
//struct csvHeader_t {
//    const           char* hdrTTL;                                   //!< header title - first cell in each line to identify the line content (e.g. zone, partition, zHeader, pgmHeader, etc.)
//    int			    domain_idx;						                //!< index in dbProps to find the database for the corresponding entry
//    int             (*handlerCB)  (int dataTyp, char* strbuf);      //!< pointer to function to handle the rest of the line
//    struct          tagAccess * hdrParamArrPtr;                     //!< array with all possible parameters in the header
//    int             paramCnt;                                       //!< size of the above array
//    unsigned int    setFlags;                                       //!< we need to have certain data in order to know how to interpreate current one - e.g. we need to get global options before any data, or to get header before the data line
//    unsigned int    checkFlags;                                     //!< we need to have certain data in order to know how to interpreate current one - e.g. we need to get global options before any data, or to get header before the data line
//    byte *          dataPtr;                                        //!< pointer to temp storage to store the imported data
//    int             (*dataStoreCB) (int dataTyp, maxTmp_t* src, int saveFl);    //!< fuct callback to postproces and copy line data from tmp storage to corrsponding database
//};


/**
 * @brief Contains all line headers allowed in CSV file
*/
//struct csvHeader_t csvHeaders[] = {
//        {CSV_ZONE_HDR_TTL,	    RESERVED,   &getHeaderLine, zoneTags,       ZONE_TAGS_CNT,            HAVE_ZN_HDR,            CLEAR_FLAGS,                                NULL,           NULL},
//        {CSV_PRT_HDR_TTL,	    RESERVED,   &getHeaderLine, partitionTags,  PARTITION_TAGS_CNT,       HAVE_PRT_HDR,           CLEAR_FLAGS,                                NULL,           NULL},
//        {CSV_PGM_HDR_TTL,	    RESERVED,   &getHeaderLine, pgmTags ,       PGM_TAGS_CNT,             HAVE_PGM_HDR,           CLEAR_FLAGS,                                NULL,           NULL},
//        {CSV_GOPT_HDR_TTL,      RESERVED,   &getHeaderLine, gOptsTags,      GLOBAL_OPTIONS_TAGS_CNT,  HAVE_GOPT_HDR,          CLEAR_FLAGS,                                NULL,           NULL},
//        {CSV_ZONE_TTL,		    ZONES_CFG,      &getDataLine,   zoneTags,       ZONE_TAGS_CNT,            CLEAR_FLAGS,            HAVE_GOPT_HDR|HAVE_ZN_HDR |HAVE_G_OPT,      (byte*)&maxTmp, &postprocesStoreImportedCSVData},
//        {CSV_PRT_TTL,	        PARTITIONS_CFG, &getDataLine,   partitionTags,  PARTITION_TAGS_CNT,       CLEAR_FLAGS,            HAVE_GOPT_HDR|HAVE_PRT_HDR|HAVE_G_OPT,      (byte*)&maxTmp, &postprocesStoreImportedCSVData},
//        {CSV_PGM_TTL,	        PGMS_CFG,       &getDataLine,   pgmTags ,       PGM_TAGS_CNT,             CLEAR_FLAGS,            HAVE_GOPT_HDR|HAVE_PGM_HDR|HAVE_G_OPT,      (byte*)&maxTmp, &postprocesStoreImportedCSVData},
//        {CSV_GOPT_TTL,          GLOBAL_OPT_CFG, &getDataLine,   gOptsTags,      GLOBAL_OPTIONS_TAGS_CNT,  HAVE_G_OPT,             HAVE_GOPT_HDR,                              (byte*)&maxTmp, &postprocesStoreImportedCSVData},
//        //{CSV_KEYSW_HDR_TTL,   KEYSW_CFG,      &getHeaderLine,   KEYSW_HDR   },
//};
//#define CSV_HEADERS_CNT         (sizeof(csvHeaders)/sizeof(csvHeaders[0]))
//
//TODO - must be obsolte soon
//struct str2val tamperKeys[] = { {"DISABLE", ZONE_TAMPER_OPT_DISABLED }, {"TROUBLE_ONLY", ZONE_TAMPER_OPT_TROUBLE_ONLY}, {"ALARM_WHEN_ARMED", ZONE_TAMPER_OPT_ALARM_WHEN_ARMED},  {"ALARM", ZONE_TAMPER_OPT_ALARM} };
//#define TAMPERS_TITLE_CNT (sizeof(tamperKeys)/sizeof(struct str2val))
//
//struct str2val antiMaskKeys[] = { {"DISABLE", ZONE_ANTI_MASK_OPT_DISABLED }, {"TROUBLE_ONLY", ZONE_ANTI_MASK_OPT_TROUBLE_ONLY}, {"ALARM_WHEN_ARMED",ZONE_ANTI_MASK_OPT_ALARM_WHEN_ARMED},  {"ALARM", ZONE_ANTI_MASK_OPT_ALARM} };
//#define ANTIMASKS_TITLE_CNT (sizeof(antiMaskKeys)/sizeof(struct str2val))

