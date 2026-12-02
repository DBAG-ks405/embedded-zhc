// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
#pragma once

// Shared Tuya converters. Every device that pulls from here should
// carry a `// Tier 2: shared tuya converters` comment + a
// `// z2m-source:` provenance line.

#include "zhc/runtime/definition.hpp"
#include "zhc/types.hpp"
#include "zhc/zcl/tuya_dp.hpp"

namespace zhc::tuya {

// ── fz_tuya_mcu_sync_time ─────────────────────────────────────────
//
// Matches `manuSpecificTuya` (0xEF00) cluster-specific command 0x24
// (`mcuSyncTime`). On match, fires `RuntimeContext::tuya_sync_time`
// with the device index + the inbound transaction sequence number so
// the adapter can craft the reply using its own radio API.
//
// The converter itself emits nothing and always returns true —
// matching claims the frame so the "unhandled" hook doesn't fire for
// this routine chatter.
//
// z2m-source: tuya.ts `fz.tuya_set_time_request`.
bool fz_tuya_mcu_sync_time(const DecodedMessage& msg,
                             const FzConverter& self,
                             const PreparedDefinition& def,
                             RuntimeContext& ctx,
                             FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);

extern const FzConverter kFzTuyaMcuSyncTime;

// ── time_start ─────────────────────────────────────────────────────
//
// The epoch a Tuya MCU's mcuSyncTime answer is given in: 0 = no answer,
// 1 = seconds since 1970, 2 = since 2000. The def's own `tuya_time_start`
// wins; otherwise the device's manufacturerName (or zigbeeModel) is looked
// up among the fingerprints z2m gives `tuyaBase({timeStart})`. The generator
// never emitted the field, so ~290 definitions -- the Tuya ZTH08 LCD
// sensor among them -- left their devices asking for the time unanswered.
//
// z2m-source: tuya.ts `tuyaBase` (v26.105.0, 100 definitions).
std::uint8_t time_start(const PreparedDefinition& def,
                        const char* manufacturer_name,
                        const char* model_id);

// ── force_time_updates ─────────────────────────────────────────────
//
// z2m's `tuyaBase({forceTimeUpdates: true})`: "allow force updating for
// device with a very bad clock -- every hour when a message is received the
// time will be updated". True when the device's manufacturerName (or
// zigbeeModel) is among the fingerprints of such a definition (65 of them,
// 180 names), looked up the way time_start() does. It says only that the hub
// should push the time unasked; the epoch still comes from time_start(), and
// z2m pushes nothing while that is "off". `def` is not consulted: no
// definition field overrides the table (there is only `tuya_time_start`).
//
// z2m-source: tuya.ts `tuyaBase` (v26.139.0).
bool force_time_updates(const PreparedDefinition& def,
                        const char* manufacturer_name,
                        const char* model_id);

// ── fz_tuya_datapoints ─────────────────────────────────────────────
//
// Meta-driven generic for the ~287 Tuya devices that use the DP-stream
// pattern. Each device's `FzConverter::user_config` points at a
// `TuyaDatapointMap` that maps dp_ids to output keys, types, scaling,
// and (optional) enum lookup tables.
//
// Decoding path:
//   - Unknown dp_id → silently skipped.
//   - Malformed payload (wrong length for declared type) → skipped;
//     other DPs in the same frame still processed.
//   - `divisor > 1` on Numeric → emit Float = raw / divisor.
//   - `enum_table` non-null on Enum → emit StringRef from lookup;
//     unmapped enum values drop.
//
// z2m-source: tuya.ts `fz.datapoints`.

struct TuyaEnumEntry {
    std::uint64_t value;
    const char*   label;
};

struct TuyaDpMapEntry;

// Multi-key expander for a datapoint whose payload carries SEVERAL values.
//
// The stock decode path maps one datapoint to one key. A handful of Tuya
// datapoints instead pack a whole record set into one Raw payload — three
// phases of voltage/current/power, or a list of threshold/enable pairs — and
// z2m models each with a bespoke converter emitting many keys at once.
// Rather than bolt each of those onto `TuyaDpType`, an entry may carry an
// expander: when set, it is called INSTEAD of the built-in per-type emit and
// is free to put as many keys as it likes.
//
// `e.expand_cfg` carries whatever static table the expander needs.
// Return false to abstain (malformed payload) exactly like the built-ins.
using TuyaDpExpandFn = bool (*)(const TuyaDpMapEntry& e,
                                 const Value& raw,
                                 RuntimeContext& ctx,
                                 FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);

struct TuyaDpMapEntry {
    std::uint8_t         dp_id;
    const char*          out_key;
    TuyaDpType           type;
    std::int32_t         divisor;      // 0 / 1 → integer pass-through;
                                         //  >1 → raw/divisor as Float;
                                         //  <0 → raw * abs(divisor) as Int.
    const TuyaEnumEntry* enum_table;   // optional, used when type == Enum
    std::uint8_t         enum_count;
    std::uint16_t        flags{0};     // kTuyaDpFlag* bits (bit 0 = invert Bool)
    // Float divisor for fractional scaling (e.g. fl-oz → L = /33.814).
    // Non-zero takes precedence over the int `divisor`. Decode emits
    // Float = raw / divisor_f. Encode multiplies input by divisor_f
    // and rounds. Default 0.0 preserves int-divisor semantics for
    // every existing port (638+ generated cpps unaffected).
    float                divisor_f{0.0f};
    // Optional multi-key expander (see TuyaDpExpandFn). Trailing defaults so
    // every existing positional initialiser stays valid.
    TuyaDpExpandFn       expand{nullptr};
    const void*          expand_cfg{nullptr};
};

// ── expander payload descriptors ─────────────────────────────────────

// Per-phase key triple for the `phaseVariant2WithPhase` expander. Static
// storage so the emitted keys are plain StringRefs with no arena use.
struct TuyaPhaseKeys {
    const char* voltage;
    const char* current;
    const char* power;
};

// One record in a packed threshold blob (z2m `parseThresholds`). The blob is
// a flat sequence of 4-byte records: [id, enabled, value_hi, value_lo].
// `value_key` may be null for a flag-only record, `enabled_key` for a value-only one.
struct TuyaThresholdDef {
    std::uint8_t id;
    const char*  enabled_key;
    const char*  value_key;
};

struct TuyaThresholdTable {
    const TuyaThresholdDef* defs;
    std::uint8_t            count;
};

inline constexpr std::uint8_t kTuyaDpFlagInvertBool     = 0x01;
// Cover position inverted — emit `100 - raw` so 0=closed, 100=open
// aligns with z2m regardless of which way the Tuya firmware counts.
inline constexpr std::uint8_t kTuyaDpFlagInvertPosition = 0x02;
// Thermostat schedule — the raw DP bytes are a packed 4-period
// day schedule: 4× [hour:1][minute:1][temp*2:1]. Decode emits a
// formatted string `"HH:MM/T.T HH:MM/T.T HH:MM/T.T HH:MM/T.T"`.
// Works only on DPs whose declared type is Raw / String (BytesRef
// on the wire). tz encode is not implemented yet — see §T2 in the
// parity plan.
inline constexpr std::uint8_t kTuyaDpFlagScheduleDay    = 0x04;
// Bool DP fanned out to a string key via `enum_table` — z2m
// `valueConverterBasic.lookup({heat: true, off: false})` over a boolean
// datapoint. The DP arrives as a 1-byte Bool on the wire (decode produces
// ValueType::Bool), so a plain Enum entry would abstain (it expects Uint).
// With this flag set on a `type == Bool` entry, the boolean is matched
// against `enum_table` keyed 0 (false) / 1 (true) and the StringRef label
// is emitted. Honours kTuyaDpFlagInvertBool first. Lets a single bool DP
// fan to both an on/off `state` row and a "heat"/"off" `system_mode` row.
inline constexpr std::uint8_t kTuyaDpFlagBoolEnum       = 0x08;
// Enum DP fanned out to a boolean key. The DP arrives as an Enum (Uint on
// the wire). With this flag set on a `type == Enum` entry, the raw value is
// matched against `enum_table`: a hit emits Bool `true`, a miss emits Bool
// `false` (still consuming the DP). This lets a single state enum DP fan to
// both a string `smoke_state` row (plain Enum entry, full table) and a
// boolean `smoke` alarm row (this flag, table listing only the alarm value)
// — z2m `from: (v) => ({smoke: state === "alarm", smoke_state: state})` over
// one Tuya enum DP on smoke / gas / leak detectors. Honours
// kTuyaDpFlagInvertBool (inverts the final boolean) for symmetry.
inline constexpr std::uint8_t kTuyaDpFlagEnumBool       = 0x10;
// Moes weekly "Program" schedule (Tuya DP101 `moesSchedule`, BHT-002 family).
// The raw DP is a 36-byte payload = 3 day-groups [weekdays, saturday, sunday],
// each group = 4 periods, each period = 3 bytes [hour:1][minute:1][temp*2:1]
// (temperature = byte / 2.0, 0.5 °C steps). Decode emits ONE round-trippable
// string under key `program`:
//   "<wd_p1..p4> | <sat_p1..p4> | <sun_p1..p4>"
// with each period formatted "HH:MM/T.t" (same shape as kTuyaDpFlagScheduleDay)
// and groups joined by " | ". Encode parses that string back to the 36 bytes
// and sends the whole DP atomically (stateless — no shadow merge). Works on a
// Raw DP (BytesRef on the wire). See codec in tuya/_shared.cpp.
inline constexpr std::uint8_t kTuyaDpFlagMoesSchedule   = 0x20;
// Lookup over a NUMERIC datapoint — z2m `valueConverterBasic.lookup({normal: 0,
// scanning: 1, ...})` with plain numbers (no `tuya.enum()`), which upstream
// sends and receives as datapoint type 2 (s32) rather than 4 (enum). The wire
// value arrives as ValueType::Int, so a plain Enum entry would abstain. With
// this flag set on a `type == Numeric` entry the value is matched against
// `enum_table` and the StringRef label is emitted (unmapped values abstain,
// as upstream); encode maps the label back and sends it as a 4-byte Numeric.
inline constexpr std::uint8_t kTuyaDpFlagNumericLookup  = 0x40;
// Saswell SEA801/SEA802 day schedule (z2m legacy dataPoints 109, 123..129).
// The TRV REPORTS each day on its own Raw DP, 123..129 = Sunday..Saturday:
//   [mode:1] + 4 periods × [minutes since midnight:2 BE][temp×10:2 BE]
// (mode 4 = "7 day"). Decode emits "HH:MM/T.t HH:MM/T.t HH:MM/T.t HH:MM/T.t"
// under the entry's key. It TAKES a day on ONE DP, 109:
//   [day bitmap:1, bit0 = Sunday][mode = 4] + the same 4 periods,
// so encode derives the day from the entry's dp_id (123..129) and sends DP 109.
// Encode accepts 1..4 strictly ascending periods, 5..30 °C, and pads to four
// with the last period as z2m does. Put the flag on the seven day entries only.
inline constexpr std::uint8_t kTuyaDpFlagSaswellSchedule = 0x80;
// Signed 8-bit NUMERIC datapoint — z2m `valueConverter.twosComplement8Bit` /
// `twosComplement8BitScaled10x` (twosComplementWithBitsizeScaled(8[, 10])).
// Decode: a value >= 128 is v - 256, then the usual divisor. Encode: the
// scaled value + 256 when negative. ZS-300Z calibrations, ZG-103Z axes.
inline constexpr std::uint16_t kTuyaDpFlagSigned8       = 0x100;
// Signed 16-bit NUMERIC datapoint whose upper word is junk — z2m
// `(v << 16) >> 16` (ZT08 temperatures: 0x0000FFF6 = -1.0 °C). Decode only:
// the low 16 bits as int16_t, then the usual divisor. Read-only DPs.
inline constexpr std::uint16_t kTuyaDpFlagSigned16      = 0x200;

struct TuyaDatapointMap {
    const TuyaDpMapEntry* entries;
    std::uint8_t          count;
};

// Derive an expose table from a datapoint map, for the generated definitions
// that ship a map and no exposes (`.exposes=nullptr`): without it the web UI
// and Home Assistant see an empty device. One expose per distinct key, in
// map order; Raw and Bitmap datapoints have no UI shape and are skipped.
// Types follow the datapoint (Bool -> Binary, Enum -> Enum with the table's
// labels, Numeric -> Numeric, String -> String; the BoolEnum / EnumBool fan-
// out flags are honoured). Access is a guess by key name: known sensor keys
// (temperature, battery, contact, action, ...) publish only, everything else
// is writable, since a setpoint shown read-only is worse than a sensor shown
// writable. Units come from the same key table. `labels` is scratch storage
// for the enum label pointers; it must outlive `out`. Returns the count.
// ponytail: heuristic access; the generator emitting z2m's own access bits
// and units into the definitions replaces this.
std::size_t exposes_from_dp_map(const TuyaDatapointMap& map, Expose* out, std::size_t cap,
                                const char** labels, std::size_t labels_cap);

bool fz_tuya_datapoints(std::span<const TuyaDpRecord> dps,
                         const DecodedMessage& msg,
                         const FzConverter& self,
                         const PreparedDefinition& def,
                         RuntimeContext& ctx,
                         FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);

extern const FzConverter kFzTuyaDatapoints;

// True when one of `def`'s datapoint maps (any converter running
// fz_tuya_datapoints) has an entry for `dp_id`. The hub asks it to retire a
// raw `dp_<id>` value it saved while that datapoint was still unmapped.
bool definition_decodes_dp(const PreparedDefinition& def, std::uint8_t dp_id);

// ── Non-DP Tuya converters ─────────────────────────────────────────

bool fz_tuya_power_on_behavior(const DecodedMessage& msg,
                                 const FzConverter& self,
                                 const PreparedDefinition& def,
                                 RuntimeContext& ctx,
                                 FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);
extern const FzConverter kFzTuyaPowerOnBehavior;

bool fz_tuya_indicator_mode(const DecodedMessage& msg,
                              const FzConverter& self,
                              const PreparedDefinition& def,
                              RuntimeContext& ctx,
                              FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);
extern const FzConverter kFzTuyaIndicatorMode;

// genOnOff 0x8001 → backlight_mode {0 off, 1 normal, 2 inverted}
// (z2m tuyaFz.backlight_mode_off_normal_inverted). Pairs with
// kTzTuyaBacklightMode; never wire together with kFzTuyaIndicatorMode.
bool fz_tuya_backlight_mode(const DecodedMessage& msg,
                             const FzConverter& self,
                             const PreparedDefinition& def,
                             RuntimeContext& ctx,
                             FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);
extern const FzConverter kFzTuyaBacklightMode;

bool fz_tuya_operation_mode(const DecodedMessage& msg,
                              const FzConverter& self,
                              const PreparedDefinition& def,
                              RuntimeContext& ctx,
                              FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);
extern const FzConverter kFzTuyaOperationMode;

// ── Unified Tuya action converter ──────────────────────────────────
//
// One decoder for every cmd a Tuya scene switch / button remote / bound
// controller can send on cluster genOnOff:
//
//   cmd 0x00 / 0x01 / 0x02 — off / on / toggle (bound-controller mode)
//   cmd 0xFD `tuyaAction`  — byte → "single" / "double" / "hold"
//   cmd 0xFC `tuyaAction2` — byte → "rotate_right" / "rotate_left"
//
// Two pre-baked converters with different output formats:
//
//   kFzTuyaActionFlat  — emits bare `"single"`, `"off"`, `"rotate_right"`,
//                         … . Use for single-endpoint devices: TS0041,
//                         TS0041A, TS004F rotaries, bound on/off remotes.
//
//   kFzTuyaActionPerEp — emits `"1_single"`, `"2_off"`, `"3_rotate_right"`,
//                         … keyed by src_endpoint. Use for multi-button
//                         scene switches: TS0042, TS0043, TS0044, TS0045.
//
// Three legacy symbols kept for back-compat with auto-generated device
// files (they reference these by name). All three are independent
// FzConverter instances pointing at the same unified decode function:
//
//   kFzTuyaOnOffAction  ≡ kFzTuyaActionFlat   (was on/off/toggle only)
//   kFzTuyaMultiAction  ≡ kFzTuyaActionFlat   (was 0xFD+0xFC only)
//   kFzTuyaButtonAction ≡ kFzTuyaActionPerEp  (was 0xFD only)
//
// Net change vs legacy code:
//   - kFzTuyaOnOffAction now also handles 0xFD / 0xFC (free fix for
//     scene switches that the generator wrongly bound to it).
//   - Direction switched from ServerToClient to ClientToServer to match
//     actual Tuya wire frames (real devices send fc bit 3 = 0).
//
// z2m-sources: lib/tuya.ts `fz.on_off_action`, `fz.multi_action`.
//
// New code MUST use the canonical names. The legacy names are kept
// only to spare the ~70 auto-generated files from touch-and-regen
// churn; the `zhc_legacy_tuya_action_guard` CMake test pins the
// usage count so new occurrences fail CI.

// Canonical — preferred.
extern const FzConverter kFzTuyaActionFlat;
extern const FzConverter kFzTuyaActionPerEp;

// LEGACY: prefer kFzTuyaActionFlat. Same configured behaviour.
extern const FzConverter kFzTuyaOnOffAction;
// LEGACY: prefer kFzTuyaActionFlat. Same configured behaviour.
extern const FzConverter kFzTuyaMultiAction;
// LEGACY: prefer kFzTuyaActionPerEp. Same configured behaviour.
extern const FzConverter kFzTuyaButtonAction;

// Decode the Tuya-private `tuyaAction` command (genOnOff cmd 0xFD) as a
// scene selector (distinct from the action converters above):
//   body = { value:u8, data:buffer }
//   action       = "switch_scene"
//   action_scene = value
// z2m-source: lib/tuya.ts `fz.switch_scene`.
bool fz_tuya_switch_scene(const DecodedMessage& msg,
                           const FzConverter& self,
                           const PreparedDefinition& def,
                           RuntimeContext& ctx,
                           FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);
extern const FzConverter kFzTuyaSwitchScene;

extern const FzConverter kFzIgnoreTuyaSetTime;

// ── tz_tuya_datapoints (write path) ────────────────────────────────
//
// Inverse of `fz_tuya_datapoints`. Looks up the DP map entry by input
// key, encodes a manuSpecificTuya (0xEF00) cmd 0x00 (setData) frame:
//   header: [fc=0x01][tsn=0x00 placeholder][cmd=0x00]
//   body:   [seq_be:2=0x00 0x01][dp_id:1][dp_type:1][len_be:2][value:N]
//
// Value encoding:
//   Bool     — 1 byte (0x00 / 0x01, honours kTuyaDpFlagInvertBool)
//   Numeric  — 4 bytes big-endian s32 (multiplied by divisor — or,
//              when divisor is negative, divided by abs(divisor))
//   Enum     — 1 byte (looked up in enum_table by input StringRef;
//              numeric inputs pass through as-is)
//
// The converter's user_config points at the same `TuyaDatapointMap`
// used by the fz side. `TzConverter::key = nullptr` makes it claim any
// key that the map lists.
bool tz_tuya_datapoints(std::string_view key,
                         const Value& input,
                         const TzConverter& self,
                         const PreparedDefinition& def,
                         RuntimeContext& ctx,
                         std::span<std::uint8_t> out,
                         std::size_t& out_size);
extern const TzConverter kTzTuyaDatapointsProto;

// ── Tuya non-DP attribute writes ─────────────────────────────────
//
// Aqara-style attribute writes on `genOnOff` for Tuya devices that
// expose these features via the private 0x80xx attribute range
// (vs. the DP stream). Data-driven via the generic `ZclWriteSpec`.
//
// z2m-source: lib/tuya.ts tz.power_on_behavior / operation_mode /
//             indicator_mode / child_lock.
extern const TzConverter kTzTuyaPowerOnBehavior;   // attr 0x8002 enum
extern const TzConverter kTzTuyaOperationMode;     // attr 0x8004 enum
extern const TzConverter kTzTuyaIndicatorMode;     // attr 0x8001 enum
extern const TzConverter kTzTuyaBacklightMode;     // attr 0x8001 enum off/normal/inverted
extern const TzConverter kTzTuyaChildLock;         // attr 0x8000 bool

// ── manuSpecificTuya3 cluster (ID 0xE001, ZHC name "manuSpecificTuya2") ──
//
// Used by Tuya `tuyaOnOff({switchType: true})` and friends. Attributes:
//   0xD010 powerOnBehavior  (ENUM8)
//   0xD020 switchMode       (ENUM8)
//   0xD030 switchType       (ENUM8: 0=toggle, 1=state, 2=momentary)
//
// z2m-source: lib/tuya.ts tuyaFz.switch_type / tuyaTz.switch_type.
extern const FzConverter kFzTuyaSwitchType;
extern const TzConverter kTzTuyaSwitchType;
// powerOnBehavior {off, on, previous}, as tuyaLight({powerOnBehavior: true}).
// z2m-source: lib/tuya.ts tuyaFz.power_on_behavior_2 / tuyaTz.power_on_behavior_2.
extern const FzConverter kFzTuyaPowerOnBehavior2;
extern const TzConverter kTzTuyaPowerOnBehavior2;

// ── tuyaLight extras ─────────────────────────────────────────────────
//
// kFzTuyaBrightness: genLevelCtrl attr 0xF000 (0-1000) → brightness 0-254
// (z2m tuyaFz.brightness rounds to 0-255; 1000 is clamped to 254 here, the
// light's range). Wire next to the generic brightness decode.
// kTzTuyaDoNotDisturb: lightingColorCtrl cmd 0xFA tuyaDoNotDisturb [enable].
// kTzTuyaColorPowerOnBehavior: lightingColorCtrl cmd 0xF9 tuyaOnStartUp,
// {initial, previous, customized} → mode u16 LE = value × 256 + 10 zero bytes.
// Both writes are commands the light never echoes back.
// z2m-source: lib/tuya.ts tuyaFz.brightness, tuyaTz.do_not_disturb,
//             tuyaTz.color_power_on_behavior.
extern const FzConverter kFzTuyaBrightness;
extern const TzConverter kTzTuyaDoNotDisturb;
extern const TzConverter kTzTuyaColorPowerOnBehavior;
// kFzTuyaMinBrightness / kTzTuyaMinBrightness: tuyaLight({minBrightness:
// "attribute"}) — genLevelCtrl attr 0xFC00 (uint16) holds the minimum
// brightness in its high byte and the maximum in its low byte; min_brightness
// 1-255 reads the high byte and writes min << 8 | 0xFF (maximum left at full).
// z2m-source: lib/tuya.ts tuyaFz/tuyaTz.min_brightness_attribute.
extern const FzConverter kFzTuyaMinBrightness;
extern const TzConverter kTzTuyaMinBrightness;

// z2m tuya.configureMagicPacket — genBasic read of manufacturerName,
// zclVersion, appVersion, modelId, powerSource, 0xFFFE (LE attr ids), as
// a Read-step payload.
inline constexpr std::uint8_t kTuyaMagicPacketAttrs[] = {
    0x04, 0x00,  0x00, 0x00,  0x01, 0x00,
    0x05, 0x00,  0x07, 0x00,  0xFE, 0xFF,
};
// The same as a one-step `config_steps` list on EP1. tuya_base_configure()
// is a no-op, so a def that needs the packet points `config_steps` here.
extern const ::zhc::ConfigStep kConfigStepsTuyaMagicPacket[];
inline constexpr std::uint8_t  kConfigStepsTuyaMagicPacketCount = 1;

// ── kReportsOnOff_Nep — genOnOff Configure-Reporting for switch gangs ──
//
// Shared onOff (cluster 0x0006, attr 0x0000, bool) ReportingSpec sets,
// one per gang count (1..4 endpoints). Mirror z2m's `reporting.onOff`
// (min=0, max=3600, change=0). Generic Tuya switch parents reference
// the array matching their gang/endpoint count from `.reports`.
// z2m-source: lib/reporting.ts `onOff`.
extern const ::zhc::ReportingSpec kReportsOnOff_1ep[];
inline constexpr std::uint8_t     kReportsOnOff_1ep_count = 1;
extern const ::zhc::ReportingSpec kReportsOnOff_2ep[];
inline constexpr std::uint8_t     kReportsOnOff_2ep_count = 2;
extern const ::zhc::ReportingSpec kReportsOnOff_3ep[];
inline constexpr std::uint8_t     kReportsOnOff_3ep_count = 3;
extern const ::zhc::ReportingSpec kReportsOnOff_4ep[];
inline constexpr std::uint8_t     kReportsOnOff_4ep_count = 4;

// ── kReportsPlugVIPE_1ep — single-endpoint metering-plug reporting ──
//
// Shared Configure-Reporting set for generic Tuya smart plugs that expose
// state + voltage + current + power + energy (z2m's
// `tuya.modernExtend.tuyaOnOff({electricalMeasurements: true})` +
// `electricityMeasurementPoll`). Used by TS011F (`TS011F_plug_1`) and
// TS0121 (`TS0121_plug`), both single-endpoint.
//
// Field order: { endpoint, cluster_id, attr_id, attr_type,
//                min_s, max_s, change, mfg }. Five entries, EP1:
//   genOnOff 0x0006 / onOff 0x0000              bool  0x10
//   haElectricalMeasurement 0x0B04 / rmsVoltage 0x0505  u16 0x21
//   haElectricalMeasurement 0x0B04 / rmsCurrent 0x0508  u16 0x21
//   haElectricalMeasurement 0x0B04 / activePower 0x050B s16 0x29
//   seMetering 0x0702 / currentSummationDelivered 0x0000 u48 0x25
//
// onOff + energy mirror z2m's lib/reporting.ts defaults; the V/I/P
// reportable_change values mirror z2m's per-device `configure:` for
// TS011F_plug_1 / TS0121_plug, which OVERRIDE the reporting.ts base
// change of 1 with 5 / 50 / 10:
//   onOff                 → payload("onOff", 0, HOUR, 0)   min=0  max=3600 rc=0
//   rmsVoltage            → configure: change 5            min=5  max=3600 rc=5
//   rmsCurrent            → configure: change 50           min=5  max=3600 rc=50
//   activePower           → configure: change 10           min=5  max=3600 rc=10
//   currentSummDelivered  → payload(..., 5, HOUR, 257)     min=5  max=3600 rc=257
// (ZCL data-type bytes per the lumi ZNCZ15LM metering-plug precedent.)
//
// Every reported cluster (0x0006, 0x0B04, 0x0702) must also be BOUND on EP1
// in the consuming def — run_configure walks .bindings[]/.reports[] as
// independent loops, so a report on an unbound endpoint has no route home.
// z2m-source: lib/reporting.ts `onOff`/`currentSummDelivered` defaults +
// tuya.ts `TS011F_plug_1`/`TS0121_plug` `configure:` V/I/P overrides.
extern const ::zhc::ReportingSpec kReportsPlugVIPE_1ep[];
inline constexpr std::uint8_t     kReportsPlugVIPE_1ep_count = 5;

// ── Generic ZCL-light Configure-Reporting sets (single-endpoint) ──────
//
// Shared reporting arrays for the standard-ZCL Tuya lights (genOnOff +
// genLevelCtrl [+ lightingColorCtrl]) — the dimmer, CCT, and RGB+CCT
// shapes. Field order: { endpoint, cluster_id, attr_id, attr_type,
//                        min_s, max_s, change, mfg }.
// attr_type byte: 0x10 = bool, 0x20 = u8, 0x21 = u16.
//
// Values mirror z2m EXACTLY. The reporting kicks for these lights come
// from `lib/modernExtend.ts` `light()` (which the tuyaLight extend wraps
// with `configureReporting: true`), routed through `lib/reporting.ts`:
//   onOff            → reporting.ts `onOff`  payload("onOff",0,HOUR,0)
//                      min=0  max=3600 change=0
//   currentLevel     → reporting.ts `brightness`
//                      payload("currentLevel",1,HOUR,1)  min=1 max=3600 change=1
//   colorTemperature → reporting.ts `colorTemperature`
//                      payload("colorTemperature",0,HOUR,1) min=0 max=3600 change=1
//   currentX/currentY→ modernExtend.ts light() color block
//                      {min:"10_SECONDS", max:"MAX", change:1}
//                      min=10 max=65535 change=1
//
// NOTE on colorMode: z2m does NOT Configure-Report colorMode for these
// lights — `lib/light.ts` only READS colorMode (it is pushed into the
// magic-packet / configureReporting *read* set, never into the
// configureReporting *report* set). So colorMode is intentionally
// OMITTED here for z2m parity (this diverges from the IKEA template,
// whose `kReportsIkeaLight` adds a colorMode report z2m never sends).
//
// Every reported cluster must also be BOUND on EP1 in the consuming def —
// run_configure walks .bindings[]/.reports[] as INDEPENDENT loops, so a
// report on an unbound cluster has no route home. genOnOff (0x0006) +
// genLevelCtrl (0x0008) [+ lightingColorCtrl (0x0300)] are already in
// each light's kAutoBindings.
// z2m-source: lib/reporting.ts `onOff`/`brightness`/`colorTemperature` +
// lib/modernExtend.ts `light()` currentX/currentY reporting config.

// onOff + currentLevel — plain dimmers (no colour).
extern const ::zhc::ReportingSpec kReportsDimmer_1ep[];
inline constexpr std::uint8_t     kReportsDimmer_1ep_count = 2;

// onOff + currentLevel + colorTemperature — tunable-white (CCT) lights.
extern const ::zhc::ReportingSpec kReportsLightCCT_1ep[];
inline constexpr std::uint8_t     kReportsLightCCT_1ep_count = 3;

// onOff + currentLevel + colorTemperature + currentX + currentY —
// full-colour RGB+CCT lights.
extern const ::zhc::ReportingSpec kReportsLightRGBCCT_1ep[];
inline constexpr std::uint8_t     kReportsLightRGBCCT_1ep_count = 5;

// ── packed-payload expanders ─────────────────────────────────────────

// HOBEIAN temperature in the display unit (z2m hobeian.ts
// temperatureInSelectedUnit; ZG-IR01, ZG-204ZX). The device reports the
// temperature DP already scaled in the unit its temperature_unit DP selects.
// The unit row (enum table {0 celsius, 1 fahrenheit}) publishes the label and
// caches the wire value + 1 in DeviceRuntimeState::scratch[0]; the temperature
// row publishes raw / 10 and converts a Fahrenheit reading back to Celsius.
// While the unit has not been reported since boot, the host's persisted
// temperature_unit (RuntimeContext::state_text) decides, as upstream's
// persisted state does; with neither, the reading is taken as Celsius, as
// upstream does with an unset temperature_unit.
bool tuya_dp_expand_temperature_unit(const TuyaDpMapEntry& e, const Value& raw,
                                      RuntimeContext& ctx,
                                      FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);
bool tuya_dp_expand_temperature_in_unit(const TuyaDpMapEntry& e, const Value& raw,
                                         RuntimeContext& ctx,
                                         FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);

// z2m `valueConverter.phaseVariant2`. 8-byte payload, big-endian:
//   [0..1] voltage / 10        [3..4] current / 1000      [6..7] power
// Reads only the LOW two bytes of current and power, exactly as upstream
// does -- current therefore wraps above 65.536 A. That is a known upstream
// limitation, kept for parity.
// `expand_cfg` is a `const TuyaPhaseKeys*`; pass `&kTuyaPhaseKeysPlain` for
// the unsuffixed voltage/current/power triple.
bool tuya_dp_expand_phase_variant2(const TuyaDpMapEntry& e, const Value& raw,
                                    RuntimeContext& ctx,
                                    FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);

// z2m `valueConverter.phaseVariant2WithPhase(phase)`. Same 8-byte layout,
// 24-bit current and power:
//   voltage = be16(0..1) / 10
//   current = be24(2..4) / 1000
//   power   = be24(5..7), offset-corrected
//
// Negative power: 0x800000..0x99999A is `power - 0x99999A` (so -100 W
// arrives as 0x999936); above 0x99999A it is 24-bit two's complement
// (0xFFFFF7 = -9 W). The two ranges do not overlap (v26.125.0).
//
// History: z2m v26.97.0 (#12928) widened both reads to 24 bits, v26.105.0
// reverted that (52542ec), v26.111.0 (#13203) widened them again with the
// 24-bit offset. This port has followed each step.
//
// `expand_cfg` is a `const TuyaPhaseKeys*` naming the three output keys.
bool tuya_dp_expand_phase_variant2_phase(const TuyaDpMapEntry& e, const Value& raw,
                                          RuntimeContext& ctx,
                                          FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);

// z2m `parseThresholds`. Walks a Raw payload as 4-byte records
// [id, enabled, value_be16] and, for each id present in the table, emits the
// record's `enabled_key` as a Bool and (when the definition names one) its
// `value_key` as an Int. Unknown ids are skipped, matching upstream.
//
// `expand_cfg` is a `const TuyaThresholdTable*`.
bool tuya_dp_expand_thresholds(const TuyaDpMapEntry& e, const Value& raw,
                                RuntimeContext& ctx,
                                FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);

// z2m `valueConverter.circuitBreakerFaults1`. Bit N of the payload maps to
// entry N of the fault-name table; set bits are joined into one
// comma-separated string under `e.out_key`.
//
// z2m publishes a LIST of fault strings. ZHC has no list Value, so the
// active faults are joined instead — the information is the same and a rule
// can substring-match it. The joined string is built in the dispatch arena
// via `ctx.alloc_str`, so it stays valid for the caller's DispatchResult.
// Emits an empty string when no bits are set (i.e. "no faults"), rather than
// abstaining, so a fault clearing is observable.
//
// `expand_cfg` is a `const TuyaFaultTable*`.
bool tuya_dp_expand_fault_bitmap(const TuyaDpMapEntry& e, const Value& raw,
                                  RuntimeContext& ctx,
                                  FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);

// Bit-index -> fault name. Index is the BIT POSITION, so order matters and
// gaps must be spelled with a null. `separator` joins the active names
// (circuitBreakerFaults1 uses ","; most inline z2m fault converters ", ").
// `none`, when set, is published for a zero bitmap instead of "" (z2m's
// heat meter says "OK", AVATTO ZSD20 "No faults").
struct TuyaFaultTable {
    const char* const* names;
    std::uint8_t       count;
    const char*        separator = ",";
    const char*        none      = nullptr;
};

// Cover position that overshoots at the limits: some curtain switches keep
// counting past the end of travel (101, 102, … when fully open; 255, 254, …
// when fully closed). z2m (Moes ZS-SR-EUC) maps above 150 to 0 and 101..150 to
// 100. Decode-only expander; the entry's own Numeric type still encodes.
bool tuya_dp_expand_position_overflow(const TuyaDpMapEntry& e, const Value& raw,
                                       RuntimeContext& ctx,
                                       FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);

// Raw numeric reading that z2m discards above the sensor's range
// (`expand_cfg` → const std::int32_t max), e.g. tuya_air_quality's dwcarsat
// PM2.5: `if (value > 1000) return;`. A dropped reading still claims the DP,
// so it doesn't resurface as a raw `dp_<id>` key either.
bool tuya_dp_expand_drop_above(const TuyaDpMapEntry& e, const Value& raw,
                                RuntimeContext& ctx,
                                FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);

// A datapoint z2m knows and deliberately leaves out (a comment where the map
// entry would be, e.g. ZY-N1's always-0 frequency). Claimed with nothing
// published, so it doesn't surface as a raw `dp_<id>` key.
bool tuya_dp_expand_ignore(const TuyaDpMapEntry& e, const Value& raw,
                           RuntimeContext& ctx,
                           FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);

// Big-endian u32 read out of a Raw datapoint at `offset` (payload at least
// `min_len` bytes), published as Float u32 / `divisor`. z2m's heat-meter
// converters: valueConverter.waterConsumption (offset 4, 8 bytes, /1000) and
// the inline instantaneous-flow reader (offset 0, 4 bytes, /1000). A payload
// shorter than `min_len` publishes 0, as upstream returns 0 for it.
struct TuyaRawU32Spec {
    std::uint8_t  offset;
    std::uint8_t  min_len;
    std::uint32_t divisor;
};
bool tuya_dp_expand_raw_u32(const TuyaDpMapEntry& e, const Value& raw,
                             RuntimeContext& ctx,
                             FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);

// The plain (unsuffixed) voltage/current/power triple.
extern const TuyaPhaseKeys kTuyaPhaseKeysPlain;

}  // namespace zhc::tuya
