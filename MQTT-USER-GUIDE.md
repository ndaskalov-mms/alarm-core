# Alarm Core MQTT User Guide

This guide explains how to configure and control Alarm Core by publishing MQTT messages. It is intended for alarm users and integrators, not developers.

## Before you start

- Connect Alarm Core and your MQTT client to the same broker.
- Use the broker address, port, and credentials configured for your installation.
- Publish the examples below as **JSON**. MQTT topics are case-sensitive.
- The current commands use the `/cmnd` suffix. Older `/control` topic examples do not match the current routes.
- Configure a zone, partition, or output before sending commands to it. Names in commands must match configured names.

For example, with Mosquitto clients:

```text
mosquitto_pub -h <broker-host> -p 1883 -t /alarm/partitions/cmnd -m '{"pName":"Main Floor","arm_method":"disarm"}'
```

Add your broker username/password options if your broker requires them.

## Topics at a glance

| Topic | What to publish |
|---|---|
| `/alarm/config` | Full configuration JSON, including zones, partitions, outputs, and global options |
| `/alarm/zones/cmnd` | Zone command object |
| `/alarm/partitions/cmnd` | Partition arm/disarm object |
| `/alarm/outputs/cmnd` | Output (PGM) command object |
| `/alarm/global_options/cmnd` | Global-options JSON patch |

There are no separate configuration topics for zones, partitions, or outputs; configure them through `/alarm/config`. State-topic names exist in the firmware, but this guide's current incoming routes do not provide commands on those topics.

## Configure the alarm

Publish a JSON object to `/alarm/config`. Include any sections you want to configure. Each entity is an object in its section's array; the following is an abbreviated example:

```json
{
  "zones": [
	{
	  "zName": "Front Door",
	  "zBRD": 0,
	  "zID": 1,
	  "zType": "ENTRY_DELAY1",
	  "zPartn": 1,
	  "zAlarmT": "STEADY_ALARM",
	  "zBypEn": true,
	  "zStayZ": true
	}
  ],
  "partitions": [
	{
	  "pName": "Main Floor",
	  "pIdx": 1,
	  "pValid": true,
	  "pED1Intvl": 30,
	  "pED2Intvl": 45,
	  "pExitDly": 60
	}
  ],
  "pgms": [
	{
	  "pgmValid": true,
	  "pgmName": "Relay1",
	  "pgmBrd": 0,
	  "pgmID": 0,
	  "pgmPlsLen": 1000,
	  "pgmInvert": false,
	  "pgmOut": "off"
	}
  ]
}
```

Configuration objects can contain only the fields you want to set. Common keys include:

- **Zone:** `zName`, `zBRD`, `zID`, `zType`, `zPartn`, `zAlarmT`, `zBypEn`, `zStayZ`, `zFrceEn`, `zDlyTRM`, `zTmprGlb`, `zTmprOPT`, `zAmskGlb`, `zAmskOpt`.
- **Partition:** `pName`, `pIdx`, `pValid`, `pFrceOnRegArm`, `pFrceOnStayArm`, `pED2znFollow`, `pAlrmOutEn`, `pAlrmTime`, `pNoCutOnFire`, `pAlrmRecTime`, `pED1Intvl`, `pED2Intvl`, `pExitDly`, and `pFollow1` through `pFollow8`.
- **Output/PGM:** `pgmValid`, `pgmName`, `pgmBrd`, `pgmID`, `pgmPlsLen` (milliseconds), `pgmInvert`, and `pgmOut` (`"on"`, `"off"`, or `"pulse"`).

Zone types include `DISABLED`, `INSTANT`, `ENTRY_DELAY1`, `ENTRY_DELAY2`, `FOLLOW`, `STAY_DELAY1`, `STAY_DELAY2_ANTI_MASK`, and the `H24_*` types. Alarm types are `STEADY_ALARM`, `SILENT_ALARM`, `PULSED_ALARM`, and `REPORT_ALARM`. Tamper and anti-mask options are `DISABLE`, `TROUBLE_ONLY`, `ALARM_WHEN_ARMED`, and `ALARM`.

## Arm or disarm a partition

Publish to `/alarm/partitions/cmnd`. Use the configured partition name and one of these `arm_method` values:

- `disarm`
- `arm` (regular arm)
- `arm_force`
- `arm_stay`
- `arm_instant`

Example:

```json
{"pName":"Main Floor","arm_method":"arm_stay"}
```

**Current firmware note:** the parser currently maps `arm_stay` and `arm_instant` to the opposite internal modes. Until that is corrected in a firmware update, do not rely on those two values to select the intended mode.

## Control a zone

Publish to `/alarm/zones/cmnd`. Include the configured zone name as `zName` and one or more boolean command fields. Omitted fields are left unchanged:

- `bypass`: `true` bypasses; `false` unbypasses.
- `open`: `true` signals open; `false` signals closed.
- `tamper`: `true` signals tamper active; `false` clears it.
- `anti-mask`: `true` signals anti-mask active; `false` clears it.

Example:

```json
{"zName":"Front Door","bypass":true}
```

`open`, `tamper`, and `anti-mask` set simulated zone conditions in the alarm software; they do not physically open a contact or manipulate a sensor. Use them only when that behavior is intended.

## Control an output (PGM)

Configure the output first, then publish to `/alarm/outputs/cmnd` with its exact configured name and an output value:

```json
{"pgmName":"Relay1","pgmOut":"on"}
```

`pgmOut` accepts `on`, `off`, or `pulse`. For example, to switch it off:

```json
{"pgmName":"Relay1","pgmOut":"off"}
```

## Change global options

Publish supported global-option fields directly as a JSON object to `/alarm/global_options/cmnd`. For example:

```json
{"TroubleLatch":true,"TamperOpts":"TROUBLE_ONLY"}
```

Other supported fields include `MaxSlaves`, `RestrSprvsL`, `RestrTamper`, `RestrACfail`, `RestrBatFail`, `RestrOnBell`, `RestrOnBrdFail`, `RestrOnAmask`, `TamperBpsOpt`, `AntiMaskOpt`, and `RfSprvsOpt`.

## Troubleshooting

- Confirm that the topic is spelled exactly as shown and ends in `/cmnd` where applicable.
- Make sure the JSON is valid and values use the correct type (`true`/`false` without quotes for booleans; quoted strings for names and options).
- Make sure the zone, partition, or output exists and its configured name matches the command exactly.
- Check the Alarm Core logs and broker connection if a command is not applied. The current command interface does not send an MQTT acknowledgement payload.
