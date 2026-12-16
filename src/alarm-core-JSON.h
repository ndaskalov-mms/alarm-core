// alarmJSON class instance. It receives reference to Alarm instance (my_alarm) during constructor.
// provides JSON based public interface to configure and control the Alarm class instance
// Internally communicates via non-public interface to access internal members of Alarm instance



#pragma once
#include <stdio.h>
#include <string.h>
#include "..\alarm-core.h"
#include "alarm-core-internal-defs.h"
#include "..\..\esp-json-parser\include\json_parser-code.h"
#include "alarm-core-json-val-parsers.h"
#include "alarm-core-printer.h"

class alarmJSON {
    Alarm& m_alarm;
    alarmPrinter& m_printer; // injected reference

public:
    alarmJSON(Alarm& alarm, alarmPrinter& printer)
        : m_alarm(alarm), m_printer(printer) {}

    //void printPartitions(int startPt, int endPt) { m_printer.printAlarmPartitions(startPt, endPt); }
    //void printZones(int startZn, int endZn) { m_printer.printAlarmZones(startZn, endZn); }
    //void printPgms(int startPgm, int endPgm) { m_printer.printAlarmPgms(startPgm, endPgm); }

    // Define the JSON processor functions (payload handlers)
    // processControlJsonPld is the main entry point for processing incoming JSON payloads 
    // for different domains (zones, partitions, global options, etc.)
    bool processControlJsonPld(const char* jsonBuffer, size_t length, ALARM_DOMAINS_t domain) {
        jparse_ctx_t jctx;    // JSON parsing context

        int ret = json_parse_start(&jctx, jsonBuffer, length);
        if (ret != OS_SUCCESS) {
            LOG_ERROR("Parser fstart failed\n");
            return false;
        }
        ret = 0;
        switch (domain) {
        case GLOBAL_OPT_CFG:
            ret = parseGlobalOptionsCfg(&jctx);
            break;
        case ZONES_CFG:
            ret = parseZoneCfg(&jctx);
            break;
        case ZONES_CMD:
            ret = parseZoneCmd(&jctx);
            break;
        case PARTITIONS_CFG:
            ret = parsePartitionCfg(&jctx);
            break;
        case PARTITIONS_CMD:
            ret = parsePartitionCmd(&jctx);
            break;
        case PGMS_CFG:
            ret = parsePgmCfg(&jctx);
            break;
        case PGMS_CMD:
            ret = parsePgmCmd(&jctx);
            break;
        default:
            printf("Unknown domain type\n");
            ret = 0;
        }
        json_parse_end(&jctx);
        return ret;
    }

    /**
     * @brief Parses the provided JSON configuration string and populates the Alarm object.
     * @brief processConfigJsonPld is the main entry point for processing incoming JSON payload
     * @brief for configuration of zones, partitions, global options, etc.
     * @param jsonString String containing the JSON configuration.
     * @param length  -   Lenght of JSON in the buffer
     * @return 0 on success, -1 on failure.
     */

    int processConfigJsonPld(const char* jsonBuffer, size_t length)
    {
        jparse_ctx_t jctx, tmp_jctx;    // JSON parsing context
        int num_elem; 				    // number of elements in arrays     

        // Initialize JSON parser
        int ret = json_parse_start(&jctx, jsonBuffer, (int)length);
        if (ret != OS_SUCCESS) {
            printf("Parser failed\n");
            return -1;
        }

        // Parse and display global options
        if (json_obj_get_object(&jctx, JSON_TAG_GLOBAL_OPTIONS) == OS_SUCCESS) {
            parseGlobalOptionsCfg(&jctx);
            json_obj_leave_object(&jctx);
        }

        // Parse and display zones
        if (json_obj_get_array(&jctx, JSON_TAG_ZONES, &num_elem) == OS_SUCCESS) {
            LOG_DEBUG("\n===== Zones (%d) =====\n", num_elem);
            tmp_jctx = jctx;                                // needed to properly parse arrays
            for (int i = 0; i < num_elem; i++) {
                jctx = tmp_jctx;
                if (json_arr_get_object(&jctx, i) == OS_SUCCESS) {
                    //printf("\nZone %d:\n", i + 1);
                    parseZoneCfg(&jctx);
                    json_obj_leave_object(&jctx);
                }
                else
                    LOG_ERROR("\nInvalid Zone %d:\n", i + 1);

            }
            json_obj_leave_array(&jctx);
        }

        // Parse and display partitions
        if (json_obj_get_array(&jctx, JSON_TAG_PARTITIONS, &num_elem) == OS_SUCCESS) {
            LOG_DEBUG("\n===== Partitions (%d) =====\n", num_elem);
            tmp_jctx = jctx;
            for (int i = 0; i < num_elem; i++) {
                jctx = tmp_jctx;
                if (json_arr_get_object(&jctx, i) == OS_SUCCESS) {
                    //printf("\nPartition %d:\n", i + 1);
                    parsePartitionCfg(&jctx);
                    json_obj_leave_object(&jctx);
                }
            }
            json_obj_leave_array(&jctx);
        }

        // Parse and display pgms
        if (json_obj_get_array(&jctx, JSON_TAG_PGMS, &num_elem) == OS_SUCCESS) {
            LOG_DEBUG("\n===== PGMs (%d) =====\n", num_elem);
            tmp_jctx = jctx;
            for (int i = 0; i < num_elem; i++) {
                jctx = tmp_jctx;
                if (json_arr_get_object(&jctx, i) == OS_SUCCESS) {
                    LOG_EXTRA_DEBUG("\nPGM %d:\n", i + 1);
                    if (!parsePgmCfg(&jctx))
                        LOG_ERROR("Failed to parse PGM config at index %d.\n", i);
                    json_obj_leave_object(&jctx);
                }
            }
            json_obj_leave_array(&jctx);
        }

        // Parse and display keyswitches
        if (json_obj_get_array(&jctx, JSON_TAG_KEYSWITCHES, &num_elem) == OS_SUCCESS) {
            LOG_DEBUG("\n===== Keyswitches (%d) =====\n", num_elem);
            tmp_jctx = jctx;
            for (int i = 0; i < num_elem; i++) {
                jctx = tmp_jctx;
                if (json_arr_get_object(&jctx, i) == OS_SUCCESS) {
                    LOG_EXTRA_DEBUG("\nKeyswitch %d:\n", i + 1);
                    //parse_keyswitch(&jctx);
                    json_obj_leave_object(&jctx);
                }   
            }
            json_obj_leave_array(&jctx);
        }

        json_parse_end(&jctx);
        return 0;
    }

private:

    /**
     * @brief Parses a single field (STRING, INT, BOOL) from the JSON object based on
      expected from the current JSON processor. JSON processor is selected based on particular JSON key.
      For example, for zoneName key, we expect string value, for zoneType - int value, etc.
      jsonValProcessor struct and all processors are defined in my_alarm-core-json-val-parsers.h
     */
    bool parseJSONval(jparse_ctx_t* jctx, const jsonKeyValProcessor& processor, parsedValue* result) {

        // Use a local buffer for parsing and printing.
        // char str_val[NAME_LEN];                 // Temporary buffer for string values - UNUSED
        int int_val;                            // Temporary variable for integer values
        bool bool_val;                          // Temporary variable for boolean values 

        if (!result)                            // Sanity check
            return false;

        // Correctly get the address and size of the char array within the union to store the string values.
        char* target_buf = result->s;
        size_t target_size = sizeof(result->s);

        switch (processor.fieldType) {
        case VAL_TYP_INT:
            if (json_obj_get_int(jctx, processor.jsonKeyStr, &int_val) == OS_SUCCESS) {
                //printf("%s: %d\n", processor.jsonKeyStr, int_val);
                result->i = int_val;
                return true;
            }
            break;
        case VAL_TYP_STR:
            // Use target_buf and target_size to parse the string directly into the union.
            if (json_obj_get_string(jctx, processor.jsonKeyStr, target_buf, (int)target_size) == OS_SUCCESS) {
                //printf("%s: %s\n", processor.jsonKeyStr, target_buf);
                return true;
            }
            break;
        case VAL_TYP_BOOL:
            if (json_obj_get_bool(jctx, processor.jsonKeyStr, &bool_val) == OS_SUCCESS) {
                //printf("%s: %s\n", processor.jsonKeyStr, bool_val ? "true" : "false");
                result->b = bool_val;
                return true;
            }
            break;
        }
        // If we reach here, parsing failed.
        //printf("Invalid or missing JSON value for KEY : %s\n", processor.jsonKeyStr);
        return false;
    }

    /**
 * @brief Copies only the members that were present in the JSON from a temporary source object to a destination object.
 * @param dest_item Pointer to the destination object (e.g., in the database).
 * @param src_item Pointer to the source temporary object.
 * @param processors The array of value processors for this item type.
 * @param processor_count The number of processors in the array.
 */
    void patch_db_item(void* dest_item, const void* src_item, const jsonKeyValProcessor* processors, size_t processor_count) {
        for (size_t i = 0; i < processor_count; ++i) {
            if (processors[i].pos != 0) { // Check if the value was present in the JSON
                byte* dest = (byte*)dest_item + processors[i].patchOffset;
                const byte* src = (const byte*)src_item + processors[i].patchOffset;
                memcpy(dest, src, processors[i].patchLen);
            }
        }
    }

    /**
    * @brief Parses the "zones" array from the JSON.
    */
    bool parse_object(jparse_ctx_t* jctx, jsonKeyValProcessor* processors, size_t processor_count, byte* tempObj) {
        int ret = 0;                            // to track if any error occurs during the conversion of JSON values
        parsedValue result;

        // iterate over all zone JSON key:val pairs defined in zoneCfgKeyValProcessors[]
        for (size_t j = 0; j < processor_count; ++j) {
            processors[j].pos = 0;        // Reset presence flag before parsing
            // try get the JSON val for the key stored in zoneCfgKeyValProcessors[j].jsonKeyStr
            // Pass the address of the 'result' union to parseJSONval
            LOG_EXTRA_DEBUG("Looking for %s key: ", processors[j].jsonKeyStr);
            if (parseJSONval(jctx, processors[j], &result)) {
                // found key, the val is stored in result
                LOG_EXTRA_DEBUG("Found: %s\n", processors[j].jsonKeyStr);
                if (processors[j].patchCallBack) {
                    // Get the processor for context
                    auto& processor = processors[j];
                    // Call the patch function, passing a pointer to the entire 'result' union
                    if (!processor.patchCallBack(tempObj, processor.patchOffset, processor.patchLen, &result)) {
                        LOG_ERROR("Failed to process VAL for zone json KEY: %s\n", processor.jsonKeyStr);
                        ret++;                  // Increment error count if patching fails and go to next key:val
                    }
                    else {
                        processor.pos = 1;      // Mark as present and converted successfully
                    }
                }
            }
            else {
                LOG_ERROR("Not found\n");
                //printf("Failed to find zone json KEY: %s\n", zoneCfgKeyValProcessors[j].jsonKeyStr);
            }
        }
        if (ret) {                               // If any error occurred during patching, return false
            LOG_ERROR("Failed to parse zone completely. Errors occurred during VAL parsing/patching.\n");
            return false;
        }
        return true;
    }

    /**
    * @brief Parses the "globalOptions" object from the JSON.
    */
    bool parseGlobalOptionsCfg(jparse_ctx_t* jctx) {
        int ret = 0;                            // to track if any error occurs during the conversion of JSON values
        ALARM_GLOBAL_OPTS_t temp_gOpts; // Create a temporary local variable
        memset(&temp_gOpts, -1, sizeof(temp_gOpts));

        if (!parse_object(jctx, gOptsKeyValProcessors, GOPTS_KEYS_CNT, (byte*)&temp_gOpts))
            return false;

        // print temp gOpts
        // m_alarm.printConfigData(gOptsKeyValProcessors, GOPTS_KEYS_CNT, (byte*)&temp_gOpts, PRTCLASS_ALL);

        // Copy only the members that were present in the JSON to the target zone
        patch_db_item(&m_alarm.alarmGlobalOpts, &temp_gOpts, gOptsKeyValProcessors, GOPTS_KEYS_CNT);
        //m_printer.printAlarmOptions((byte*)&m_alarm.alarmGlobalOpts); // Print the newly added or updated zone
        return true;
    }

    /**
    * @brief Parses the "zones" array from config JSON.
    */
    bool parseZoneCfg(jparse_ctx_t* jctx) {
        int ret = 0;                            // to track if any error occurs during the conversion of JSON values
        int zoneIdx = -1;                       // to hold the index of the zone if it exists
        ALARM_ZONE tempZone;              // Create a temporary local variable
        memset(&tempZone, 0, sizeof(tempZone));

        if (!parse_object(jctx, zoneCfgKeyValProcessors, ZONE_CFG_KEYS_CNT, (byte*)&tempZone))
            return false;
        // print temp zone          
        //m_alarm.printConfigData(zoneValProcessors, ZONE_CFG_KEYS_CNT, (byte*)&tempZone, PRTCLASS_ALL);

        // first check if we have zone name already in DB and add it if not exists, else overwtite it
        // we use zone name as unique identifier of the zone
        if ((zoneIdx = m_alarm.getZoneIndex(tempZone.zoneName)) == ERR_IDX_NOT_FND) { // zone name not found, we can add it
            LOG_DEBUG("Zone with name %s not found. Adding new zone.\n", tempZone.zoneName);
            if ((zoneIdx = m_alarm.addZone(tempZone)) >= 0)
                LOG_DEBUG("Zone with name '%s' added successfully at index %d.\n", tempZone.zoneName, zoneIdx);
            else {
                LOG_ERROR("Failed to add zone with name %s.\n", tempZone.zoneName);
                return false;
            }
        }
        // Copy only the members that were present in the JSON to the target zone
        patch_db_item(&m_alarm.zonesDB[zoneIdx], &tempZone, zoneCfgKeyValProcessors, ZONE_CFG_KEYS_CNT);
        //m_printer.printAlarmZones(zoneIdx, zoneIdx + 1); // Print the newly added or updated zone
        return true;
    }

    /**
    * @brief Parses the zone command JSON
    */
    bool parseZoneCmd(jparse_ctx_t* jctx) {
        int ret = 0;                            // to track if any error occurs during the conversion of JSON values
        int zoneIdx = -1;                       // to hold the index of the zone if it exists
        ALARM_ZONE_CMD_t tempZone;
        tempZone.open = tempZone.bypass = tempZone.tamper = tempZone.antiMask = ZONE_RESERVED_CMD;
        tempZone.zoneName[0] = '\0';           // initialize zone name to empty string
        int res;

        if (!parse_object(jctx, zoneCmdKeyValProcessors, ZONE_CMD_KEYS_CNT, (byte*)&tempZone))
            return false;

        if (tempZone.zoneName[0] == '\0') {
            LOG_ERROR("Zone name must be provided in zone command!\n");
            return false;
        }
        if ((zoneIdx = m_alarm.getZoneIndex(tempZone.zoneName)) == ERR_IDX_NOT_FND) { // zone name not found, we can add it
            LOG_ERROR("No zone with name %s exists.\n", tempZone.zoneName);
            return false;
        }
        if (tempZone.bypass != ZONE_RESERVED_CMD) {
            res = tempZone.bypass ? ZONE_BYPASS_CMD : ZONE_UNBYPASS_CMD;
            m_alarm.modifyZn((void*)&zoneIdx, &res, NULL);
        }
        if (tempZone.open != ZONE_RESERVED_CMD) {
            res = tempZone.open ? ZONE_OPEN_CMD : ZONE_CLOSE_CMD;
            m_alarm.modifyZn((void*)&zoneIdx, &res, NULL);
        }
        if (tempZone.tamper != ZONE_RESERVED_CMD) {
            res = tempZone.tamper ? ZONE_TAMPER_ON_CMD : ZONE_TAMPER_OFF_CMD;
            m_alarm.modifyZn((void*)&zoneIdx, &res, NULL);
        }
        if (tempZone.antiMask != ZONE_RESERVED_CMD) {
            res = tempZone.antiMask ? ZONE_AMASK_ON_CMD : ZONE_AMASK_OFF_CMD;
            m_alarm.modifyZn((void*)&zoneIdx, &res, NULL);
        }
        return true;
    }

    /**
    * @brief Parses the zone command JSON
    */
    bool parsePartitionCmd(jparse_ctx_t* jctx) {
        int ret = 0;                            // to track if any error occurs during the conversion of JSON values
        int partitionIdx = -1;                  // to hold the index of the zone if it exists
        ALARM_PARTITION_CMD_t tempPartition;
        tempPartition.partitionName[0] = '\0';  // initialize zone name to empty string
        tempPartition.armMethod[0] = '\0';      // initialize arm method to empty string
        //int res;

        if (!parse_object(jctx, partitionCmdKeyValProcessors, PARTITION_CMD_KEYS_CNT, (byte*)&tempPartition))
            return false;

        if (tempPartition.partitionName[0] == '\0') {
            LOG_ERROR("Partition name must be provided in partition command!\n");
            return false;
        }
        if ((partitionIdx = m_alarm.getPartitionIndex(tempPartition.partitionName)) == ERR_IDX_NOT_FND) { // zone name not found, we can add it
            LOG_ERROR("No partition with name %s exists.\n", tempPartition.partitionName);
            return false;
        }
        // look-up the command in commands array
        ARM_METHODS_t cmd = ARM_INVALID_CMD;
        for (int i = 0; i < PARTITION_CMDS_CNT; i++) {
            if (_stricmp(tempPartition.armMethod, partitionCmdsInt2Str[i].valStr) == 0) {
                cmd = (ARM_METHODS_t)partitionCmdsInt2Str[i].val;
                break;
            }
        }
        if (cmd != ARM_INVALID_CMD) {
            // Execute the found command
            ret = m_alarm.trigerArm(partitionIdx, cmd);
        }
        else {
            LOG_ERROR("Unknown partition command: %s\n", tempPartition.armMethod);
            return false;
        }
        return true;
    }
    /**
     * @brief Parses the "partitions" array from the JSON.
    */
    bool parsePartitionCfg(jparse_ctx_t* jctx) {
        int ret = 0;                            // to track if any error occurs during the conversion of JSON values
        int partitionIdx = -1;                  // to hold the index of the partition if it exists
        ALARM_PARTITION_t tempPartition;        // Create a temporary local variable
        memset(&tempPartition, -1, sizeof(tempPartition));

        if (!parse_object(jctx, partitionKeyValProcessors, PARTITION_KEYS_CNT, (byte*)&tempPartition))
            return false;

        // first check if we have partition name already in DB and add it if not exists, else overwrite it
        // we use partition name as unique identifier of the partition
        if ((partitionIdx = m_alarm.getPartitionIndex(tempPartition.partitionName)) == ERR_IDX_NOT_FND) { // partition name not found, we can add it
            LOG_DEBUG("Partition with name '%s' not found. Adding new partition.\n", tempPartition.partitionName);
            if ((partitionIdx = m_alarm.addPartition(tempPartition)) >= 0)
                LOG_DEBUG("Partition with name '%s' added successfully at index %d.\n", tempPartition.partitionName, partitionIdx);
            else {
                LOG_ERROR("Failed to add partition with name '%s'.\n", tempPartition.partitionName);
                return false;
            }
        }

        // Copy only the members that were present in the JSON to the target partition
        patch_db_item(&m_alarm.partitionDB[partitionIdx], &tempPartition, partitionKeyValProcessors, PARTITION_KEYS_CNT);
        //m_printer.printAlarmPartitions(partitionIdx, partitionIdx + 1); // Print the newly added or updated partition
        return true;
    }

    /**
     * @brief Parses a PGM command and applies it to the named output.
     */
    bool parsePgmCmd(jparse_ctx_t* jctx) {
        ALARM_PGM command = {};
        if (!parse_object(jctx, pgmKeyValProcessors, PGM_KEYS_CNT, (byte*)&command))
            return false;

        if (command.pgmName[0] == '\0') {
            LOG_ERROR("PGM name must be provided in output command!\n");
            return false;
        }
        if (command.pgmOut != PGM_OFF && command.pgmOut != PGM_ON && command.pgmOut != PGM_PULSE) {
            LOG_ERROR("A valid PGM output command must be provided!\n");
            return false;
        }

        const int pgmIdx = m_alarm.getPgmIndex(command.pgmName);
        if (pgmIdx == ERR_IDX_NOT_FND) {
            LOG_ERROR("No PGM with name %s exists.\n", command.pgmName);
            return false;
        }

        int action = command.pgmOut;
        m_alarm.modifyPgm((void*)&pgmIdx, &action, nullptr);
        return true;
    }

    /**
     * @brief Parses a PGM configuration object and adds or updates the named output.
     */
    bool parsePgmCfg(jparse_ctx_t* jctx) {
        ALARM_PGM tempPgm = {};
        tempPgm.pgmOut = PGM_OFF;
        if (!parse_object(jctx, pgmKeyValProcessors, PGM_KEYS_CNT, (byte*)&tempPgm))
            return false;

        if (tempPgm.pgmName[0] == '\0') {
            LOG_ERROR("PGM name must be provided in PGM config!\n");
            return false;
        }

        int pgmIdx = m_alarm.getPgmIndex(tempPgm.pgmName);
        if (pgmIdx == ERR_IDX_NOT_FND) {
            pgmIdx = m_alarm.addPgm(tempPgm);
            if (pgmIdx == ERR_IDX_NOT_FND) {
                LOG_ERROR("Failed to add PGM with name %s.\n", tempPgm.pgmName);
                return false;
            }
        }

        patch_db_item(&m_alarm.pgmsDB[pgmIdx], &tempPgm, pgmKeyValProcessors, PGM_KEYS_CNT);
        m_printer.printAlarmPgms(pgmIdx, pgmIdx + 1);
        return true;
    }

    /**
     * @brief Parses the "keyswitches" array from the JSON.
     */
    void parse_keyswitch(jparse_ctx_t* jctx) {
        // int num_elem; // UNUSED
        //if (json_obj_get_array(jctx, "keyswitches", &num_elem) == OS_SUCCESS) {
        //    printf("\n===== Keyswitches (%d) =====\n", num_elem);
        //    jparse_ctx_t tmp_jctx = *jctx;
        //    m_alarm.keyswitchCount = (num_elem < MAX_KEYSWITCHES) ? num_elem : MAX_KEYSWITCHES;

        //    for (int i = 0; i < m_alarm.keyswitchCount; i++) {
        //        jctx = tmp_jctx;
        //        if (json_arr_get_object(&jctx, i) == OS_SUCCESS) {
        //            printf("\nKeyswitch %d:\n", i + 1);
        //            // TODO: Populate m_alarm.keyswitchesDB[i]
        //            json_obj_leave_object(&jctx);
        //        }
        //    }
        //    json_obj_leave_array(&jctx);
        //}
    }

	// ---------------------- JSON compose methods ----------------------
public:
    bool buildZoneStatusJson(int zoneIdx, char* outJson, size_t outJsonSize) const {
        if (!outJson || outJsonSize == 0) {
            return false;
        }

        // default empty
        outJson[0] = '\0';

        if (zoneIdx < 0 || zoneIdx >= MAX_ALARM_ZONES) {
            return false;
        }
        if (!m_alarm.zonesDB[zoneIdx].valid) {
            return false;
        }

        const ALARM_ZONE_RT& rt = m_alarm.zonesRT[zoneIdx];

        const char* zoneStatVal = ZN_CLOSE_VAL;
        if (rt.zoneStat & ZONE_ERROR) {
            zoneStatVal = ZN_ERROR_VAL;
        }
        else if (rt.zoneStat & ZONE_OPEN) {
            zoneStatVal = ZN_OPEN_VAL;
        }

        // snprintf-only bypass builder (replace the previous strncat block)
        size_t used = 0;
        bool ok = true;

        auto appendText = [&](const char* txt) -> void {
            if (!ok || !txt || used >= outJsonSize) { ok = false; return; }
            int n = snprintf(outJson + used, outJsonSize - used, "%s", txt);
            if (n < 0 || static_cast<size_t>(n) >= (outJsonSize - used)) { ok = false; return; }
            used += static_cast<size_t>(n);
        };

        auto appendKV = [&](const char* key, const char* val, bool withComma) -> void {
            if (!ok || !key || !val || used >= outJsonSize) { ok = false; return; }
            int n = snprintf(
                outJson + used,
                outJsonSize - used,
                withComma ? "\"%s\":\"%s\"," : "\"%s\":\"%s\"",
                key, val
            );
            if (n < 0 || static_cast<size_t>(n) >= (outJsonSize - used)) { ok = false; return; }
            used += static_cast<size_t>(n);
        };

        // Start JSON and write first key
        appendText("{");
        appendKV(ZN_ZONE_STAT_KEY_STR, zoneStatVal, true);

        // Start bypass field value manually so we can append pieces inline
        appendText("\"" ZN_BYPASSED_KEY_STR "\":\"");

        bool hasBypass = false;
        auto appendBypassPart = [&](const char* part) -> void {
            if (!part) return;
            if (hasBypass) appendText(" | ");
            appendText(part);
            hasBypass = true;
        };

        if (rt.bypassed & ZONE_STAY_BYPASSED) appendBypassPart(ZN_STAY_BYPASSED_VAL);
        if (rt.bypassed & ZONE_EDx_BYPASSED)  appendBypassPart(ZN_EDx_BYPASSED_VAL);
        if (rt.bypassed & ZONE_EX_D_BYPASSED) appendBypassPart(ZN_EX_D_BYPASSED_VAL);
        if (rt.bypassed & ZONE_FORCED)        appendBypassPart(ZN_FORCED_VAL);
        if (!hasBypass)                       appendText(ZN_NO_BYPASS_VAL);

        appendText("\",");

        const char* errorVal = ZN_NO_ERROR_VAL;
        if (rt.zoneStat & ZONE_TAMPER) {
            errorVal = ZN_TAMPER_VAL;
        }
        else if (rt.zoneStat & ZONE_AMASK) {
            errorVal = ZN_AMASK_VAL;
        }

        auto yesNo = [](byte v) -> const char* { return v ? "YES" : "NO"; };

        // Remaining fields
        appendKV(ZN_ERROR_KEY_STR, errorVal, true);
        appendKV(ZN_IN_ALARM_KEY_STR, yesNo(rt.in_alarm), true);
        appendKV(ZN_IN_TROUBLE_KEY_STR, yesNo(rt.in_trouble), true);
        appendKV(ZN_IGNORED_TAMPER_KEY_STR, yesNo(rt.ignorredTamper), true);
        appendKV(ZN_IGNORED_AMASK_KEY_STR, yesNo(rt.ignorredAmask), true);
        appendKV(ZN_OPEN_EDSD1_ZONE_KEY_STR, yesNo(rt.openEDSD1zone), true);
        appendKV(ZN_OPEN_EDSD2_ZONE_KEY_STR, yesNo(rt.openEDSD2zone), false);
        appendText("}");

        return ok;
    }
};























































































































































































































































































































