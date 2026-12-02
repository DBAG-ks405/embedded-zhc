// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 2: Nodon TRV-4-1-00 — hand-rewrite (manuSpec + extra exposes).
// Thermostatic Radiator Valve.
//
// z2m wires `m.battery() + nodonModernExtend.trvMode() +
//           nodonModernExtend.valvePosition() + trvErrorStatus() +
//           fz.thermostat + host_flags` plus 11 `tz.thermostat_*` setters.
// NodOn re-uses the eurotronic manuSpec attribute IDs, written under
// NXP_SEMICONDUCTORS (0x1037, z2m `nodonTrvOptions`).
//
// trv_mode (0x4000) / valve_position (0x4001) decode via
// kFzNodonTrvExtras — z2m's enumLookup/numeric modernExtends generate a
// read path, but the generic kFzThermostat only handles 0x0000 /
// 0x0012 / 0x001C. z2m v26.139.0 parity: valve_position is 0..250 on the
// wire (scale 2.5, so >40 % was dropped before), trv_mode / valve_position
// write under 0x1037 (was NodOn 0x128B), and kFzNodonTrvExtras also
// decodes pi_heating_demand (0x0008, raw), error_status (0x4002) and
// hostFlags 0x4008 (child_lock / mirror_display, read-only here: the
// writes are a read-modify-write of a u24, not ported). Configure binds
// and reports as upstream.
//
// Still-TODO: child_lock / mirror_display writes, unoccupied_heating_setpoint,
// min/max_heat_setpoint_limit, setpoint_raise_lower,
// control_sequence_of_operation, local_temperature_calibration. The generic
// `kTzThermostat` only covers occupied_heating_setpoint + system_mode.
//
// z2m-source: nodon.ts #TRV-4-1-00.
#include "definitions/_generic/_shared.hpp"
#include "definitions/nodon/_shared.hpp"

namespace zhc::devices::nodon {
namespace {
const FzConverter* const kFz_TRV_4_1_00[] = {
    &::zhc::generic::kFzBattery,
    &::zhc::generic::kFzThermostat,
    &kFzNodonTrvExtras,
};
const TzConverter* const kTz_TRV_4_1_00[] = {
    &::zhc::generic::kTzThermostat,
    &kTzNodonTrvMode,
    &kTzNodonValvePosition,
};
constexpr const char* kModels_TRV_4_1_00[] = { "TRV-4-1-00" };

}  // namespace


constexpr const char* kErrorStatusOpts[] = { "valve_blocked", "valve_too_slow", "adaptation_failed", "battery_low", "ok" };

// Hand-aligned to z2m exposes (subset — see header TODO list).
constexpr Expose kAutoExposes[] = {
    {"battery",                  ExposeType::Numeric, Access::State, "%", nullptr, nullptr, 0,
        ExposeCategory::Diagnostic},
    {"voltage",                  ExposeType::Numeric, Access::State, "mV", nullptr, nullptr, 0,
        ExposeCategory::Diagnostic},
    {"local_temperature",        ExposeType::Numeric, Access::State,    "°C", nullptr, nullptr, 0},
    {"current_heating_setpoint", ExposeType::Numeric, Access::StateSet, "°C", nullptr, nullptr, 0},
    {"system_mode",              ExposeType::Enum,    Access::StateSet, nullptr,
        "off / auto / heat", nullptr, 0},
    {"trv_mode",                 ExposeType::Enum,    Access::StateSet, nullptr,
        "auto / valve_position_mode / manual", nullptr, 0, ExposeCategory::Config},
    {"valve_position",           ExposeType::Numeric, Access::StateSet, "%",
        "Directly control the radiator valve when `trv_mode` is set to `valve_position_mode`."
        "The values range from 0 (valve closed) to 100 (valve fully open) in %.",
        nullptr, 0, ExposeCategory::Config, 0, 100, 1},
    {"pi_heating_demand",        ExposeType::Numeric, Access::State,    "%",
        "Position of the valve (= demanded heat) where 0% is fully closed and 100% is fully open", nullptr, 0},
    {"error_status",             ExposeType::Enum,    Access::State,    nullptr,
        "Error reported by the valve: `adaptation_failed` (E1), `valve_too_slow` (E2), `valve_blocked` (E3)",
        kErrorStatusOpts, sizeof(kErrorStatusOpts) / sizeof(kErrorStatusOpts[0]), ExposeCategory::Diagnostic},
    {"child_lock",               ExposeType::Binary,  Access::State,    nullptr,
        "Enables/disables physical input on the device", nullptr, 0},
    {"mirror_display",           ExposeType::Binary,  Access::State,    nullptr,
        "Mirror display of the thermostat. Useful when it is mounted in a way where the display is presented upside down.",
        nullptr, 0},
};

constexpr BindingSpec kAutoBindings[] = {
    {1, 0x0001},
    {1, 0x0201},
};
// --- end auto-generated block ---

// z2m configure: thermostatTemperature / PIHeatingDemand / Occupied- and
// UnoccupiedHeatingSetpoint (0..1 h, change 10), hostFlags under 0x1037, and
// m.battery()'s batteryPercentageRemaining.
constexpr ReportingSpec kReports[] = {
    {1, 0x0201, 0x0000, 0x29, 0, 3600, 10, 0},
    {1, 0x0201, 0x0008, 0x20, 0, 3600, 10, 0},
    {1, 0x0201, 0x0012, 0x29, 0, 3600, 10, 0},
    {1, 0x0201, 0x0014, 0x29, 0, 3600, 10, 0},
    {1, 0x0201, 0x4008, 0x22, 0, 3600, 1, 0x1037},
    {1, 0x0001, 0x0021, 0x20, 3600, 65000, 10, 0},
};

extern const PreparedDefinition kDef_TRV_4_1_00{
    .zigbee_models=kModels_TRV_4_1_00, .zigbee_models_count=sizeof(kModels_TRV_4_1_00)/sizeof(kModels_TRV_4_1_00[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="TRV-4-1-00", .vendor="Nodon",
    .meta=nullptr, .exposes=kAutoExposes, .exposes_count=sizeof(kAutoExposes)/sizeof(kAutoExposes[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz_TRV_4_1_00, .from_zigbee_count=sizeof(kFz_TRV_4_1_00)/sizeof(kFz_TRV_4_1_00[0]),
    .to_zigbee=kTz_TRV_4_1_00, .to_zigbee_count=sizeof(kTz_TRV_4_1_00)/sizeof(kTz_TRV_4_1_00[0]),
    .configure=nullptr, .on_event=nullptr,
.bindings=kAutoBindings,.bindings_count=sizeof(kAutoBindings)/sizeof(kAutoBindings[0]),
    .reports=kReports, .reports_count=sizeof(kReports)/sizeof(kReports[0]),
};

}  // namespace zhc::devices::nodon
