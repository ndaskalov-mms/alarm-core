#pragma once

#ifndef ALARM_H
#error "This file should only be included inside the Alarm class definition"
#endif

namespace WinTimers {   // needed because clash of ArduinJSON with windows.h 	// 
	// millis() function for Windows
	// 
	// This function returns the number of milliseconds since the system started.
	// It is similar to Arduino's millis() function.
	// 
	// Note: millis() is available in Arduino environment, so it is wrapped in a preprocessor directive.
	//
#ifndef ARDUINO
#include <windows.h>
	unsigned long millis() {
		SYSTEMTIME st;
		GetSystemTime(&st);
		//printf("The system time is: %02d:%02d:%02d\n", st.wHour, st.wMinute, st.wSecond);
		unsigned long res = (st.wHour * 60 * 60 * 1000 + st.wMinute * 60 * 1000 + st.wSecond * 1000 + st.wMilliseconds);
		//printf("Time in mS: %lu\n", res);
		return res;
	}
#endif
} // namespace WinTimers

using namespace WinTimers;  // neede to avoid conflict between ArduinoJSON.h and windows.h

void Alarm::resetAllPartitionTimers(int prt) {
	int j;
	partitionRT[prt].partitionTimers[EXIT_DELAY_TIMER].timerDelay = partitionDB[prt].exitDelay;
	partitionRT[prt].partitionTimers[EXIT_DELAY_TIMER].bypassWhat = EXIT_DELAY_ZONES;
	partitionRT[prt].partitionTimers[EXIT_DELAY_TIMER].bypassMask = ZONE_EX_D_BYPASSED;
	//
	partitionRT[prt].partitionTimers[ENTRY_DELAY1_TIMER].timerDelay = partitionDB[prt].entryDelay1Intvl;
	partitionRT[prt].partitionTimers[ENTRY_DELAY1_TIMER].bypassWhat = ENTRY_DELAY1_ZONES;
	partitionRT[prt].partitionTimers[ENTRY_DELAY1_TIMER].bypassMask = ZONE_EDx_BYPASSED;
	//
	partitionRT[prt].partitionTimers[ENTRY_DELAY2_TIMER].timerDelay = partitionDB[prt].entryDelay2Intvl;
	partitionRT[prt].partitionTimers[ENTRY_DELAY2_TIMER].bypassWhat = ENTRY_DELAY2_ZONES;
	partitionRT[prt].partitionTimers[ENTRY_DELAY2_TIMER].bypassMask = ZONE_EDx_BYPASSED;
	//
	for (j = 0; j < MAX_PARTITION_TIMERS; j++)
		partitionRT[prt].partitionTimers[j].timerFSM = NOT_STARTED;
	//
	partitionRT[prt].changed |= (CHG_EXIT_DELAY_TIMER | CHG_ENTRY_DELAY1_TIMER | CHG_ENTRY_DELAY2_TIMER);	// TODO ??? tova trqbwa da e vyv funkciata force MQTT report
	return;
}
// clearBypass- un- baypasses zone
// params:  int zn			- zone index 0 .. MAX_ALARM_ZONES
//			int	bypassType	- which bit to unset
// returns: none
//
void Alarm::clearBypass(byte zn, int bypassType) {
	if (!(zonesRT[zn].bypassed & bypassType))										// check if cleared already
		return;																		// zone is already bypass/unbypassed
	zonesRT[zn].bypassed &= ~bypassType;											// bypass
	zonesRT[zn].changed |= ZONE_BYPASS_CHANGED;										// mark zone as changed
	partitionRT[zonesDB[zn].zonePartition].changed |= CHG_ZONE_CHANGED;				// and partition too
}
//
// clearBypasssAllZones- un- baypasses all my_alarm zones assigned to partition
//
void Alarm::clearBypassAllZones(int partIxd) {
	for (int zn = 0; zn < MAX_ALARM_ZONES; zn++) {
		if (zonesDB[zn].zonePartition == partIxd) {
			if (zonesRT[zn].bypassed == ZONE_NO_BYPASS)								// check if cleared already
				continue;															// zone is already bypass/unbypassed
			zonesRT[zn].bypassed = 0;												// clears all bypasses 
			zonesRT[zn].changed |= ZONE_BYPASS_CHANGED;								// mark zone as changed
			partitionRT[zonesDB[zn].zonePartition].changed |= CHG_ZONE_CHANGED;		// and partition too
			
		}
	}
}
//
// bypassZone- bypasses zone if allowed. 
// params:  byte zn			- zone index 0 .. MAX_ALARM_ZONES 
//			int bypassType	- (USER) BYAPASS, ZONE_FORCED, ZONE_STAY_BYPASSED..., .....
// returns: none
//
inline void Alarm::bypassZone(byte zn, int bypassType) {
	if (!((zonesRT[zn].bypassed & bypassType ) ^ bypassType))						// check if the same bypasses are already in place
		return;																		// zone is already bypass/unbypassed
	zonesRT[zn].bypassed |= bypassType;												// reflect the change
	zonesRT[zn].changed |= ZONE_BYPASS_CHANGED;										// mark zone as changed
	partitionRT[zonesDB[zn].zonePartition].changed |= CHG_ZONE_CHANGED;				// and partition too
	return;
}
//
// bypassAllForceZones - bypasses all my_alarm forceable  zones assigned to partition
//
void Alarm::bypassAllForceZones(int prtId) {
	for (int zn = 0; zn < MAX_ALARM_ZONES; zn++) {
		if (zonesDB[zn].zonePartition == prtId) {
			if (!zonesRT[zn].bypassed) {											// if zone is not bypass already
				if (zonesRT[zn].zoneStat & ZONE_OPEN) {								// and is open
					if (zonesDB[zn].zoneForceEn) {									// and can be forced
						bypassZone(zn, ZONE_FORCED);
					}
				}
			}
		}
	}
}
//
// bypassAllStayZones - baypasses all stay  zones assigned to partition
//
void Alarm::bypassAllStayZones(int prtId) {
	for (int zn = 0; zn < MAX_ALARM_ZONES; zn++) {
		if (zonesDB[zn].zonePartition == prtId) {
			if (zonesDB[zn].zoneStayZone) {
				bypassZone(zn, ZONE_STAY_BYPASSED);
			}
		}
	}
}
void Alarm::bulkBypassZones(int prtId, int znType, int bypassBits, int invert) {
	for (int zn = 0; zn < MAX_ALARM_ZONES; zn++) {
		if (zonesDB[zn].zonePartition == prtId)										// skip zones belonging to other partitions
			if (zonesDB[zn].zoneType & znType) {									// if zoneType is what is wanted (zone types are bitmask) 
				if (invert)															// invert==true means clearBypass
					clearBypass(zn, bypassBits);
				else
					bypassZone(zn, bypassBits);
			}
	}
}
//
//
// set or get partition EXIT DELAY, ENTRY_DELAY1 or ENTRY_DELAY2 timer
// params: timer - int ENTRY_DELAY1 or ENTRY_DELAY2 or EXIT_DELAY_TIMER
//		   oper  - int SET, GET or FORCE
//		   partition - int index in partitionDB
// returns: 0 for SET
//			> 0 if timeout set by corresponding delay in partition definition expired, 0 if not
// 
int Alarm::partitionTimer(int tmr, int oper, int prt) {
	// Add bounds checking for tmr and prt before accessing partitionRT[prt].partitionTimers[tmr]
	if (tmr < 0 || tmr >= MAX_PARTITION_TIMERS) {
		ErrWrite(LOG_ERR_CRITICAL, "partitionTimer: Invalid timer %d for partition %d\n", tmr, prt);
		return 0;
	}
	if (prt < 0 || prt >= MAX_PARTITION) {
		ErrWrite(LOG_ERR_CRITICAL, "partitionTimer: Invalid partition %d\n", prt);
		return 0;
	}
	if (oper == TIMER_SET) {                                                    // record the current time in milliseconds
		partitionRT[prt].partitionTimers[tmr].timerStart_ms = millis();
		partitionRT[prt].partitionTimers[tmr].timerFSM = RUNNING;		// and mark it as running
		partitionRT[prt].changed |= partitionRT[prt].partitionTimers[tmr].changedMask;// will be used to mark which timer is changed for MQTT publish for partition
	}
	else if (oper == TIMER_GET)
		return ((unsigned long)(millis() - partitionRT[prt].partitionTimers[tmr].timerStart_ms) > ((unsigned long)partitionRT[prt].partitionTimers[tmr].timerDelay) * 1000);
	return 0;
}
//
void Alarm::processPartitionTimers(int prt) {
	int tmr;
	if (!partitionDB[prt].valid)																// not a valid partition
		return;
	for (tmr = 0; tmr < MAX_PARTITION_TIMERS; tmr++) {
		if (partitionRT[prt].partitionTimers[tmr].timerFSM == RUNNING) {
			if (partitionTimer(tmr, TIMER_GET, prt)) {
				ErrWrite(LOG_ERR_DEBUG, "Partition EXIT/ENTRY delay timer expired\n");
				partitionRT[prt].partitionTimers[tmr].timerFSM = DONE;							// TIMER expired
				partitionRT[prt].changed |= partitionRT[prt].partitionTimers[tmr].changedMask;	// force MQTT report
				// unbypass all zones bypass at ENTRY DELAY start
				bulkBypassZones(prt, partitionRT[prt].partitionTimers[tmr].bypassWhat, partitionRT[prt].partitionTimers[tmr].bypassMask, CLEAR_BYPASS);
			}
		}
	}
}
//
int Alarm::countNotBypassedEntryDelayZones(int prt) {
int res=0;
	for(int zn=0; zn < MAX_ALARM_ZONES; zn++) {  
		if(zonesDB[zn].zonePartition == prt) {
			if(zonesDB[zn].zoneType) {											// 0 = zone disabled
				if((zonesDB[zn].zoneType == ENTRY_DELAY1) || (zonesDB[zn].zoneType == ENTRY_DELAY2)) {
					if(!zonesRT[zn].bypassed) 
						res++;
				}
			}
		}
	}
	return res;
}	
//
// return all zones which will prevent arm - open zone which ae not bypass
//
int Alarm::check4openUnbypassedZones(int prt) {
	int res = 0;
	for (int zn = 0; zn < MAX_ALARM_ZONES; zn++) {
		if (zonesDB[zn].zonePartition == prt) {
			if (zonesRT[zn].bypassed) 								
				continue;
			if (zonesDB[zn].zoneType && (zonesRT[zn].zoneStat != ZONE_CLOSE)) // 0 = zone disabled
					res++;
		}
	}
	return res;
}

//
// my_alarm-cmds.h

//extern void bypassZone(byte zoneIdx, int requestor);
//extern void clearBypass(byte zoneIdx, int bypassType);

//
// actions DISARM, REGULAR_ARM, FORCE_ARM, INSTANT_ARM, STAY_ARM
// trigerArm(partitionIdx, cmd);
//
bool Alarm::trigerArm(int partID, ARM_METHODS_t action) {

	if (!partitionDB[partID].valid)
		return false;
	if (partID < 0 || partID >= MAX_PARTITION) {
		LOG_WARNING("CMD parse: Invalid PARTITION ID %d", partID);
		return false;
	}
	// check first for valid params ranges and call
	if (!((action == DISARM) || (action == REGULAR_ARM) || (action == STAY_ARM) || (action == FORCE_ARM) || (action == INSTANT_ARM))) {
		LOG_WARNING("CMD parse: Invalid ARM action %d", action);
		return false;
	}
	//partitionRT[partID].newCmd = true;
	partitionRT[partID].changed |= CHG_NEW_CMD;				// mark that action is needed
	partitionRT[partID].targetArmStatus = action;			// set new target arm state
	//if(action != DISARM_ALL)								// set new target arm state
	//	partitionRT[partID].targetArmStatus = action;		// armed successfully
	//else {													// DISARM ALL command
	//	for (int i = 0; i < MAX_PARTITION; i++) {
	//		partitionRT[partID].targetArmStatus = action;	
	//	}
	//}
	return true;
}
//
// action = enum ZONE_CMDS_t
// ZONE_OPEN_CMD, ZONE_AMASK_ON_CMD, ZONE_AMASK_OFF_CMD,  ZONE_CLOSE_CMD,
// ZONE_TAMPER_ON_CMD, ZONE_TAMPER_OFF_CMD, ZONE_BYPASS_CMD
//
void Alarm::modifyZn(void* param1, void* param2, void* param3) {
	if (!param1 || !param2) {
		ErrWrite(LOG_ERR_WARNING, "modifyZn: Missing zone or action\n");
		return;
	}
	//byte newStat;
	const int zn = *(int*)param1;								// param1 = index in zonesD
	const int action = *(int*)param2;							// param2 = command (defined in enum ZONE_CMDS_t)
	//const char* payldPtr = (const char*)param3;
	//if (payldPtr)
	//	ErrWrite(LOG_ERR_WARNING, "modifyZn: WARNING - garbage found after modify zone command %s\n", payldPtr);
	//lprintf("modifyZn: ZONE action %d\n", action);
	//
	if (zn < 0 || zn >= MAX_ALARM_ZONES) {
		ErrWrite(LOG_ERR_WARNING, "modifyZn: Zone No %d out of range!\n", zn);
		return;
	}
	if (!zonesDB[zn].zoneType)												// zoneType == 0 means disabled
		return;
	// handle zone status change commands
	if (action == ZONE_OPEN_CMD || action == ZONE_CLOSE_CMD || action == ZONE_TAMPER_ON_CMD || action == ZONE_AMASK_ON_CMD || action == ZONE_TAMPER_OFF_CMD || action == ZONE_AMASK_OFF_CMD) {
		// set result according to action selected 
		switch (action) {
		case ZONE_OPEN_CMD:
			zonesRT[zn].zoneStat = ZONE_OPEN;
			break;
		case ZONE_CLOSE_CMD:
			clearBypass(zn, ZONE_FORCED);									// if closed now it shall start acting as if it was not forced
			zonesRT[zn].in_alarm = NO_ALARM;								// when zone close, my_alarm/trouble goes off clear zone my_alarm flag
			zonesRT[zn].in_trouble = NO_TROUBLE;							// clear zone my_alarm/trouble flag
			zonesRT[zn].ignorredTamper = false;								// clear zone ignorred tamper flag
			zonesRT[zn].ignorredAmask = false;								// clear zone ignorred anti mask flag
			zonesRT[zn].openEDSD1zone = zonesRT[zn].openEDSD2zone = false;	// clear open EDx/SDx zone in EDx interval
			zonesRT[zn].zoneStat = ZONE_CLOSE;
			break;
		case ZONE_TAMPER_ON_CMD:
			zonesRT[zn].zoneStat = ZONE_TAMPER;
			break;
		case ZONE_TAMPER_OFF_CMD:
			//zonesRT[zn].zoneStat = ZONE_TAMPER;			// TODO
			break;
		case ZONE_AMASK_ON_CMD:
			zonesRT[zn].zoneStat = ZONE_AMASK;
			break;
		case ZONE_AMASK_OFF_CMD:
			//zonesRT[zn].zoneStat = ZONE_AMASK;			// TODO
			break;
		}
		zonesRT[zn].changed |= ZONE_STATE_CHANGED;								// mark zone as changed
		partitionRT[zonesDB[zn].zonePartition].changed |= CHG_ZONE_CHANGED;		// and partition too
	}
	else if (action == ZONE_BYPASS_CMD || action == ZONE_UNBYPASS_CMD) {
		switch (action) {
		case ZONE_BYPASS_CMD:
			// Do some checks if zone bypass is allowed and return if not
			if (zonesDB[zn].zoneType & SPECIAL_ZONES) {
				ErrWrite(LOG_ERR_WARNING, "Attempt to bypass special zone  (like 24H FIRE)  %s\n", zonesDB[zn].zoneName);
				break;															// fire zones cannot be bypass, forced, ...
			}
			if (!(zonesDB[zn].zoneBypassEn)) {									// allowed to bypass on user request?
				ErrWrite(LOG_ERR_DEBUG, "Zone %s,  bypass disabled\n", zonesDB[zn].zoneName);
				break;															// no, return. (publishZoneStatusChanges will dect that command is not executed)
			}
			bypassZone(zn, ZONE_BYPASSED);
			//newZonesDataAvailable |= NEW_DATA_BIT;							// force my_alarm loop to execute		
			break;
		case ZONE_UNBYPASS_CMD:
			clearBypass(zn, ZONE_BYPASSED);
			break;
		}
		zonesRT[zn].changed |= ZONE_USR_BYPASS_CHANGED;							// mark that zone changed on user request
		partitionRT[zonesDB[zn].zonePartition].changed |= CHG_ZONE_CHANGED;		// and partition too
	}
	else {
		ErrWrite(LOG_ERR_WARNING, "modifyZn: Invalid ZONE action %d\n", action);
		return;
	}
}

// Apply one wireless sensor observation without changing the other conditions.
// Bypass commands continue to use modifyZn; alarm and trouble evaluation is separate.
bool Alarm::modifyWlsZn(int zoneIndex, ZONE_CMDS_t action) {
	if (zoneIndex < 0 || zoneIndex >= MAX_ALARM_ZONES) {
		ErrWrite(LOG_ERR_WARNING, "modifyWlsZn: Zone No %d out of range!\n", zoneIndex);
		return false;
	}
	if (!zonesDB[zoneIndex].valid || !zonesDB[zoneIndex].zoneType) {
		ErrWrite(LOG_ERR_WARNING, "modifyWlsZn: Zone No %d is not configured or is disabled\n", zoneIndex);
		return false;
	}
	const int partition = zonesDB[zoneIndex].zonePartition;
	if (partition >= MAX_PARTITION || !partitionDB[partition].valid) {
		ErrWrite(LOG_ERR_WARNING, "modifyWlsZn: Zone No %d has an invalid partition\n", zoneIndex);
		return false;
	}

	zbtSensors[zoneIndex].lastSeen = millis();  // Update the last seen timestamp for the wireless sensor

	switch (action) {
	case ZONE_OPEN_CMD:
		zonesRT[zoneIndex].zoneStat |= ZONE_OPEN;
		break;
	case ZONE_CLOSE_CMD:
		zonesRT[zoneIndex].zoneStat &= ~ZONE_OPEN;
		clearBypass(zoneIndex, ZONE_FORCED);
		zonesRT[zoneIndex].openEDSD1zone = false;
		zonesRT[zoneIndex].openEDSD2zone = false;
		break;
	case ZONE_TAMPER_ON_CMD:
		zonesRT[zoneIndex].zoneStat |= ZONE_TAMPER;
		break;
	case ZONE_TAMPER_OFF_CMD:
		zonesRT[zoneIndex].zoneStat &= ~ZONE_TAMPER;
		zonesRT[zoneIndex].ignorredTamper = false;
		break;
	case ZONE_AMASK_ON_CMD:
		zonesRT[zoneIndex].zoneStat |= ZONE_AMASK;
		break;
	case ZONE_AMASK_OFF_CMD:
		zonesRT[zoneIndex].zoneStat &= ~ZONE_AMASK;
		zonesRT[zoneIndex].ignorredAmask = false;
		break;
	default:
		ErrWrite(LOG_ERR_WARNING, "modifyWlsZn: Invalid wireless zone action %d\n", action);
		return false;
	}

	zonesRT[zoneIndex].changed |= ZONE_STATE_CHANGED;
	partitionRT[partition].changed |= CHG_ZONE_CHANGED;
	return true;
}
//
//
//
void Alarm::modifyPgm(void* param1, void* param2, void* param3) {
	const int pgmIdx = *(int*)param1;
	const int action = *(int*)param2;
	lprintf("modifyPGM: PGM action %d\n", action);
	if (!pgmsDB[pgmIdx].valid)
		return;
	if (!(action == PGM_ON || action == PGM_OFF || action == PGM_PULSE)) {
		ErrWrite(LOG_ERR_WARNING, "modifyPGM: Invalid PGM action %d", action);
		return;
	}
	// set result according to action selected 
	//if (pgmsDB[brd][pgm].cValue == action)
	//	return;														// nothing to do
	ErrWrite(LOG_ERR_DEBUG, "modifyPGM: Setting PGM %s to %d\n", pgmsDB[pgmIdx].pgmName, action);
	pgmsDB[pgmIdx].tValue = action;									// reflect the change
	pgmsDB[pgmIdx].pgmFSM = TO_IMPLEMENT;							// mark there is new value to set
	//pgmsDB[pgmIdx].sValue = PGM_UNDEFINED;						// mark that transaction is on-going
	//pgmsDB[pgmIdx].cValue = PGM_UNDEFINED;						// mark that transaction is on-going
	//newPGMsDataAvailable |= NEW_DATA_BIT << brd;					// note it for later	
}
//


//
// check arm restrictions
// params: byte partIxd - partition number (ID) to be used as index in partitionDB
//			   int 	action	- bitmask, DISARM = 0, REGULAR_ARM, FORCE_ARM, INSTANT_ARM, STAY_ARM, see enum  ARM_METHODS_t
//	returns: true if no restrictions found, otherwise false
//
int Alarm::checkArmRestrctions(byte partIdx, int action) {
	ErrWrite(LOG_ERR_DEBUG, "Checking arm restictions for part %d - ", partIdx);
	// TODO - add read from ADC for voltages and support for board, bell and RF link 
	if (alarmGlobalOpts.restrOnSprvsLoss && alarmGlobalOpts.SprvsLoss) {
		ErrWrite(LOG_ERR_INFO, "ARM blocked due to SUPERVISOR LOSS restiction\n");
		return false;
	}
	if (alarmGlobalOpts.restrOnACfail && alarmGlobalOpts.ACfail) {
		ErrWrite(LOG_ERR_INFO, "ARM blocked due to AC fail restiction\n");
		return false;
	}
	if (alarmGlobalOpts.restrOnBatFail && alarmGlobalOpts.BatFail) {
		ErrWrite(LOG_ERR_INFO, "ARM blocked due to BAT fail restiction\n");
		return false;
	}
	if (alarmGlobalOpts.restrOnBellFail && alarmGlobalOpts.BellFail) {
		ErrWrite(LOG_ERR_INFO, "ARM blocked due to BELL fail restiction\n");
		return false;
	}
	if (alarmGlobalOpts.restrOnBrdFail && alarmGlobalOpts.BrdFail) {
		ErrWrite(LOG_ERR_INFO, "ARM blocked due to BRD fail restiction\n");
		return false;
	}
	if (alarmGlobalOpts.restrOnTamper && partitionSTATS[partIdx].tamperZonesCnt) {
		if (partitionSTATS[partIdx].tamperZonesCnt != partitionSTATS[partIdx].ignorredTamperZonesCnt) {
			ErrWrite(LOG_ERR_INFO, "ARM blocked due to TAMPER fail restiction\n");
			return false;
		}
	}
	if (alarmGlobalOpts.restrOnAntimask && partitionSTATS[partIdx].amaskZonesCnt) {
		ErrWrite(LOG_ERR_INFO, "ARM blocked due to ANTI-MASK restiction\n");
		return false;
	}
	ErrWrite(LOG_ERR_DEBUG, "none\n"); 
	return true;
}
//
// arm partition 
// params: byte partIxd - partition number (ID) to be used as index in partitionDB
//		   byte	action	- bitmask, DISARM = 0, REGULAR_ARM, FORCE_ARM, INSTANT_ARM, STAY_ARM, see enum  ARM_METHODS_t
//		   int follows	- 
// returns: 0 if successfull, !0 if restriction or error
//
int Alarm::armPartition(byte prt, ARM_METHODS_t action) {
	int followID; int i;
	if (!partitionDB[prt].valid) {
		ErrWrite(LOG_ERR_WARNING, "Request to arm/disarm invalid partition %d\n", prt);
		return true;
	}
	if (!(prt < MAX_PARTITION)) {
		ErrWrite(LOG_ERR_WARNING, "Request to arm/disarm out-of-range partition %d\n", prt);
		return true;
	}
	//
	// fan-out the command to follow partitions first
	for (i = 0; i < MAX_PARTITION; i++) {											// TODO - this needs to be optimized, 
		followID = partitionDB[prt].follows[i];
		if (!followID)																// follow partitions are starting from 1, 0 means invalid
			continue;
		followID--;																	// convert to index in partitionsDB
		if (!partitionDB[followID].valid)											// skip invalid partitions
			continue;
		else
			//trigerArm(&followID, &action, NULL);									// set the same action for follow partitions 
			setPartitionTarget(followID, action);
	}
	// now proceed to action on current partition
	if (action == DISARM) {
		ErrWrite(LOG_ERR_DEBUG, "Disarming partition %d\n", prt);
		clearBypassAllZones(prt);
		partitionSTATS[prt].alarmZonesCnt = 0;
		partitionRT[prt].armTime = millis();
		resetAllPartitionTimers(prt);
		return false;
	}
	//
	if (partitionRT[prt].armStatus == action) {
		ErrWrite(LOG_ERR_DEBUG, "Partition %d already %s armed\n", prt, action ? " " : "dis");
		return false;
	}
	if (action != DISARM) {															// this is always the case, we checked for DISARM earlier
		if (!checkArmRestrctions(prt, action)) {
			ErrWrite(LOG_ERR_INFO, "Partition %d cannot armed due to restrictions\n", prt);
			return true;
		}
	}
	ErrWrite(LOG_ERR_DEBUG, "Arming partition %d\n", prt);
	//
	// if STAY ARM or partition force enable, set FORCE bypass on all open zones
	if ((action == STAY_ARM) || (action == INSTANT_ARM)) {							// TODO - what is the diff btw STAY and INSTANT?
		bypassAllStayZones(prt);
	}
	//
	// if FORCE ARM or partition force enable, set FORCE bypass on all open zones
	if ((action == FORCE_ARM) ||
		((action == REGULAR_ARM) && partitionDB[prt].forceOnRegularArm) ||
		(((action == STAY_ARM) || (action == INSTANT_ARM)) && partitionDB[prt].forceOnStayArm)) {
		bypassAllForceZones(prt);
	}
	// check for open zones preventing arm
	if (check4openUnbypassedZones(prt)) {
		// revert all bypasses so far, EXIT_DELAY_ZONES includes all bypassable zones
		ErrWrite(LOG_ERR_DEBUG, "Partition %d cannot be armed due to open zone(s)\n", prt);
		bulkBypassZones(prt, EXIT_DELAY_ZONES, ZONE_STAY_BYPASSED | ZONE_FORCED, CLEAR_BYPASS);
		return true;
	}
	// set EXIT DELAY BYPASS ON ALL ZONES  first
	bulkBypassZones(prt, EXIT_DELAY_ZONES, ZONE_EX_D_BYPASSED, SET_BYPASS);
	//
	// partition is properly armed, do some houskeeping
	//
	partitionRT[prt].armStatus = action;							// update arm status
	partitionTimer(EXIT_DELAY_TIMER, TIMER_SET, prt);						// start exit delay and publish accordingly
	ErrWrite(LOG_ERR_DEBUG, "Partition EXIT delay timer started\n");
	//
	ErrWrite(LOG_ERR_DEBUG, "Partition %d armed\n", prt);
	// 
	return false;
}
//
//  process my_alarm as specified by partition options:
// 		alarmOutputEn - enable to triger bell or siren once my_alarm condition is detected in partition
//		alarmCutOffTime -cut my_alarm output after 1-255 seconds
//		noCutOffOnFire - disable cut-off for fire alarms
//		alarmRecycleTime -re-enable after this time if my_alarm condition not fixed
//		MQTT:			my_alarm, audible_alarm, silent_alarm, strobe_alarm,
// TODO - implement me
//
void Alarm::processAlarm(int alarm) {
	//printf("Implemen siren control here\n");
}
//
void Alarm::processLineErrors(int zn, int opts) {
	switch (opts) {
	case LINE_ERR_OPT_DISABLED:									// do nothing
		return;
	case LINE_ERR_OPT_TROUBLE_ONLY:
		//reportTrouble(zone);									// only report the tamper, no alarms
		zonesRT[zn].in_trouble = TROUBLE;
		break;
	case LINE_ERR_OPT_ALARM_WHEN_ARMED:
		if (partitionRT[zonesDB[zn].zonePartition].armStatus)
			//trigerAlarm(zone.zonePartition);					// when armed - generete my_alarm
			zonesRT[zn].in_alarm = zonesDB[zn].zoneAlarmType;
 		else
 			//reportTrouble(zone);								// when disarmed - only report the tamper, no alarms
			zonesRT[zn].in_trouble = TROUBLE;
		break;
	case LINE_ERR_OPT_ALARM:
		//trigerAlarm(zone.zonePartition);
		zonesRT[zn].in_alarm = zonesDB[zn].zoneAlarmType;
		break;
	}
}
//
// process zone error, generates trouble or my_alarm
// if alarmGlobalOpts.tamperBpsOpt == true - if zone is bypass ignore tamper;
//									  false - follow global or local tamper settings
// zone global tamper options:	alarmGlobalOpts.tamperOpts, bitmask, same as local - see #define ZONE_TAMPER_OPT_XXXXXX
// Tamper Bypass Options
// (default = enabled) When enabled in section[3034] [Tamper Recognition Options] , the control panel will
// ignore the zone’s bypass definition and will follow the option set in section (page 25) (enum ZONE_TAMPER_OPT_t) if a tamper or wire
// fault occurs on a bypass zone.
// When disabled, Tamper Recognition follows the zone’s bypass definition.This means that the control panel will not perform 
// any action if a tamper or wire fault occurs on a bypass zone.
// My understanding is: if tamper occurs in bypass zone and tamper recognition is OFF, we have to ignore if the zone is bypass.
// The reaction if tamper recognition is ON is specified by local or global tamper options, selection is done by followPanel option
//
void Alarm::processTampers(int zn) {
	int opt;
	if (zonesRT[zn].bypassed & ZONE_BYPASSED) {					// can we ignore tamper on USER bypass zone
		if (alarmGlobalOpts.tamperBpsOpt) {						// allowed to ignore tamper in USER bypass zone ONLY!
			ErrWrite(LOG_ERR_DEBUG, "Tamper in bypassed zone %s  with Tamper tamper bypass enabled in global options\n", zonesDB[zn].zoneName);
			zonesRT[zn].ignorredTamper = true;					// set zone ignorred tamper flag
			zonesRT[zn].in_trouble = NO_TROUBLE;				// reset in_trouble flag flag
			zonesRT[zn].in_alarm = NO_ALARM;					// reset in_alarm flag flag
			return;
		}
	}
	zonesRT[zn].ignorredTamper = false;							// reset zone ignorred tamper flag
	// process tamper according to global or local options, depends on Zone tamper follow panel flag in zone's definition
	if (zonesDB[zn].zoneTamperFpanel)							// find out global or local options to follow
		opt = alarmGlobalOpts.tamperOpts;						// follow the global tamper settings
	else
		opt = zonesDB[zn].zoneTamperOpts;								// follow the local tamper settings// process tamper according to local or gloobal tamper options
	processLineErrors(zn, opt);
	return;
}
//
// process anti-mask error (line short), generates trouble or my_alarm
// global a-mask options:	alarmGlobalOpts.antiMaskOpts, bitmask, same as local - see #define LINE_ERR_OPT_XXXXXX
//
void Alarm::processAmasks(int zn) {
	int opt;
	if (zonesDB[zn].zoneAmaskFpanel)							// find out global or local options to follow
		opt = alarmGlobalOpts.antiMaskOpt;						// follow the global tamper settings
	else
		opt = zonesDB[zn].zoneAmaskOpts;						// follow the global tamper settings
	processLineErrors(zn, opt);
	return;
}
//
//	processEntryDelayZones(struct ALARM_ZONE zone)
//	return:	TRUE if my_alarm shall be issued, otherwise FALSE
//
int Alarm::processEntryDelayZones(int zn) {
	byte  prt = zonesDB[zn].zonePartition;
	byte  timer;
	// select correct timer & collaterals based on zone's ENTRY DELAY type 
	switch (zonesDB[zn].zoneType) {
	case ENTRY_DELAY1:
		zonesRT[zn].openEDSD1zone = true;						// mark it for statistics
		timer = ENTRY_DELAY1_TIMER;
		break;
	case STAY_DELAY1:
		zonesRT[zn].openEDSD1zone = true;						// mark it for statistics
		timer = ENTRY_DELAY1_TIMER;
		break;
	case ENTRY_DELAY2:
		zonesRT[zn].openEDSD2zone = true;						// mark it for statistics
		timer = ENTRY_DELAY2_TIMER;
		break;
	case FOLLOW:
		if (!partitionDB[prt].followEntryDelay2)
			return zonesDB[zn].zoneAlarmType;					// note - if condition fails, the execution falls thru 
	case STAY_DELAY2_ANTI_MASK:
		zonesRT[zn].openEDSD2zone = true;						// mark it for statistics
		timer = ENTRY_DELAY2_TIMER;
		break;
	default:
		ErrWrite(LOG_ERR_CRITICAL, "processEntryDelayZones: zone %s is not of ENTRY/STAY?FOLLOW type\n", zonesDB[zn].zoneName);	
		break;
	}
	//
	// handle ENTRY DELAY FSM here										
	if (partitionRT[prt].partitionTimers[timer].timerFSM == NOT_STARTED) {	// timer is not started, do it now
		partitionTimer(timer, TIMER_SET, prt);
		ErrWrite(LOG_ERR_DEBUG, "Partition ENTRY delay timer started\n");
		// bypass all zones of this type and FOLLOW type zones, when timer is done, they will be unbypassed
		bulkBypassZones(prt, (zonesDB[zn].zoneType | FOLLOW), ZONE_EDx_BYPASSED, SET_BYPASS);
		return NO_ALARM;										// no my_alarm needed YET
	}
	else if (partitionRT[prt].partitionTimers[timer].timerFSM == RUNNING) {					// shall never happen as zone shall be bypass when entry delay is active	
		ErrWrite(LOG_ERR_DEBUG, "Zone %s open but ENTRY DELAY stil RUNNING\n", zonesDB[zn].zoneName);
		return NO_ALARM;										// no my_alarm needed
	}
	else 														// *prtEntryDelayFSM == DONE - ED timer exired, request my_alarm
		return zonesDB[zn].zoneAlarmType;						// request my_alarm because entry delay expired
}
//
// process open zones , generates trouble or my_alarm
//
int Alarm::processOpenZone(int zn) {
	int alarm = NO_ALARM;									// raise my_alarm?
	byte prt = zonesDB[zn].zonePartition;
	//
	if (zonesRT[zn].bypassed || (zonesDB[zn].zoneType == ZONE_DISABLED))
		return NO_ALARM;									// ignore disabled and bypass zones
	// check for 24H and special zones, they  generate unconditionally my_alarm when opened
	if (zonesDB[zn].zoneType & (SPECIAL_ZONES | H24_BUZZER | H24_BURGLAR)) {	
		alarm |= zonesDB[zn].zoneAlarmType;					// issue my_alarm
	}
	// if partition is not armed, retain only the 24H and special zone alarm
	if (partitionRT[prt].armStatus == DISARM) 					
		return alarm;										
	// now process open zone
	switch (zonesDB[zn].zoneType) {
	case ZONE_DISABLED:
		break;												// nothing to do
	case INSTANT:
		alarm |= zonesDB[zn].zoneAlarmType;					// issue my_alarm
		break;
	case ENTRY_DELAY1:										// ENTRY delay zones are treated as such only in 
	case ENTRY_DELAY2:										// REGULAR and FORCE arm, otherwise they are treated as instant zones
		if ((partitionRT[prt].armStatus == REGULAR_ARM) || (partitionRT[prt].armStatus == FORCE_ARM)) 
			alarm |= processEntryDelayZones(zn);
		else
			alarm |= zonesDB[zn].zoneAlarmType;
		break;
	case STAY_DELAY1:										// STAY delay zones are treated as such only in 
	case STAY_DELAY2_ANTI_MASK:								// STAY and INSTANT arm, otherwise they are treated as instant zones
		if ((partitionRT[prt].armStatus == STAY_ARM) || (partitionRT[prt].armStatus == INSTANT_ARM)) 
			alarm |= processEntryDelayZones(zn);
		else
			alarm |= zonesDB[zn].zoneAlarmType;
		break;
	case FOLLOW:
		// if all ENTRY_DELAY_X zones are bypass, FOLLOW zones shall kick-off the delay timer (2) if enable in partition options
		if (partitionSTATS[prt].notBypassedEntyDelayZones)	// check if all entry delay zones are bypass
			// start of ENTRY DELAY X will bypass FOLLOW zones as well, means if we get here, the enrty delay is not started
			alarm |= zonesDB[zn].zoneAlarmType;				// generate my_alarm
		else												// follow zone when all entry delay zones are bypass will end-up here
			alarm |= processEntryDelayZones(zn);			// handle it as entry delay 2 zone
		break;
	default:
		break;
	}
	return alarm;
}
//
// alarmLoop() - implement all my_alarm business
//
void Alarm::alarm_loop() {
	//
	int prt; int alarm = NO_ALARM; int trouble = NO_TROUBLE;
	// 
	// run my_alarm loop only if there is zones status change or on ALARM_LOOP_INTERVAL
	// TODO - this shall be controlled by the my_alarm class client
	//if (!timeoutOps(GET, ALARM_LOOP_TIMER))									// run the loop on spec intervals									
	//	return;																	// interval did not expired, do something else
	//else
	//	timeoutOps(SET, ALARM_LOOP_TIMER);										// restart timer and execute the my_alarm logic
	//
	for (prt = 0; prt < MAX_PARTITION; prt++) {									// process each partition individually
		if (!partitionDB[prt].valid)											// not a valid partition
			continue;
		//
		processPartitionTimers(prt);											// ENTRY and EXIT DELAYS
		//
		if (!partitionRT[prt].changed)											// something changed in partition?
			continue;															// no, continue
		//
		memset((byte*)&partitionSTATS[prt], 0x0, sizeof(ALARM_PARTITION_STATS_t)); // clear partition stats
		//
		for (int zn = 0; zn < MAX_ALARM_ZONES; zn++) {							// for each board' zone
			if (zonesDB[zn].zonePartition != prt)								// zone belongs to different partiton
				continue;														// yes, try the next one
			if (!zonesDB[zn].zoneType)											// 0 = DISABLED
				continue;
			//printAlarmZone(zonesDB[brd][zn]);
			//
			if (zonesRT[zn].zoneStat == ZONE_CLOSE) 					
				;																// nothing to do
			//
			if (zonesRT[zn].zoneStat & ZONE_TAMPER) {							// tamper error in zone?
				processTampers(zn);
				partitionSTATS[zonesDB[zn].zonePartition].tamperZonesCnt++;		// update statistics
			}
			//
			if (zonesRT[zn].zoneStat & ZONE_AMASK) {							// antimask error in zone?
				processAmasks(zn);
				partitionSTATS[zonesDB[zn].zonePartition].amaskZonesCnt++;		// update statistics
			}
			//
			if (zonesRT[zn].zoneStat & ZONE_OPEN) {								// open zone?
				//lprintf("Open zone %d (%s) on board %d found\n", zn, zonesDB[brd][zn].zoneName, brd);
				//processOpenH24Zone(zonesDB[brd][zn]);							// call to process H24* zones
				zonesRT[zn].in_alarm = processOpenZone(zn);
				partitionSTATS[zonesDB[zn].zonePartition].openZonesCnt++;		// update statistics
			}
			if (zonesRT[zn].bypassed & ZONE_BYPASSED)	 						// update statistics, only user bypass zones
				partitionSTATS[prt].bypassedZonesCnt++;
			if (zonesRT[zn].ignorredTamper)										// update statistics
				partitionSTATS[prt].ignorredTamperZonesCnt++;
			if (zonesRT[zn].ignorredAmask)		 								// update statistics
				partitionSTATS[prt].ignorredAmaskZonesCnt++;
			if (zonesRT[zn].openEDSD1zone)										// count here as ED zones are counted only in REGULAR/FORCE arm
				partitionSTATS[prt].openZonesCntEDSD1++;						// update count of open ED zones
			if (zonesRT[zn].openEDSD2zone)										// SD zones are counted only in STAY/INSTANT arm
				partitionSTATS[prt].openZonesCntEDSD2++;						// update count of open SD zones
			if (zonesRT[zn].in_alarm) 
				partitionSTATS[prt].alarmZonesCnt++;
			// 	
			// aggregate all my_alarm/trouble statuses (0 means no my_alarm/no trouble will be generated if armed)
			alarm	|= zonesRT[zn].in_alarm;									// in_alarm contains bitmask of requested my_alarm type (STEADY, PULSING,..) of zone
			trouble |= zonesRT[zn].in_trouble;									// in_trouble contains bitmask of requested my_alarm type when troubel
		}
		// done with zones processing
		// do partition level processing staff here
		partitionSTATS[prt].notBypassedEntyDelayZones = countNotBypassedEntryDelayZones(prt);	// mark how many entry delay zone are not bypass, must be here cause armPartition force bypasses
		//
		// if all ENTRY DELAY zones are closed, reset entry delay FSM 
		if ((partitionRT[prt].partitionTimers[ENTRY_DELAY1_TIMER].timerFSM == DONE) && !partitionSTATS[prt].openZonesCntEDSD1)	
			partitionRT[prt].partitionTimers[ENTRY_DELAY1_TIMER].timerFSM = NOT_STARTED;
		if ((partitionRT[prt].partitionTimers[ENTRY_DELAY2_TIMER].timerFSM == DONE) && !partitionSTATS[prt].openZonesCntEDSD2)
			partitionRT[prt].partitionTimers[ENTRY_DELAY2_TIMER].timerFSM = NOT_STARTED;
		//
		// check for ARM partition commands
		if (partitionRT[prt].changed & CHG_NEW_CMD) {
			//partitionRT[prt].changed &= ~CHG_NEW_CMD;
			if (!armPartition(prt, partitionRT[prt].targetArmStatus)) 					// if successfull arm (0 = success)
				partitionRT[prt].armStatus = partitionRT[prt].targetArmStatus;			// armed successfully
			else
				partitionRT[prt].targetArmStatus = partitionRT[prt].armStatus;			// no change in arm status
			//publishArmStatus(prt);
		}
		//
		// publish and print results
		// printZonesSummary(prt);
		// publishAll(prt);
		// mark done with this partition
		partitionRT[prt].changed = 0;													// mark as processed
	}
	// siren control
	processAlarm(alarm);
	//printParttionsSummary(); // printing moved to alarmJSON
}
