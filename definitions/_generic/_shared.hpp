// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
#pragma once

// Generic, vendor-neutral converters. Every device that pulls from here
// should carry a `// Tier 1: generic converters only` comment so
// reviewers see coverage shape at a glance.

#include "zhc/runtime/definition.hpp"
#include "zhc/types.hpp"

namespace zhc::generic {

// Decode a `genOnOff` attribute report (attr 0x0000, bool) into
//   "state" → bool (true = on).
//
// Raw mapping only; vendor-specific helpers (retroactive hold
// detection, double-press decoding, etc.) live elsewhere.
//
// z2m-source: zigbee-herdsman-converters/src/converters/fromZigbee.ts
//             on_off.
bool fz_on_off(const DecodedMessage& msg,
                const FzConverter& self,
                const PreparedDefinition& def,
                RuntimeContext& ctx,
                FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);

extern const FzConverter kFzOnOff;

// Decode `genPowerCfg` battery reports. Raw pass-through:
//   attr 0x0020 (u8, 100 mV units) → "voltage"  as u8
//   attr 0x0021 (u8, half-percent) → "battery"  as u8
//   attr 0x0035 (bitmap32 batteryAlarmState) → "battery_low" as bool
//     (any per-cell low bit set: bits 0..3 / 10..13 / 20..23)
//
// No derivation: per-device `meta.battery` curves live in the
// meta-aware path. z2m's behaviour is to derive battery % from voltage
// when percent is missing; that stays a v2 concern.
//
// z2m-source: zigbee-herdsman-converters/src/converters/fromZigbee.ts
//             battery.
bool fz_battery(const DecodedMessage& msg,
                 const FzConverter& self,
                 const PreparedDefinition& def,
                 RuntimeContext& ctx,
                 FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);

extern const FzConverter kFzBattery;

// As fz_battery but skips the /2 on batteryPercentageRemaining — for
// devices declaring z2m meta {battery:{dontDividePercentage:true}}.
bool fz_battery_no_divide(const DecodedMessage& msg,
                           const FzConverter& self,
                           const PreparedDefinition& def,
                           RuntimeContext& ctx,
                           FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);

extern const FzConverter kFzBatteryNoDivide;

// genLevelCtrl attr 0x0000 u8 → "brightness" (0-254 raw).
bool fz_brightness(const DecodedMessage& msg,
                    const FzConverter& self,
                    const PreparedDefinition& def,
                    RuntimeContext& ctx,
                    FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);

extern const FzConverter kFzBrightness;

// lightingColorCtrl attr 0x0007 u16 → "color_temp" (mireds, raw).
bool fz_color_temperature(const DecodedMessage& msg,
                            const FzConverter& self,
                            const PreparedDefinition& def,
                            RuntimeContext& ctx,
                            FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);

extern const FzConverter kFzColorTemperature;

// z2m `color_temp_startup` (lightingColorCtrl attr 0x4010
// startUpColorTemperature) report decoder.
extern const FzConverter kFzColorTempStartup;

// lightingColorCtrl color report decoder. Handles every attribute
// flavour z2m's `fz.color_colortemp` covers in one converter:
//   attr 0x0000 currentHue            (u8 [0,254])  → "hue"
//   attr 0x0001 currentSaturation     (u8 [0,254])  → "saturation"
//   attr 0x0003 currentX              (u16)          → "color_x" Float [0,1]
//   attr 0x0004 currentY              (u16)          → "color_y" Float [0,1]
//   attr 0x0007 colorTemperature      (u16, mireds)  → "color_temp" (raw)
//   attr 0x0008 colorMode             (enum8)        → "color_mode"
//                                                       ("hs" / "xy" / "color_temp")
//   attr 0x4000 enhancedCurrentHue    (u16)          → "enhanced_hue"
// XY are encoded by z2m as `raw / 65535` per the ZCL CIE 1931 spec.
// It also emits the pairs, completed from the remembered other axis when a
// report carries only one:
//   "color_xy"  "x,y"      (CIE 1931, four decimals)
//   "color_hs"  "h,s"      (0-360, 0-100)
//   "color_hex" "#rrggbb"  (the colour at full brightness: from xy, or from hue
//                           + saturation when the light is in hs mode)
// A colour frame without colorMode still carries "color_mode" once the
// light's mode is known (runtime memory, single-endpoint defs): its last
// colorMode, or the mode of the last kTzColor / kTzColorTemp command — z2m
// syncColorState. Nothing is guessed while no mode is known.
bool fz_color(const DecodedMessage& msg,
               const FzConverter& self,
               const PreparedDefinition& def,
               RuntimeContext& ctx,
               FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);

extern const FzConverter kFzColor;

// "color_mode" values, indexed by ZCL colorMode (z2m colorModeLookup); a
// light's color_mode expose lists these.
inline constexpr const char* kColorModes[] = { "hs", "xy", "color_temp" };

// genOnOff attr 0x4003 startUpOnOff (enum8) → "power_on_behavior"
// ("off" / "on" / "toggle" / "previous").
bool fz_power_on_behavior(const DecodedMessage& msg,
                            const FzConverter& self,
                            const PreparedDefinition& def,
                            RuntimeContext& ctx,
                            FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);

extern const FzConverter kFzPowerOnBehavior;

// Drop-through converter that matches and returns true without
// emitting anything. Exists so devices that receive noisy reports on a
// cluster they don't care about can still claim the frame as handled —
// prevents the adapter's `unhandled` hook from firing.
//
// Use via the `ZHC_FZ_IGNORE(name, cluster_str)` macro below; the
// factory is the macro + this shared body.
bool fz_ignore(const DecodedMessage& msg,
                const FzConverter& self,
                const PreparedDefinition& def,
                RuntimeContext& ctx,
                FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);

// Pre-stamped ignore descriptors for the two z2m cases that ship
// today (`fz.ignore_occupancy_report`, `fz.ignore_illuminance_report`).
// Add more via the macro when a device asks for them.
extern const FzConverter kFzIgnoreOccupancyReport;
extern const FzConverter kFzIgnoreIlluminanceReport;

// ── Cluster-command action converters (for battery-powered remotes) ─
//
// Each emits `action = "<label>"` when the device sends the matching
// cluster-specific command. Direction is Client→Server because a
// remote control is the client of On/Off / LevelCtrl / ColorCtrl.
// Wire them into a device's `from_zigbee` list and pair with
// `e.action(...)` exposes to publish button events.
//
// z2m-source: command_on / command_off / command_toggle /
//             command_move_to_level / command_move_to_color_temp /
//             command_move_to_hue_and_saturation in fromZigbee.ts.
extern const FzConverter kFzCommandOn;
extern const FzConverter kFzCommandOff;
// `genOnOff.commandOffWithEffect` (cluster 0x0006, cmd 0x40) — same
// semantics as plain command_off for the action stream (z2m emits
// `action: "off"`); the trailing effect_id / variant payload bytes
// are ignored. Used by Insta InstaRemote (Gira/Jung ZLL transmitters)
// + Hue dimmer-switch and a handful of OEM-rebadged ZLL remotes.
// z2m-source: fromZigbee.ts `fz.command_off_with_effect`.
extern const FzConverter kFzCommandOffWithEffect;
extern const FzConverter kFzCommandToggle;
extern const FzConverter kFzCommandMoveToLevel;
extern const FzConverter kFzCommandMoveToColorTemp;
extern const FzConverter kFzCommandMoveToHueAndSaturation;

// `genLevelCtrl.commandStep` (cluster 0x0008, cmd 0x02) — used by
// rotary / scroll-wheel remotes (TS004F smart-knob family). Payload:
//   step_mode u8 (0 = up, 1 = down), step_size u8,
//   transition_time u16 LE (units of 1/10 s).
// Emits:
//   action                 = "brightness_step_up" or "_down"
//   action_step_size       = step_size (0..254)
//   action_transition_time = transition_time / 10  (seconds, as Float)
extern const FzConverter kFzCommandStep;

// `genLevelCtrl.commandMove` (cluster 0x0008, cmd 0x01) — continuous
// brightness move while button is held. Payload: move_mode u8
// (0 = up, 1 = down), rate u8 (units per second).
// Emits:
//   action      = "brightness_move_up" or "_down"
//   action_rate = rate
extern const FzConverter kFzCommandMove;

// `genLevelCtrl.commandStop` (cluster 0x0008, cmd 0x03 or 0x07) —
// fired when the user releases a held brightness button. No payload.
// Emits: action = "brightness_stop"
extern const FzConverter kFzCommandStop;
extern const FzConverter kFzCommandStopWithOnOff;    // variant cmd 0x07

// `closuresWindowCovering` (cluster 0x0102) cluster-specific commands
// on window-cover remotes:
//   cmd 0x00 upOpen    → action = "open"
//   cmd 0x01 downClose → action = "close"
//   cmd 0x02 stop      → action = "stop"
extern const FzConverter kFzCommandCoverOpen;
extern const FzConverter kFzCommandCoverClose;
extern const FzConverter kFzCommandCoverStop;

// `msTemperatureMeasurement` (cluster 0x0402) attribute 0x0000
// `measuredValue` (s16 in 0.01 °C). Emits
//   temperature = raw / 100.0  (Float, °C)
// z2m-source: fromZigbee.ts `fz.temperature`.
extern const FzConverter kFzTemperature;

// `msRelativeHumidity` (cluster 0x0405) attribute 0x0000 (u16 0.01 %).
//   humidity = raw / 100.0
// z2m-source: fromZigbee.ts `fz.humidity`.
extern const FzConverter kFzHumidity;

// `msPressureMeasurement` (cluster 0x0403) attr 0x0000 (s16 hPa).
//   pressure = raw  (hPa direct)
// z2m-source: fromZigbee.ts `fz.pressure`.
extern const FzConverter kFzPressure;

// `msIlluminanceMeasurement` (cluster 0x0400) attr 0x0000 (u16 measuredValue).
//   illuminance = measuredValue == 0 ? 0 : 10^((measuredValue - 1) / 10000)  (lux, Float)
// z2m-source: modernExtend.ts `m.illuminance()` / `luxScale` (0 -> 0 since
// v26.107.0). Until z2m v26.115 parity this converter published the raw
// register, i.e. 10000*log10(lux)+1, under the lux unit.
float lux_from_measured_value(std::uint64_t raw);
extern const FzConverter kFzIlluminance;

// Same attribute, published unscaled: for the devices whose firmware puts
// lux straight into measuredValue, which z2m declares with
// `m.illuminance({scale: (value) => value})` (ShinaSystem USM-300ZB,
// Sunricher SR-ZG9030F-PS).
extern const FzConverter kFzIlluminanceRaw;

// `msSoilMoisture` (cluster 0x0408) attr 0x0000 (u16 0.01 %).
//   soil_moisture = raw / 100.0
// Shape mirrors kFzHumidity. Used by flower/soil sensors across vendors
// (custom_devices_diy ZeeFlora/b-parasite, bacchus, diyruz, efekta, …).
// z2m-source: modernExtend.ts `m.soilMoisture` (scale 100) / `fz.soil_moisture`.
extern const FzConverter kFzSoilMoisture;

// `genDeviceTempCfg` (cluster 0x0002) attr 0x0000 `currentTemperature`
// (s16, 1 °C steps — already in whole degrees, NOT centi-degrees).
//   device_temperature = raw  (Int, °C, no scaling)
// Distinct from kFzTemperature (msTemperatureMeasurement 0x0402, /100).
// Used by mains devices that report their own internal die temperature
// (Dawon DNS PM-B540 plug, custom_devices_diy CC2538 router, …).
// z2m-source: fromZigbee.ts `fz.device_temperature`.
extern const FzConverter kFzDeviceTemperature;

// `ssIasZone` (cluster 0x0500) commandStatusChangeNotification (cmd 0x00):
// Payload = { zoneStatus:u16, extendedStatus:u8, zoneId:u8, delay:u16 }.
// zoneStatus bit decoding:
//   bit 0  alarm_1       → occupancy / contact / water_leak / smoke / …
//   bit 1  alarm_2       → secondary alarm
//   bit 2  tamper        → tamper
//   bit 3  battery_low   → battery_low
// We emit all four as booleans; the hardware type (motion vs contact vs …)
// is a per-device label choice that lives in the `exposes` list.
extern const FzConverter kFzIasZoneStatusChange;

// Type-specific IAS status-change decoders — same wire shape as
// `kFzIasZoneStatusChange` but emit semantic labels that match the
// device's zone type instead of the generic `alarm_1` / `alarm_2`.
//
// Pick ONE of these per device:
//   - `kFzIasContactAlarm`   zoneType 0x0015 — door/window contact
//       (emits z2m polarity: contact = !bit0, i.e. closed = true).
//   - `kFzIasContactAlarmNI` non-inverted contact (raw bit0) — ONLY for
//       devices z2m flags `invertAlarm:true` (e.g. vsmart HS-SEDR).
//   - `kFzIasMotionAlarm`    zoneType 0x000D — motion / occupancy
//   - `kFzIasWaterLeakAlarm` zoneType 0x002A — water leak
//   - `kFzIasSmokeAlarm`     zoneType 0x0028 — smoke
//   - `kFzIasCoAlarm`        zoneType 0x002B — carbon monoxide
//   - `kFzIasVibrationAlarm` zoneType 0x002D — vibration / glass break
//
// Non-alarm bits stay unchanged: tamper (bit 2), battery_low (bit 3).
// z2m-source: fromZigbee.ts `fz.ias_{contact,occupancy,water_leak,
// smoke,co,vibration}_alarm_1`.
extern const FzConverter kFzIasContactAlarm;
extern const FzConverter kFzIasContactAlarmNI;
// z2m m.iasZoneAlarm({zoneType:"contact", zoneAttributes:["alarm_1","alarm_2",…]})
// sets `bothAlarms`, splitting the alarm into two distinct keys:
// `contact_alarm_1` and `contact_alarm_2`. zoneType:"contact" inverts the
// payload, so both keys read INVERTED bits (alarm_1 = !bit0, alarm_2 = !bit1) —
// matching z2m's invertAlarmPayload path. Distinct from kFzIasContactAlarm,
// which emits the single bare `contact` key. EZVIZ CS-T2C.
extern const FzConverter kFzIasContactAlarm1;
extern const FzConverter kFzIasContactAlarm2;
extern const FzConverter kFzIasMotionAlarm;
// Variant of `kFzIasMotionAlarm` reading zoneStatus bit 1 instead of
// bit 0. Matches z2m's `fz.ias_occupancy_alarm_2`. Used by iris
// IL07_1, iris 3326-L, centralite 3328-G.
extern const FzConverter kFzIasMotionAlarm2;
// z2m m.iasZoneAlarm({zoneType:"occupancy", zoneAttributes:["alarm_1","alarm_2",…]})
// sets `bothAlarms`, splitting the alarm into two distinct keys:
// `occupancy_alarm_1` (zoneStatus bit 0) and `occupancy_alarm_2` (bit 1) —
// unlike kFzIasMotionAlarm/2 which both emit the bare `occupancy` key.
// iLightsIn HSSA18-Z-MID (Zhaga module).
extern const FzConverter kFzIasOccupancyAlarm1;
extern const FzConverter kFzIasOccupancyAlarm2;

// ColorCtrl move-style command decoders (z2m fz.command_move_hue /
// fz.command_move_to_color / fz.command_move_color_temperature).
//   kFzCommandMoveHue            — cmd 0x01 → action = "hue_<move|down|stop>" + action_rate.
//   kFzCommandMoveToColor        — cmd 0x07 → action = "color_move" + action_color_x/y + action_transition_time.
//   kFzCommandMoveColorTemperature — cmd 0x4B → action = "color_temperature_move_<up|down|stop>"
//                                                + action_rate + action_minimum + action_maximum.
extern const FzConverter kFzCommandMoveHue;
extern const FzConverter kFzCommandMoveToColor;
extern const FzConverter kFzCommandMoveColorTemperature;

// ssIasAce arm / panic / emergency command decoders.
//   kFzIasAceArm       — cmd 0x00 → action="<armMode>" + action_code + action_zone.
//   kFzIasAceArmWithTransaction — cmd 0x00 → same + action_transaction (ZCL TSN).
//                        z2m fz.command_arm_with_transaction.
//   kFzIasAcePanic     — cmd 0x04 → action="panic".
//   kFzIasAceEmergency — cmd 0x02 → action="emergency". z2m fz.command_emergency.
extern const FzConverter kFzIasAceArm;
extern const FzConverter kFzIasAceArmWithTransaction;
extern const FzConverter kFzIasAcePanic;
extern const FzConverter kFzIasAceEmergency;

// ssIasWd shorthand siren/squawk encoders.
//   kTzIasWdWarningSimple — cmd 0x00 (startWarning). Accepts `alarm`
//                            (Bool) or StringRef "stop"/"burglar"/
//                            "fire"/"emergency"/"police_panic"/etc.
//                            Mirrors z2m tz.warning_simple shorthand.
//   kTzIasWdSquawk        — cmd 0x02 (squawk). Accepts Bool
//                            (true=armed/false=disarmed) or
//                            StringRef "system_is_armed" /
//                            "system_is_disarmed".
extern const TzConverter kTzIasWdWarningSimple;
extern const TzConverter kTzIasWdSquawk;

// ColorCtrl extras for vendor remotes.
//   kFzCommandEnhancedMoveToHueAndSat — cmd 0x43 → action +
//     action_enhanced_hue + action_hue (mapped 0..360) +
//     action_saturation + action_transition_time.
//   kFzCommandColorLoopSet            — cmd 0x44 → action lookup
//     (deactivate / activate_from_color_loop_start_enhanced_hue /
//      activate_from_enhanced_current_hue) + action_update_flags.
extern const FzConverter kFzCommandEnhancedMoveToHueAndSat;
extern const FzConverter kFzCommandColorLoopSet;

// genBasic write of attr 0x4005 (16389) → action="scene_<n>". z2m
// `fz.tint_scene` equivalent. Used by Tint / Paul Neuhaus remotes
// that surface scene picks via attribute writes.
extern const FzConverter kFzTintScene;
extern const FzConverter kFzIasWaterLeakAlarm;
// `bothAlarms` variants of kFzIasWaterLeakAlarm. z2m
// m.iasZoneAlarm({zoneType:"water_leak", zoneAttributes:["alarm_1","alarm_2",…]})
// exposes both `water_leak_alarm_1` (zoneStatus bit 0) and
// `water_leak_alarm_2` (bit 1) instead of the single bare `water_leak` key.
// BlitzWolf BW-IS9.
extern const FzConverter kFzIasWaterLeakAlarm1;
extern const FzConverter kFzIasWaterLeakAlarm2;
extern const FzConverter kFzIasSmokeAlarm;
// zoneStatus bit 1 → `test` (z2m lumi_smoke test-mode flag).
extern const FzConverter kFzIasTestBit;
extern const FzConverter kFzIasCoAlarm;
extern const FzConverter kFzIasVibrationAlarm;
// Variant of kFzIasVibrationAlarm reading zoneStatus bit 1 instead of
// bit 0, still emitting the semantic "vibration" key. Matches z2m
// `fz.ias_occupancy_alarm_2` used by SMaBiT/Bitron AV2010/33 (a vibration
// sensor that signals on alarm_2). Distinct from kFzIasMotionAlarm2, which
// emits "occupancy".
extern const FzConverter kFzIasVibrationAlarm2;
// Rain alarm: zoneStatus bit 0 → "rain" bool. Matches eWeLink's
// `fzLocal.WS01_rain` (rainfall sensor reports leak/rain via ssIasZone
// commandStatusChangeNotification, bit 0).
extern const FzConverter kFzIasRainAlarm;
// Gas alarm: zoneStatus bit 0 (`fz.ias_gas_alarm_1`) and bit 1
// (`fz.ias_gas_alarm_2`); both emit "gas". Used by Heiman combustible-
// gas sensors (HS1CG family / HS3CG).
extern const FzConverter kFzIasGasAlarm;
extern const FzConverter kFzIasGasAlarm2;
// Generic alarm: zoneStatus bit 0 → "alarm" bool (+ tamper, battery_low).
// Matches z2m `m.iasZoneAlarm({zoneType: "alarm"})`, which collapses both
// alarm bits onto the single `alarm` key. Used by generic sirens (adeo
// LDSENK06 indoor 85 dB siren).
extern const FzConverter kFzIasGenericAlarm;
// SOS / emergency-button alarm: zoneStatus bit 1 → "sos" bool (+ tamper,
// battery_low). Matches z2m `fz.ias_sos_alarm_2`, used by panic buttons
// (Feibit SEB01ZB SOS button).
extern const FzConverter kFzIasSosAlarm2;
// Same, zoneStatus bit 0 (z2m iasZoneAlarm zoneType "sos" with alarm_1; Owon PB206).
extern const FzConverter kFzIasSosAlarm;
// Contact (inverted bit 0) without tamper / battery_low, for z2m
// zoneAttributes ["alarm_1"] on a device that reports tamper on another
// cluster (Sonoff SNZT-04P).
extern const FzConverter kFzIasContactAlarmOnly;
// Occupancy (bit 0) alone, for zoneAttributes ["alarm_1"] (HOBEIAN ZG-204Z).
extern const FzConverter kFzIasMotionAlarmOnly;
// `alarm` (bit 0) alone, for zoneType "alarm" with zoneAttributes ["alarm_1"]
// (AduroSmart 81868 siren). Pair with kFzIasZoneAlarmOnly for zoneStatus reports.
extern const FzConverter kFzIasGenericAlarmOnly;

// ── genOnOff power-on behaviour (standard ZCL attribute 0x4003) ─────
//
// z2m-source: fromZigbee.ts `fz.power_on_behavior_1` + toZigbee.ts
// `tz.power_on_behavior_1`. Tuya's 0x8002 alternate lives in
// `tuya/_shared.{hpp,cpp}` as `kFzTuyaPowerOnBehavior` /
// `kTzTuyaPowerOnBehavior` — this pair is the non-Tuya variant that
// uses the spec-defined StartUpOnOff attribute.
//
// Values emitted / accepted as `power_on_behavior`:
//   0 → "off"      1 → "on"       2 → "toggle"     255 → "previous"
extern const FzConverter kFzPowerOnBehavior1;
extern const TzConverter kTzPowerOnBehavior1;

// ── genOnOff onWithTimedOff (cmd 0x42) — "countdown" setter ──────────
//
// z2m-source: lib/tuya.ts tuyaTz.on_off_countdown.
// Tuya switches/plugs reuse the ZCL onWithTimedOff command in a non-
// standard way: the device turns on for `ontime` seconds, then off.
// Range 0..43200s (12h); 0 cancels a running countdown. Body is the
// ZCL spec layout: ctrlbits(1) + ontime(2 LE) + offwaittime(2 LE).
// z2m mirrors `ontime` into `offwaittime` per Tuya doc guidance.
extern const TzConverter kTzOnWithTimedOff;
// Read side (z2m tuyaFz.on_off_countdown + the tuyaOnOff offWaitTime fz):
// genOnOff onTime (0x4001) -> `countdown`; offWaitTime (0x4002), which some
// devices (Lidl HG06620) report instead, also -> `countdown` and wins when
// both are present, as upstream's later fz does.
extern const FzConverter kFzOnOffCountdown;

// ── Sonoff / eWeLink button action (SNZB-01 family) ──────────────────
//
// z2m-source: fromZigbee.ts `fz.ewelink_action`. genOnOff command
// codes are repurposed as click types:
//   0x00 off    → "double"
//   0x01 on     → "single"
//   0x02 toggle → "long"
// Direction is Client→Server; payload is empty (body is the cmd_id
// alone). Used by any device that decorates genOnOff commands with
// eWeLink's 3-click convention.
extern const FzConverter kFzEwelinkAction;

// ── IKEA TRADFRI arrow buttons (genScenes custom cmds) ───────────────
//
// z2m-source: ikea.ts `ikeaArrowClick`. IKEA adds three custom
// genScenes (0x0005) client→server commands:
//   0x07 tradfriArrowSingle   — u16 value + u16 value2
//                                 value 257 → arrow_left_click
//                                 value 256 → arrow_right_click
//                                 value   2 → ignored (toggle hold)
//   0x08 tradfriArrowHold     — u16 value
//                                 value 3329 → arrow_left_hold
//                                 else       → arrow_right_hold
//   0x09 tradfriArrowRelease  — u16 value (duration in ms)
//                                 emits bare `arrow_release` plus
//                                 `action_duration` (seconds). Direction
//                                 is not carried on the wire — z2m
//                                 recovers it from globalStore; we do
//                                 not, since fz converters here are
//                                 stateless. Consumers can pair the
//                                 release with the preceding hold.
extern const FzConverter kFzIkeaArrowClick;
extern const FzConverter kFzIkeaArrowHold;
extern const FzConverter kFzIkeaArrowRelease;

// ── lightingColorCtrl StepColorTemperature (cmd 0x4C) ───────────────
//
// z2m-source: `fz.command_step_color_temperature`. Payload (LE):
//   step_mode u8  — 0x01 = up, 0x03 = down
//   step_size u16
//   transition_time u16
//   color_temperature_minimum_mireds u16 (unused by us)
//   color_temperature_maximum_mireds u16 (unused by us)
// Emits `action = "color_temperature_step_up"` / `_down` plus
// `action_step_size` (raw) and `action_transition_time` (seconds).
// Used by TS004F-class rotary knobs in "command mode".
extern const FzConverter kFzCommandStepColorTemp;

// ── Philips Hue dimmer switch (manuSpecificPhilips 0xFC00) ───────────
//
// z2m-source: philips.ts `philips.fz.hue_dimmer_switch`. The Hue
// dimmer RWL020/021 (gen 1) and RWL022 (gen 2) emit
// `hueNotification` (cmd 0x00) commandsResponse frames on the
// manu-specific `manuSpecificPhilips` cluster. Payload (LE):
//   button  u8  — 1 on, 2 up, 3 down, 4 off
//   unknown u24 — skipped
//   type    u8  — 0 press, 1 hold, 2 press_release, 3 hold_release
//   unknown u8, time u8, unknown u8
// Emitted action: `"{button}_{type}"` e.g. "on_press" / "up_hold".
// Direction is server→client (device is the cluster server). z2m's
// stateful duration + simulated-brightness paths are not replicated —
// consumers pair press/release events themselves.
extern const FzConverter kFzHueDimmerNotification;

// ── genScenes Recall (cmd 0x05) ──────────────────────────────────────
//
// z2m-source: `fz.command_recall`. Payload: group u16 LE, scene u8.
// Emits `action: "recall_<scene>"` (e.g. "recall_0"). Used by Hue
// RWL022 gen-2 dimmer for its lower-right "off" scene-cycle button
// and by assorted scene-controllers that want a single-button scene
// select.
extern const FzConverter kFzCommandRecall;

// ── genScenes 0x04 store-scene → "store_<scene>" action ──────────────
//
// z2m-source: fromZigbee.ts `fz.command_store`.
//
// Mirrors `kFzCommandRecall` but for command 0x04 (store) instead of
// 0x05 (recall). Used by icasa KPD14S / KPD18S keypads for their
// long-press scene-store buttons.
extern const FzConverter kFzCommandStore;

// ── Window covering encoders ─────────────────────────────────────────
//
// z2m-source: toZigbee.ts `tz.cover_state` / `tz.cover_position_tilt`.
//
// `kTzCoverState` accepts input key `state` with string values
// "OPEN" / "CLOSE" / "STOP" (case-insensitive in the common devices).
// Emits `closuresWindowCovering` (0x0102) cmd 0x00 / 0x01 / 0x02 —
// same cluster + commands as the cover-remote decoders above but in
// the outbound direction.
extern const TzConverter kTzCoverState;

// `kTzCoverPositionLift` — `closuresWindowCovering` cmd 0x05
// (goToLiftPercentage). Accepts key `position` with numeric 0..100.
extern const TzConverter kTzCoverPositionLift;

// `kTzCoverPositionTilt` — `closuresWindowCovering` cmd 0x08
// (goToTiltPercentage). Accepts key `tilt` with numeric 0..100.
// Mirrors z2m tz.cover_position_tilt. Used by tilt-aware blinds
// (somfy 1245600, 1245602, insta 57008000).
extern const TzConverter kTzCoverPositionTilt;

// Standard-cluster generic converters shared by vendors that layer
// `fz.cover_position_tilt` / `fz.metering` / `fz.electrical_measurement`
// / `fz.thermostat` over vanilla ZCL (no manuspecific quirks).
extern const FzConverter kFzCoverPosition;
// closuresWindowCovering attr 0x0009 currentPositionTiltPercentage (u8) →
// "tilt". The lift half lives in kFzCoverPosition (attr 0x0008). Pair both
// on tilt-capable covers (z2m m.windowCovering({controls:["lift","tilt"]})).
extern const FzConverter kFzCoverTilt;
// Position-via-brightness covers: the device has no closuresWindowCovering
// cluster and instead proxies position through genLevelCtrl `currentLevel`
// (attr 0x0000, u8 0-255 mapped to 0-100 %) and open/close state through
// genOnOff `onOff` (1=OPEN, 0=CLOSE). Mirrors z2m
// `fz.cover_position_via_brightness` + `fz.cover_state_via_onoff` (Climax
// SCM-5ZBS roller shutter). Pair both; drive with kTzCoverViaBrightness.
extern const FzConverter kFzCoverPositionViaBrightness;
extern const FzConverter kFzCoverStateViaOnOff;
extern const FzConverter kFzMetering;
extern const FzConverter kFzElectricalMeasurement;
// genBinaryInput (0x000F) presentValue (attr 0x0055) → "input" (Bool).
// Mirrors z2m `m.binary({cluster:"genBinaryInput",
// attribute:"presentValue", valueOn:["ON",1], valueOff:["OFF",0]})`.
// Multi-endpoint contact interfaces suffix to `input_<label>`.
extern const FzConverter kFzBinaryInput;
// genBinaryOutput (0x0010) presentValue (attr 0x0055) → "state" (Bool).
// Mirror of kFzBinaryInput on the binary-output cluster. Multi-endpoint
// channel devices suffix to `state_<label>`. z2m's per-device
// activeText/inactiveText enum strings are runtime-only, so the static
// port emits the decodable boolean half.
extern const FzConverter kFzBinaryOutput;
extern const FzConverter kFzThermostat;
extern const FzConverter kFzIasZone;
// ssIasZone ZoneStatus attribute report (attr 0x0002, u16), bit 0 → `alarm`
// ONLY — no tamper / battery_low. Mirrors z2m `fz.ias_alarm_only_alarm_1`
// (type: attributeReport), used by TS0216/TS0219 Tuya sirens (Woox R7051,
// HEIMAN HS2WD-E variants) whose exposes carry just a single `alarm` binary.
// Distinct from kFzIasZone, which additionally emits tamper + battery_low.
extern const FzConverter kFzIasZoneAlarmOnly;
// ssIasZone attr reports: 0x0013 currentZoneSensitivityLevel (ENUM8)
// → `sensitivity` ("low"/"medium"/"high"); 0xF001 (61441, ENUM8)
// → `keep_time` ("30"/"60"/"120"). Mirrors z2m `fz.ZM35HQ_attr`. Use
// alongside the device's motion-alarm converter (kFzIasMotionAlarm)
// — both can fire on the same frame, decoder uses empty AttrKeyEntry
// span so keys land as decimal strings.
extern const FzConverter kFzIasZoneConfig;
extern const FzConverter kFzFanMode;
extern const FzConverter kFzLock;

// ── Outbound encoders ───────────────────────────────────────────────
//
// Every encoder below writes a cluster-specific ZCL command frame into
// `out_frame`:
//
//   [0] frame control: 0x11
//       (bit0 cluster-specific, bit4 disable-default-response)
//   [1] transaction sequence number — left at 0; the platform adapter
//       patches the current per-device counter before TX. Ownership of
//       TSN lives in the adapter, not here.
//   [2] command id
//   [3..] command payload (little-endian multi-byte fields)
//
// The adapter reads `TzConverter::cluster_id` for radio routing and
// supplies the endpoint out-of-band (user request + device config).
// Returns `false` and leaves `out_size = 0` on malformed input.

// genOnOff (0x0006) "state" setter. Accepts:
//   Value::Bool        — true → 0x01 on, false → 0x00 off
//   Value::StringRef   — "ON" / "OFF" / "TOGGLE" (case-sensitive; z2m
//                        sends uppercase)
//
// With a `transition` (RuntimeContext::transition_ds), or after an OFF that had
// one, on a light whose definition writes `brightness` on genLevelCtrl, on/off
// is a fade (z2m tz.light_onoff_brightness): moveToLevelWithOnOff on cluster
// 0x0008 (ctx.tz_cluster_override), to level 0 for OFF and back to the
// brightness the light had for ON. The remembered level and the "turned off
// with a transition" flag are one slot per device (a multi-endpoint light keeps
// plain genOnOff). Without a transition this is the plain genOnOff command.
bool tz_on_off(std::string_view key,
                const Value& input,
                const TzConverter& self,
                const PreparedDefinition& def,
                RuntimeContext& ctx,
                std::span<std::uint8_t> out_frame,
                std::size_t& out_size);

extern const TzConverter kTzOnOff;

// genLevelCtrl (0x0008) "brightness" setter. Emits the
// `moveToLevelWithOnOff` (0x04) command so the device wakes from off
// when a non-zero brightness arrives. The command's `transition`
// (RuntimeContext::transition_ds, tenths of a second) is its transition time;
// 0 when none was given.
//
// Accepts `Value::Uint` 0-254, and 255 sent as 254 (z2m
// tz.light_onoff_brightness); a `Value::Float` rounds to the nearest level
// first. NaN, negatives and anything above 255 are refused.
bool tz_brightness(std::string_view key,
                    const Value& input,
                    const TzConverter& self,
                    const PreparedDefinition& def,
                    RuntimeContext& ctx,
                    std::span<std::uint8_t> out_frame,
                    std::size_t& out_size);

extern const TzConverter kTzBrightness;

// Same, as `moveToLevel` (0x00): z2m meta `moveToLevelWithOnOffDisable`, for
// lights that randomly switch off on moveToLevelWithOnOff at low levels.
extern const TzConverter kTzBrightnessMoveToLevel;

// z2m `tz.effect`, one key on two clusters: kTzEffect sends the identify
// effects (blink, breathe, okay, channel_change, finish_effect, stop_effect)
// as genIdentify triggerEffect; kTzEffectColorLoop sends colorloop /
// stop_colorloop as lightingColorCtrl moveHue. Wire both.
extern const TzConverter kTzEffect;
extern const TzConverter kTzEffectColorLoop;

// lightingColorCtrl (0x0300) "color_temp" setter. Emits the
// `moveToColorTemp` (0x0A) command with the mireds color_temp_to_send gives
// (refused when it gives -1).
// Remembers colour mode "color_temp" for kFzColor.
bool tz_color_temp(std::string_view key,
                    const Value& input,
                    const TzConverter& self,
                    const PreparedDefinition& def,
                    RuntimeContext& ctx,
                    std::span<std::uint8_t> out_frame,
                    std::size_t& out_size);

extern const TzConverter kTzColorTemp;

// The mireds a `color_temp` write sends: a `Value::Uint`, or a `Value::Float`
// rounded half up; clamped to the definition's `color_temp` row
// `value_min..value_max` when it declares one inside 0..65535 (z2m
// clampColorTemp; a range outside that counts as undeclared), sent as given
// when none is. -1 when refused: another type, NaN, negative, above 65535.
// The hub mirrors this into its shadow, so it shows what the light was sent.
std::int32_t color_temp_to_send(const PreparedDefinition& def, const Value& input);

// lightingColorCtrl (0x0300) wildcard color setter. Single TzConverter
// claiming any of `color_x` / `color_y` / `color_xy` / `color_hs` /
// `color_hex` / `hue` / `saturation`, emitting the matching ZCL command:
//
//   key="color_x" or "color_y"   → moveToColor (0x07)
//        payload: x u16 LE, y u16 LE, transition u16 LE
//        Value can be Float in [0,1] (z2m shape) or Uint raw u16
//        ([0, 65535]). Missing axis defaults to 0x8000 (centre).
//   key="color_xy"               → moveToColor (0x07), StringRef "x,y"
//   key="color_hs"               → moveToHueAndSaturation (0x06),
//        StringRef "h,s" (0-360, 0-100)
//   key="color_hex"              → moveToColor (0x07), or
//        moveToHueAndSaturation (0x06) on a definition that lists hue /
//        saturation rows but no x/y rows (see color_hex_support). StringRef
//        "#rrggbb" in either case; a malformed string and "#000000" (black
//        has no colour) are refused, the colour memory untouched.
//   key="hue"                    → moveToHue (0x00)
//        payload: hue u8 [0,254], direction u8 (0 shortest), transition u16
//   key="saturation"             → moveToSaturation (0x03)
//        payload: saturation u8 [0,254], transition u16
//
// `key=nullptr` makes the converter wildcard: its own body decides
// which keys to honour and rejects the rest cleanly so other Tz
// converters in the array can still match.
// Remembers the command's colour mode (moveToColor "xy", the hue /
// saturation moves "hs") for kFzColor.
//
// z2m-source: toZigbee.ts `tz.light_color` /
//             `tz.light_hue_saturation_move`.
bool tz_color(std::string_view key,
               const Value& input,
               const TzConverter& self,
               const PreparedDefinition& def,
               RuntimeContext& ctx,
               std::span<std::uint8_t> out_frame,
               std::size_t& out_size);

extern const TzConverter kTzColor;

// z2m light setters beyond on/off + brightness + colour (light parity). Each
// is declared here and defined in definitions/_generic/_shared.cpp:
//   kTzColorEnhancedHue   kTzColor, hs writes as enhancedMoveToHueAndSaturation (0x43)
//   kTzColorTempStartup   color_temp_startup: write startUpColorTemperature (0x4010)
//   kTzBrightnessMove     genLevelCtrl move / moveWithOnOff
//   kTzBrightnessStep     genLevelCtrl step / stepWithOnOff
//   kTzColorTempMove      lightingColorCtrl moveColorTemp
//   kTzColorTempStep      lightingColorCtrl stepColorTemp
//   kTzHueSatMove         lightingColorCtrl moveHue / moveSaturation
//   kTzHueSatStep         lightingColorCtrl stepHue / stepSaturation
// The move / step / hue-sat ones claim several keys (wildcard `key`, each
// encoder abstains on the others'), send optionsMask = optionsOverride = 0 as
// z2m does, and refuse NaN, out-of-range and wrongly typed values (the caller
// then gets "no converter"). Numbers are Uint / Int / Float (rounded); the
// words are "stop", and for color_temp_move "release" / "up" / "down" / "0" /
// "1". A transition is the command's `transition` (transition_ds). They ask for
// z2m's attribute read-backs through RuntimeContext::read_back. Rates and
// limits are z2m toZigbee.ts' (see the comments in _shared.cpp).
extern const TzConverter kTzColorEnhancedHue;
extern const TzConverter kTzColorTempStartup;
extern const TzConverter kTzBrightnessMove;
extern const TzConverter kTzBrightnessStep;
extern const TzConverter kTzColorTempMove;
extern const TzConverter kTzColorTempStep;
extern const TzConverter kTzHueSatMove;
extern const TzConverter kTzHueSatStep;

// What a definition does with `color_hex` ("#rrggbb"): `read` when it decodes
// colour (kFzColor), `write` when it wires kTzColor; the two are independent
// (a definition can have either without the other). `mode` is the colour mode
// a write uses: "hs" when the definition lists hue/saturation rows but no x/y
// rows, else "xy" (z2m `color: true` is xy).
struct ColorHexSupport { bool read{false}; bool write{false}; const char* mode{nullptr}; };
ColorHexSupport color_hex_support(const PreparedDefinition& def);

// The colour kFzColor publishes for a light now, from its colour memory (left
// by the last colour report or colour write): `hex` "#rrggbb" when a whole
// colour is known, else ""; `mode` "xy" / "hs" / "color_temp" when known, else
// nullptr. Both empty without a store. After a colour write the hub mirrors
// them into its shadow, so it shows at once what the light's next report
// carries (the colour at full brightness, not the text that was picked).
struct ColorState { char hex[8]{}; const char* mode{nullptr}; };
ColorState color_state(RuntimeContext& ctx);

// closuresWindowCovering (0x0102) position/state setter.
extern const TzConverter kTzCoverPosition;

// genLevelCtrl (0x0008) position setter for position-via-brightness covers.
// Accepts input key `position` (0-100 %), scales to a 0-255 level and emits
// moveToLevelWithOnOff (cmd 0x04). Mirrors z2m `tz.cover_via_brightness`
// (Climax SCM-5ZBS). Pair with kFzCoverPositionViaBrightness on decode.
extern const TzConverter kTzCoverViaBrightness;

// ssIasWd (0x0502) warning/siren startWarning (cmd 0x00) encoder: `warning`
// true = z2m's default warning, a number = that many seconds, false = stop.
extern const TzConverter kTzWarning;
// The same with z2m's reversed info byte, for the sirens z2m reverses:
// tz.warning's model list (AV2010/24A, AV2010/29A) and
// m.iasWarning({reversePayload: true}) (SMSZB-120, HESZB-120, SIRZB-110/111).
extern const TzConverter kTzWarningReversed;

// closuresDoorLock (0x0101) lock/unlock command encoder.
extern const TzConverter kTzLock;

// ── hvacThermostat temperatures ─────────────────────────────────────
//
// Every thermostat temperature is published and written in °C, as z2m
// does (fz.thermostat, tz.thermostat_*). The wire carries int16 in
// 0.01 °C (local / outdoor temperature, setpoints, setpoint limits) or
// int8 in 0.1 °C (local_temperature_calibration). The ZCL range of a
// 0.01 °C temperature is 0x954D..0x7FFF (-273.15..327.67 °C); 0x8000
// means "invalid".
inline constexpr std::int32_t kThermostatTempMin = -27315;
inline constexpr std::int32_t kThermostatTempMax = 32767;

// Puts `key` = raw / divisor °C as Float for a decoded thermostat
// attribute: z2m `precisionRound(raw, 2) / divisor` (divisor 100, or 10
// for the calibration). With `drop_invalid` a value below -273.15 °C is
// not published, which is how z2m skips the 0x8000 marker on localTemp,
// outdoorTemp, occupiedHeatingSetpoint and the heat setpoint limits.
// True when it put the key; false for a missing or non-integer value.
bool put_thermostat_celsius(FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out,
                            const char* key, const Value* v,
                            int divisor, bool drop_invalid);

// hvacThermostat (0x0201) writeAttributes for occupied/current_heating_
// setpoint (attr 0x0012) and system_mode (0x001C). The setpoint takes °C
// (Float/Int/Uint), rounded to 0.01 °C; a value outside the ZCL range
// above (a reading already in 0.01 °C, NaN, inf) is refused instead of
// wrapping into 16 bits. Other attributes go through per-device
// `tz_zcl_write_attr` specs, which take °C too (thermostat_celsius_spec).
extern const TzConverter kTzThermostat;

// Data-driven ZCL writeAttributes encoder. Handles both standard
// (fc=0x10) and manufacturer-specific (fc=0x14) writes via
// `manufacturer_code` — zero means non-manu.
//
// Devices wire per-attribute TzConverters with a
// `ZclWriteSpec*` in `user_config`. Supports Bool/Uint8/Uint16/Uint32
// /Int8/Int16/Enum8/Enum16 + optional string-label → uint lookup.
struct ZclWriteLookup {
    const char*   label;
    std::uint32_t value;
};
// `flags` bit 0 (`kZclWriteFlagInvertBool`) inverts a Bool input before
// encoding — matches z2m's `valueOn=[true,0]` / `valueOff=[false,1]`
// pattern where the device's register is the opposite polarity from the
// user-facing label (e.g. zigbeetlc enable_display: 0=on, 1=off).
constexpr std::uint8_t kZclWriteFlagInvertBool = 0x01;
// `kZclWriteFlagDefaultResponse` sends the write with default responses
// enabled (fc 0x00 / 0x04): z2m `disableDefaultResponse: false`, which some
// firmwares (Namron Edge) need or they answer NOT_AUTHORIZED.
constexpr std::uint8_t kZclWriteFlagDefaultResponse = 0x02;

struct ZclWriteSpec {
    const char*   key;                  // input payload key
    std::uint16_t attr_id;
    std::uint8_t  attr_type;            // ZCL data-type byte
    std::uint16_t manufacturer_code;    // 0 = non-manu-specific
    const ZclWriteLookup* lookup;       // optional string-lookup
    std::uint8_t          lookup_count;
    std::uint8_t          flags = 0;    // kZclWriteFlag*
    // Numeric inputs are multiplied by this before rounding to the wire
    // integer: z2m `m.numeric({scale: N})` writes `value * N`. 1 = as-is.
    std::int32_t          multiplier = 1;
    // With max_value > min_value, a scaled write (multiplier != 1) whose
    // wire integer falls outside [min_value, max_value] is refused instead
    // of being cut to the attribute's width. 0/0 = unchecked.
    std::int32_t          min_value = 0;
    std::int32_t          max_value = 0;
};

// An int16 0.01 °C hvacThermostat attribute written in °C (z2m
// tz.thermostat_* / `scale: 100`), refused outside the ZCL range.
constexpr ZclWriteSpec thermostat_celsius_spec(const char* key, std::uint16_t attr_id,
                                               std::uint16_t manufacturer_code = 0) {
    return ZclWriteSpec{key, attr_id, 0x29, manufacturer_code, nullptr, 0, 0, 100,
                        kThermostatTempMin, kThermostatTempMax};
}

// ── Data-driven attribute DECODER (the read side of ZclWriteSpec) ──
//
// z2m `m.numeric` / `m.binary` / `m.enumLookup` over plain or custom
// attributes. One row per attribute; a def wraps its rows in a ZclAttrMap
// and an FzConverter built by `zcl_attr_fz(cluster, &map)`.
//   * `lookup` set   -> the raw value maps to a StringRef label; values the
//                       table does not know are dropped (z2m publishes
//                       undefined, which never reaches state).
//   * kZclAttrFlagBool -> nonzero raw publishes Bool true (kZclAttrFlagInvert:
//                       false).
//   * `divisor` > 1  -> Float raw / divisor (z2m `scale: N` on the read).
//   * otherwise      -> the decoded Value as-is (Uint/Int/Float/Bool).
// `manufacturer_code` != 0 restricts the map to frames carrying that code,
// which matters on unnamed custom clusters: an unlabelled cluster fails open
// in dispatch, so every converter of the def sees it.
inline constexpr std::uint8_t kZclAttrFlagBool = 0x01;
// With kZclAttrFlagBool: publish the opposite (z2m valueOn: ["ON", 0]).
inline constexpr std::uint8_t kZclAttrFlagInvert = 0x02;

struct ZclAttrRow {
    std::uint16_t attr_id;
    const char*   key;
    std::int32_t  divisor = 1;
    const ZclWriteLookup* lookup = nullptr;
    std::uint8_t  lookup_count = 0;
    std::uint8_t  flags = 0;
};

struct ZclAttrMap {
    const ZclAttrRow* rows;
    std::uint8_t      count;
    std::uint16_t     manufacturer_code = 0;
};

bool fz_zcl_attr_map(const DecodedMessage& msg,
                      const FzConverter& self,
                      const PreparedDefinition& def,
                      RuntimeContext& ctx,
                      FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);

constexpr FzConverter zcl_attr_fz(const char* cluster, const ZclAttrMap* map) {
    return FzConverter{
        .family            = FrameFamily::Zcl,
        .cluster           = cluster,
        .type_mask         = type_bit(MessageType::AttributeReport) |
                             type_bit(MessageType::ReadResponse),
        .command_id        = WILDCARD_CMD_ID,
        .attr_id           = WILDCARD_ATTR_ID,
        .endpoint          = WILDCARD_ENDPOINT,
        .frame_flags_mask  = 0,
        .frame_flags_value = 0,
        .direction         = Direction::ServerToClient,
        .fn                = { .zcl_fn = fz_zcl_attr_map },
        .user_config       = map,
    };
}

// genPowerCfg batteryVoltage (attr 0x0020, u8 in 100 mV) → `voltage` (mV) and
// `battery` (%) on a linear range: z2m `m.battery({voltageToPercentage:
// {min, max}})` = toPercentage(mV, min, max), clamped and rounded. 0xFF
// (invalid) is dropped. Users: Ecolink 4655BC0-R (2100..3000), Lumi
// MCCGQ13LM / WSDCGQ12LM (2850..3000).
struct BatteryVoltageRange { std::uint16_t min_mv; std::uint16_t max_mv; };

bool fz_battery_voltage_pct(const DecodedMessage& msg,
                            const FzConverter& self,
                            const PreparedDefinition& def,
                            RuntimeContext& ctx,
                            FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out);

constexpr FzConverter battery_voltage_pct_fz(const BatteryVoltageRange* range) {
    return FzConverter{
        .family            = FrameFamily::Zcl,
        .cluster           = "genPowerCfg",
        .type_mask         = type_bit(MessageType::AttributeReport) |
                             type_bit(MessageType::ReadResponse),
        .command_id        = WILDCARD_CMD_ID,
        .attr_id           = WILDCARD_ATTR_ID,
        .endpoint          = WILDCARD_ENDPOINT,
        .frame_flags_mask  = 0,
        .frame_flags_value = 0,
        .direction         = Direction::ServerToClient,
        .fn                = { .zcl_fn = fz_battery_voltage_pct },
        .user_config       = range,
    };
}


bool tz_zcl_write_attr(std::string_view key,
                        const Value& input,
                        const TzConverter& self,
                        const PreparedDefinition& def,
                        RuntimeContext& ctx,
                        std::span<std::uint8_t> out_frame,
                        std::size_t& out_size);

// Write-side companion: a TzConverter over one ZclWriteSpec.
constexpr TzConverter zcl_write_tz(const char* cluster, std::uint16_t cluster_id,
                                    const ZclWriteSpec* spec, std::uint8_t endpoint = 0) {
    return TzConverter{
        .key         = spec->key,
        .cluster     = cluster,
        .cluster_id  = cluster_id,
        .command_id  = 0x02,
        .fn          = tz_zcl_write_attr,
        .user_config = spec,
        .endpoint    = endpoint,
    };
}

// hvacThermostat acLouverPosition (0x0045, enum8) <-> `ac_louver_position`.
// fully_closed writes 1 (z2m v26.125.0); a read of 0 or 1 is fully_closed.
extern const FzConverter kFzAcLouverPosition;
extern const TzConverter kTzAcLouverPosition;
inline constexpr const char* kAcLouverPositions[] = {
    "fully_open", "fully_closed", "half_open", "quarter_open", "three_quarters_open" };

// z2m m.pollControl({longPollInterval: 24, checkinInterval: 13200}) as config
// steps: genPollCtrl setLongPollInterval (cmd 0x02, u32 quarter-seconds),
// then a checkinInterval (0x0000, u32) write. Not re-applied on announce.
inline constexpr std::uint8_t kLongPoll24qs[]     = { 24, 0x00, 0x00, 0x00 };
inline constexpr std::uint8_t kCheckin13200qs[]   = { 0x90, 0x33, 0x00, 0x00 };
inline constexpr ConfigStep kPollControl24Checkin13200[] = {
    { ConfigStepOp::Cmd,   1, 0x0020, 0x02, 0, kLongPoll24qs, sizeof(kLongPoll24qs), 0, 0 },
    { ConfigStepOp::Write, 1, 0x0020, 0x00, 0, kCheckin13200qs, sizeof(kCheckin13200qs), 0, 0, 0x0000, 0x23 },
};

// hvacUserInterfaceCfg (0x0204): z2m fz.hvac_user_interface decodes
// keypadLockout (attr 0x0001) through constants.keypadLockoutMode
// {unlock, lock1 … lock5} and tempDisplayMode (0x0000) as celsius /
// fahrenheit; tz.thermostat_keypad_lockout / _temperature_display_mode write
// them back (enum8).
extern const FzConverter kFzHvacUserInterface;
extern const TzConverter kTzKeypadLockout;
extern const TzConverter kTzTemperatureDisplayMode;
// Their lookups and write specs, also for a device whose user-interface
// cluster sits on another endpoint (`zcl_write_tz(..., &kKeypadLockoutSpec, ep)`).
inline constexpr ZclWriteLookup kKeypadLockoutModes[] = {
    {"unlock", 0}, {"lock1", 1}, {"lock2", 2}, {"lock3", 3}, {"lock4", 4}, {"lock5", 5} };
inline constexpr ZclWriteLookup kTemperatureDisplayModes[] = { {"celsius", 0}, {"fahrenheit", 1} };
inline constexpr ZclWriteSpec kKeypadLockoutSpec{ "keypad_lockout", 0x0001, 0x30, 0, kKeypadLockoutModes, 6 };
inline constexpr ZclWriteSpec kTemperatureDisplayModeSpec{ "temperature_display_mode", 0x0000, 0x30, 0, kTemperatureDisplayModes, 2 };

// closuresDoorLock command 0x21 (programming-event notification; ZCL /
// herdsman programmingEventNotification — R8 found 0x20 / 0x21 swapped).
// Decodes program_event_code into z2m's `action` enum
// ("master_code_changed" / "pin_code_added" / …) plus `action_user`,
// `action_source`, `action_source_name`. Use cross-vendor on locks.
extern const FzConverter kFzLockProgrammingEvent;

// closuresDoorLock command 0x20 (operation-event notification).
// Decodes op_event_code into `action` ("lock" / "unlock" /
// "key_unlock" / …) plus the same auxiliary fields as above.
extern const FzConverter kFzLockOperationEvent;

// closuresDoorLock setPinCode (cmd 0x05) / clearPinCode (cmd 0x07).
// Input format is a `StringRef` of `"<user_id>:<pin_digits>"`. An
// empty pin (e.g. `"5:"`) emits clearPinCode for that slot. user
// status defaults to enabled (1), user type to unrestricted (0).
extern const TzConverter kTzLockPinCode;

// closuresDoorLock soundVolume attribute write (0x0024 ENUM8).
// Accepts string label "silent" / "low" / "high".
extern const TzConverter kTzLockSoundVolume;

// closuresDoorLock autoRelockTime attribute write (0x0023 UINT32).
// Accepts numeric seconds OR a Bool (true/false → 1/0). The Bool
// coercion in `tz_zcl_write_attr` lets a single converter cover both
// z2m's `tz.lock_auto_relock_time` and `tz.easycode_auto_relock`.
extern const TzConverter kTzLockAutoRelockTime;

// closuresDoorLock commandGetUserStatusRsp decoder (cmd 0x05).
// Emits `user_id` (Uint), `user_status_raw` (Uint), and
// `user_status` (StringRef "available"/"enabled"/"disabled" when
// recognised). z2m fz.lock_user_status_response equivalent.
extern const FzConverter kFzLockUserStatusResponse;

// ssIasWd `maxDuration` (cluster 0x0502 attr 0x0000, UINT16 seconds).
// Read-side decoder + write-side encoder. Closes z2m
// `tz.ias_max_duration` + `tz.ts0216_duration` (latter writes the
// same attr) and the matching attribute-report decode.
extern const FzConverter kFzIasWdMaxDuration;
extern const TzConverter kTzIasWdMaxDuration;

// msOccupancySensing 0x0000 — emits `occupancy: bool` from bit 0
// of the bitmap8 attribute. z2m fz.occupancy equivalent.
extern const FzConverter kFzOccupancy;

// msCO2 (0x040D) MeasuredValue 0x0000 — single-precision float carrying
// the CO2 concentration as a mole fraction (e.g. 0.0004 = 400 ppm).
// Mirrors z2m `fz.co2`: `co2 = floor(measuredValue * 1e6)` → ppm (uint).
// Also tolerates already-scaled integer reports (some firmware pushes
// raw ppm as a u16) by passing them through unscaled.
extern const FzConverter kFzCO2;

// `pm25Measurement` (0x042A) MeasuredValue 0x0000 → "pm25".
// Mirrors z2m `fz.pm25`: the raw `measuredValue` with NO scaling — the
// device already reports µg/m³, the unit lives on the expose. The wire
// type is passed through (u16 → Uint, single float → Float). Note the
// herdsman cluster name has no `ms` prefix ("pm25Measurement").
// z2m-source: fromZigbee.ts `fz.pm25` / modernExtend.ts `m.pm25`.
extern const FzConverter kFzPm25;

// `msCarbonMonoxide` (0x040C) MeasuredValue 0x0000 → "co" (ppm, Uint).
// z2m ships no standalone `fz.co`; the carbon-monoxide *numeric* is
// `m.numeric({name:"co", cluster:"msCarbonMonoxide",
//   attribute:"measuredValue", scale:0.000001, unit:"ppm"})` (Heiman
// HM-722ESY-E / HS1CA-E / HM-636THV). modernExtend divides the raw
// value by `scale`, i.e. `co = measuredValue / 1e-6 = measuredValue *
// 1e6` — identical math to kFzCO2 (single-precision-float mole
// fraction, 0.0004 = 400 ppm). Already-scaled integer ppm reports pass
// through unscaled. The emitted key is `co` (a Numeric expose); this is
// NOT `carbon_monoxide`, which is z2m's IAS boolean detection binary.
extern const FzConverter kFzCO;

// hvacThermostat setpoint-limit attribute writes (INT16, 0.01 °C on the
// wire). Input is °C, as for the kTzThermostat setpoint (z2m
// tz.thermostat_{min,max}_{heat,cool}_setpoint_limit).
extern const TzConverter kTzMinHeatSetpointLimit;   // attr 0x0015
extern const TzConverter kTzMaxHeatSetpointLimit;   // attr 0x0016
extern const TzConverter kTzMinCoolSetpointLimit;   // attr 0x0017
extern const TzConverter kTzMaxCoolSetpointLimit;   // attr 0x0018

// hvacThermostat setpointRaiseLower (cluster cmd 0x00). Input:
// `Int`/`Uint` amount in 0.1 °C steps (mode defaults to both), or
// `StringRef` "heat:<steps>" / "cool:<steps>" / "both:<steps>" /
// "<steps>".
extern const TzConverter kTzSetpointRaiseLower;

}  // namespace zhc::generic

// Declare an ignore-style FzConverter at namespace scope. Lives in
// `.rodata` because every field is constexpr-initialised.
#define ZHC_FZ_IGNORE(var_name, cluster_str)                          \
    extern const ::zhc::FzConverter var_name{                         \
        .family            = ::zhc::FrameFamily::Zcl,                 \
        .cluster           = cluster_str,                             \
        .type_mask         = ::zhc::type_bit(                         \
                                 ::zhc::MessageType::AttributeReport) \
                           | ::zhc::type_bit(                         \
                                 ::zhc::MessageType::ReadResponse),   \
        .command_id        = ::zhc::WILDCARD_CMD_ID,                  \
        .attr_id           = ::zhc::WILDCARD_ATTR_ID,                 \
        .endpoint          = ::zhc::WILDCARD_ENDPOINT,                \
        .frame_flags_mask  = 0,                                       \
        .frame_flags_value = 0,                                       \
        .direction         = ::zhc::Direction::ServerToClient,        \
        .fn                = { .zcl_fn = ::zhc::generic::fz_ignore }, \
        .user_config       = nullptr,                                 \
    }
