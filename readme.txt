# alarm-core

Alarm core logic with JSON-driven configuration and MQTT command handling.

For user-facing MQTT setup and command examples, see [MQTT User Guide](MQTT-USER-GUIDE.md).

## JSON handling architecture

The project processes JSON through three layers:

1. **Transport/routing**: `MqttProcessor` (`alarm-core-mqtt.h`)
2. **Parsing/mapping**: `alarmJSON` (`src/alarm-core-JSON.h`)
3. **Domain state/actions**: `Alarm` (`src/alarm-core-class.h`, `src/alarm-core-logic.h`)

The low-level JSON tokenizer/parser is from `esp-json-parser` (`json_parser.h`, `json_parser-code.h`).

---

## Core classes and responsibilities

### `alarmJSON`

Owns the JSON parsing workflow and writes parsed values into `Alarm`.

- **Constructor**
  - `alarmJSON(Alarm& alarm, alarmPrinter& printer)`

- **Main entry points**
  - `int processConfigJsonPld(const char* jsonBuffer, size_t length)`
    - Parses configuration JSON (`globalOptions`, `zones`, `partitions`, `pgms`, `keyswitches`).
  - `bool processControlJsonPld(const char* jsonBuffer, size_t length, ALARM_DOMAINS_t domain)`
    - Parses control/config payload by explicit domain (`ZONES_CMD`, `PARTITIONS_CMD`, etc.).

- **Domain parsers**
  - `parseGlobalOptionsCfg(...)`
  - `parseZoneCfg(...)` and `parseZoneCmd(...)`
  - `parsePartitionCfg(...)` and `parsePartitionCmd(...)`
  - `parsePgmCfg(...)` and `parsePgmCmd(...)`

- **Helpers**
  - `parseJSONval(...)` (typed key extraction)
  - `parse_object(...)` (processor-table driven parsing)
  - `patch_db_item(...)` (patch only fields present in JSON)

It uses processor tables from `src/alarm-core-json-val-parsers.h`, including `zoneCfgKeyValProcessors`, `zoneCmdKeyValProcessors`, `partitionKeyValProcessors`, `partitionCmdKeyValProcessors`, `gOptsKeyValProcessors`, and `pgmKeyValProcessors`.

---

### `MqttProcessor`

Routes incoming MQTT messages to appropriate JSON processing methods.

- `MqttProcessor(alarmJSON& jsonParser, Alarm& alarm)`
- `processIncomingMQTTmsg(...)` matches the topic against the route table and calls its handler.
- `processControlJsonPld(...)` dispatches command/config patches by `ALARM_DOMAINS_t`.
- Both MQTT client backends subscribe from this same route table.

## MQTT topics and payloads

Topics use the `/cmnd` suffix for commands. The currently routed topics are:

| Topic | Purpose | Payload shape |
|---|---|---|
| `/alarm/config` | Full configuration, including optional `globalOptions`, `zones`, `partitions`, and `pgms` sections | JSON object containing one or more configuration sections |
| `/alarm/zones/cmnd` | Zone commands | One object with `zName` and one or more command booleans |
| `/alarm/partitions/cmnd` | Partition arm/disarm command | One object with `pName` and `arm_method` |
| `/alarm/outputs/cmnd` | PGM/output command | One object with `pgmName` and `pgmOut` |
| `/alarm/global_options/cmnd` | Global-options configuration patch | One object containing supported global-option keys |

There are no separately routed zone, partition, or PGM configuration topics. Configure those entities through their arrays in `/alarm/config`. Although state-topic constants are defined, state topics are not currently in the incoming route table.

### Full configuration

`/alarm/config` accepts a JSON object with configuration sections. For example:

```json
{
  "zones": [
    {"zName":"Front Door","zBRD":0,"zID":1,"zType":"ENTRY_DELAY1","zPartn":1,"zAlarmT":"STEADY_ALARM","zBypEn":true}
  ],
  "partitions": [
    {"pName":"Main Floor","pIdx":1,"pValid":true,"pED1Intvl":30,"pExitDly":60}
  ],
  "pgms": [
    {"pgmValid":true,"pgmName":"Relay1","pgmBrd":0,"pgmID":0,"pgmPlsLen":1000,"pgmInvert":false,"pgmOut":"off"}
  ]
}
```

Zone configuration uses keys such as `zName`, `zBRD`, `zID`, `zType`, `zPartn`, `zAlarmT`, `zBypEn`, `zStayZ`, and `zAmskOpt`. Partition configuration uses `pName`, `pIdx`, timing/options keys such as `pED1Intvl` and `pExitDly`, and optional follow keys `pFollow1` through `pFollow8`. PGM configuration uses `pgmValid`, `pgmName`, `pgmBrd`, `pgmID`, `pgmPlsLen` (milliseconds), `pgmInvert`, and `pgmOut` (`"on"`, `"off"`, or `"pulse"`). Configuration parsers patch only fields present in each object.

### Zone commands

Send to `/alarm/zones/cmnd`. `zName` is required. Supported boolean fields can be combined; omit a field to leave that action unchanged:

- `bypass`: `true` bypasses; `false` unbypasses.
- `open`: `true` signals open; `false` signals closed.
- `tamper`: `true` signals tamper active.
- `anti-mask`: `true` signals anti-mask active.

The zone status actions set one exclusive state. Tamper-off and anti-mask-off commands remain unimplemented; a new defined state replaces the previous one. User commands and adapters both use `modifyZn`, so applications must ensure that user-supplied test states do not masquerade as real sensor reports.

```json
{"zName":"Front Door","bypass":true}
```

### Partition commands

Send to `/alarm/partitions/cmnd` with `pName` and `arm_method`. Accepted methods are `disarm`, `arm`, `arm_force`, `arm_stay`, and `arm_instant`.

```json
{"pName":"Main Floor","arm_method":"arm_stay"}
```

### PGM/output commands

Send to `/alarm/outputs/cmnd` with an existing configured `pgmName` and `pgmOut` set to `"on"`, `"off"`, or `"pulse"`.

```json
{"pgmName":"Relay1","pgmOut":"pulse"}
```

### Global-options patch

Send supported global-option fields directly as an object to `/alarm/global_options/cmnd`. For example:

```json
{"TroubleLatch":true,"TamperOpts":"TROUBLE_ONLY"}
```

Routing table (`MqttProcessor::mqttRoutes[]` in `alarm-core-mqtt.h`) is the source of truth for incoming topic names and domains.

---

### `Alarm`

Domain model and command executor.

Used by JSON layer for:

  - lookup/create entities:
  - `getZoneIndex`, `addZone`
  - `getPartitionIndex`, `addPartition`
  - `getPgmIndex`, `addPgm`

- command execution:
  - `modifyZn(...)` (zone command application)
  - `modifyPgm(...)` (PGM output command)
  - `trigerArm(...)` (partition arm/disarm target)

State is stored in internal DB structs:
- `zonesDB[]`, `zonesRT[]`
- `partitionDB[]`, `partitionRT[]`
- `pgmsDB[]`
- `alarmGlobalOpts`

### Sensor zone updates

Adapters track sensor availability and translate their observations into a single exclusive zone state using the existing `modifyZn` commands. Before the first defined sensor report, and when communication is known to be lost, an adapter must send `ZONE_AMASK_ON_CMD`; reconnecting alone does not establish a sensor state. A fresh defined sensor observation supplies the next state. Separately reported physical anti-mask must not be cleared merely because communication recovers.

Known limitation: the existing core does not clear a prior zone trouble or alarm on every transition between non-closed states. For example, anti-mask trouble can remain after an open report. The intended clearing and latching behavior needs to be agreed before changing alarm logic.

Apply adapter updates in the alarm loop's owning context; queue transport callbacks if they run concurrently. Initialize every mapped sensor zone before processing arming commands and notify its adapter when the data path fails. Event-only devices can miss transmissions without this being detectable; a retained or delayed MQTT payload must not be treated as fresh unless the application can establish its validity.

`src/alarm-core-hardware-sink.h` supplies callbacks connecting the RF adapter and Zigbee contact updates to `Alarm`. Call `initializeZone` after the zone and partition are configured, `markZoneStale` on known loss, and use `getZoneStatus` for adapter diagnostics. `observeTamper`, `observeAntiMask`, and `observeZone` accept explicit observations. A fault-clear report without a fresh contact report leaves the effective state anti-mask until a fresh contact arrives. If independently reported physical anti-mask and tamper are both active, the adapter currently selects anti-mask as the exclusive state. `CommandDispatched` indicates that the legacy void `modifyZn` was called, not an acknowledgement; `Alarm::getZoneState` can read the core's effective state.

For RF, `src/alarm-core-rf-adapter.h` maps configured exact `Data` strings to contact events or a retriggerable PIR
hold timer. The caller supplies `AlarmRfAdapter::SensorConfig` entries, owns the slot storage and code strings,
must call `tick` regularly with a monotonic modulo-32-bit millisecond clock, and must check adapter results
and the sink's `failed()` status. The existing Windows `WinTimers::millis()` resets at midnight and is not
suitable for this timer.

`src/alarm-core-zigbee-adapter.h` parses `ZbReceived` contact and battery fields as partial updates.
Configure each bridge's short address, endpoint, alarm zone and contact polarity explicitly;
a contact callback is required. Short addresses may change, and IEEE-to-short-address discovery and tamper
decoding are not implemented. Battery callbacks are optional diagnostics and do not restore availability.

Hardware adapters and MQTT topic/configuration integration are not automatically enabled by this interface.
The application must configure device mappings, extract RF `Data`, route bridge messages, handle errors, and
service any PIR timers. Do not use the interface as a substitute for testing the actual sensors 
and communication path.

---

## Interaction wiring

The application wires the MQTT processor, JSON parser, and alarm model through injected references.

Dependency chain:

`MqttProcessor` -> `alarmJSON` -> `Alarm`

---

## Call flow summary

1. MQTT message arrives: `(topic, payload, length)`.
2. `processIncomingMQTTmsg(...)` matches an exact topic in `MqttProcessor::mqttRoutes[]`.
   - `/alarm/config` calls `processConfigJsonPld(...)`.
   - Domain routes call `processControlJsonPld(...)` with their configured domain.
3. `alarmJSON` parses JSON using processor tables and domain-specific handlers.
4. `Alarm` is updated (configuration patch) or a command is applied (for example `modifyZn`, `modifyPgm`, or `trigerArm`).
