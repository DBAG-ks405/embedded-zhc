// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: HOBEIAN ZG-107Z (TOF level sensor), ZG-307Z (circuit breaker) and
// ZG-807ZP (USB router), plain zigbeeModel fingerprints (z2m v26.139.0).
// ZG-107Z / ZG-307Z: tuyaBase({dp}), no time sync, configure = magic packet.
// Their lookups are over plain numbers upstream, so a value DP and an enum DP
// both decode: a NumericLookup row (first, so writes go out as value DPs, as
// upstream) plus an Enum row (R10 W2).
// ZG-807ZP: no converters and no exposes (upstream only reads linkquality,
// which the hub reports for every device).
// z2m-source: hobeian.ts #ZG-107Z, #ZG-307Z, #ZG-807ZP.
#include "definitions/tuya/_shared.hpp"
#include "definitions/tuya/dp.hpp"
#include "definitions/tuya/extend.hpp"
#include "definitions/tuya/factories.hpp"

namespace zhc::devices::tuya {
namespace {
using ::zhc::tuya::TuyaDpMapEntry;
using ::zhc::tuya::TuyaEnumEntry;
using ::zhc::tuya::kTuyaDpFlagNumericLookup;
constexpr auto kNum  = ::zhc::TuyaDpType::Numeric;
constexpr auto kEnum = ::zhc::TuyaDpType::Enum;

// ── ZG-107Z ─────────────────────────────────────────────────────────────────
constexpr TuyaEnumEntry kFillState[] = { {0, "normal"}, {1, "low"}, {2, "high"} };
constexpr TuyaEnumEntry kMeasure[]   = { {0, "measurement"} };
struct cfg107 {
    static constexpr TuyaDpMapEntry e[] = {
        ::zhc::tuya::dp::numeric(104, "tof_distance", 1000),
        ::zhc::tuya::dp::numeric(22, "fill_percent", 1),
        ::zhc::tuya::dp::numeric(2, "fill_depth", 1000),
        { 1, "fill_state", kNum, 1, kFillState, 3, kTuyaDpFlagNumericLookup },
        { 1, "fill_state", kEnum, 1, kFillState, 3 },
        { 105, "distance_measurement", kNum, 1, kMeasure, 1, kTuyaDpFlagNumericLookup },
        { 105, "distance_measurement", kEnum, 1, kMeasure, 1 },
        ::zhc::tuya::dp::binary(106, "online_mode"),
        ::zhc::tuya::dp::numeric(5, "battery", 1),
        ::zhc::tuya::dp::numeric(19, "installation_height", 1000),
        ::zhc::tuya::dp::numeric(21, "fill_depth_max", 1000),
        ::zhc::tuya::dp::numeric(8, "min_set", 1),
        ::zhc::tuya::dp::numeric(7, "max_set", 1),
        ::zhc::tuya::dp::numeric(102, "distance_sampling", 1),
        ::zhc::tuya::dp::numeric(103, "upload_threshold", 1),
        ::zhc::tuya::dp::numeric(107, "distance_calibration", 1000),
    };
    static constexpr ::zhc::tuya::TuyaDatapointMap dp_map{ e, sizeof(e) / sizeof(e[0]) };
};
using FX107 = ::zhc::tuya::factory::TuyaRw<cfg107>;

constexpr const char* kFillOpts[]    = { "normal", "low", "high" };
constexpr const char* kMeasureOpts[] = { "measurement" };
// The metre settings step 0.001 upstream: bounds kept, step left unset.
constexpr Expose kExp107[] = {
    {"tof_distance", ExposeType::Numeric, Access::State, "m", "TOF distance", nullptr, 0},
    {"fill_percent", ExposeType::Numeric, Access::State, "%", "Fill (liquid level) ratio", nullptr, 0},
    {"fill_depth", ExposeType::Numeric, Access::State, "m", "Fill depth", nullptr, 0},
    {"fill_state", ExposeType::Enum, Access::State, nullptr, "Fill (liquid level) status", kFillOpts, 3},
    {"distance_measurement", ExposeType::Enum, Access::Set, nullptr,
     "Active distance measurement (online mode needs to be enabled)", kMeasureOpts, 1},
    {"online_mode", ExposeType::Binary, Access::StateSet, nullptr, "Real-time online, poll rate 4 s to 10 s", nullptr, 0},
    {"battery", ExposeType::Numeric, Access::State, "%", nullptr, nullptr, 0, ExposeCategory::Diagnostic, 0, 100, 0},
    {"installation_height", ExposeType::Numeric, Access::StateSet, "m", "Distance from sensor to bottom of the tank",
     nullptr, 0, ExposeCategory::State, 0, 5, 0},
    {"fill_depth_max", ExposeType::Numeric, Access::StateSet, "m",
     "Maximum tank depth; fill depth = max fill depth - TOF distance + (installation height - max fill depth)",
     nullptr, 0, ExposeCategory::State, 0, 5, 0},
    {"min_set", ExposeType::Numeric, Access::StateSet, "%", "Fill minimum percentage threshold", nullptr, 0,
     ExposeCategory::Config, 0, 100, 1},
    {"max_set", ExposeType::Numeric, Access::StateSet, "%", "Fill maximum percentage threshold", nullptr, 0,
     ExposeCategory::Config, 0, 100, 1},
    {"distance_sampling", ExposeType::Numeric, Access::StateSet, "s", "Distance sampling interval", nullptr, 0,
     ExposeCategory::State, 0, 3600, 1},
    {"upload_threshold", ExposeType::Numeric, Access::StateSet, "mm",
     "Difference threshold for distance information upload", nullptr, 0, ExposeCategory::State, 5, 1000, 1},
    {"distance_calibration", ExposeType::Numeric, Access::StateSet, "m", "TOF distance calibration", nullptr, 0,
     ExposeCategory::State, -1, 1, 0},
};

// ── ZG-307Z ─────────────────────────────────────────────────────────────────
constexpr TuyaEnumEntry kFault[] = {
    {0, "clear"}, {1u << 0, "short_circuit_alarm"}, {1u << 1, "surge_alarm"}, {1u << 2, "overload_alarm"},
    {1u << 3, "leakagecurr_alarm"}, {1u << 4, "temp_dif_fault"}, {1u << 5, "fire_alarm"},
    {1u << 6, "high_power_alarm"}, {1u << 7, "self_test_alarm"}, {1u << 8, "ov_cr"}, {1u << 9, "unbalance_alarm"},
    {1u << 10, "ov_vol"}, {1u << 11, "undervoltage_alarm"}, {1u << 12, "miss_phase_alarm"},
    {1u << 13, "outage_alarm"}, {1u << 14, "magnetism_alarm"}, {1u << 15, "credit_alarm"},
    {1u << 16, "no_balance_alarm"}, {1u << 18, "overcur_early_warning"}, {1u << 19, "overvol_early_warning"},
    {1u << 20, "overpow_early_warning"}, {1u << 21, "undvol_early_warning"}, {1u << 22, "higtemp_early_warning"},
};
constexpr std::uint8_t kFaultCount = sizeof(kFault) / sizeof(kFault[0]);
constexpr TuyaEnumEntry kStatus[]  = { {0, "off"}, {1, "on"}, {2, "manual_on"} };
constexpr TuyaEnumEntry kRemote[]  = { {0, "remote_only"}, {1, "panel_only"}, {2, "all"} };
constexpr TuyaEnumEntry kRelayOn[] = { {0, "Off"}, {1, "On"}, {2, "Restore"} };
constexpr TuyaEnumEntry kRefresh[] = { {0, "clr_alarm"}, {1, "refresh"} };
struct cfg307 {
    static constexpr TuyaDpMapEntry e[] = {
        ::zhc::tuya::dp::numeric(1, "energy", 100),
        ::zhc::tuya::dp::numeric(111, "voltage", 1),
        ::zhc::tuya::dp::numeric(112, "power", 1),
        ::zhc::tuya::dp::numeric(113, "current", 1000),
        ::zhc::tuya::dp::numeric(32, "ac_frequency", 100),
        { 9, "fault", kNum, 1, kFault, kFaultCount, kTuyaDpFlagNumericLookup },
        { 9, "fault", kEnum, 1, kFault, kFaultCount },
        ::zhc::tuya::dp::binary(11, "switch_prepayment"),
        ::zhc::tuya::dp::binary(12, "clear_energy"),
        ::zhc::tuya::dp::numeric(13, "balance_energy", 100),
        ::zhc::tuya::dp::numeric(14, "charge_energy", 100),
        ::zhc::tuya::dp::numeric(15, "leakage_current", 10),
        ::zhc::tuya::dp::binary(16, "state"),
        ::zhc::tuya::dp::numeric(56, "switch_times", 1),
        ::zhc::tuya::dp::numeric(47, "temperature", 10),
        ::zhc::tuya::dp::binary(106, "over_current_breaker"),
        ::zhc::tuya::dp::numeric(105, "over_current_threshold", 10),
        ::zhc::tuya::dp::binary(102, "over_voltage_breaker"),
        ::zhc::tuya::dp::numeric(101, "over_voltage_threshold", 10),
        ::zhc::tuya::dp::binary(104, "under_voltage_breaker"),
        ::zhc::tuya::dp::numeric(103, "under_voltage_threshold", 10),
        ::zhc::tuya::dp::binary(110, "over_load_breaker"),
        ::zhc::tuya::dp::numeric(109, "over_load_threshold", 1),
        ::zhc::tuya::dp::binary(108, "high_temperature_breaker"),
        ::zhc::tuya::dp::numeric(107, "high_temperature_threshold", 10),
        { 51, "status", kNum, 1, kStatus, 3, kTuyaDpFlagNumericLookup },
        { 51, "status", kEnum, 1, kStatus, 3 },
        { 60, "remote_mode", kNum, 1, kRemote, 3, kTuyaDpFlagNumericLookup },
        { 60, "remote_mode", kEnum, 1, kRemote, 3 },
        { 61, "relay_power_on_state", kNum, 1, kRelayOn, 3, kTuyaDpFlagNumericLookup },
        { 61, "relay_power_on_state", kEnum, 1, kRelayOn, 3 },
        ::zhc::tuya::dp::binary(36, "maintenance_lock"),
        { 114, "data_refresh", kNum, 1, kRefresh, 2, kTuyaDpFlagNumericLookup },
        { 114, "data_refresh", kEnum, 1, kRefresh, 2 },
        ::zhc::tuya::dp::binary(34, "factory_reset"),
    };
    static constexpr ::zhc::tuya::TuyaDatapointMap dp_map{ e, sizeof(e) / sizeof(e[0]) };
};
using FX307 = ::zhc::tuya::factory::TuyaRw<cfg307>;

constexpr const char* kStatusOpts[]  = { "off", "on", "manual_on" };
constexpr const char* kRemoteOpts[]  = { "remote_only", "panel_only", "all" };
constexpr const char* kRelayOpts[]   = { "Off", "On", "Restore" };
constexpr const char* kRefreshOpts[] = { "clr_alarm", "refresh" };
constexpr const char* kFaultOpts[] = {
    "clear", "short_circuit_alarm", "surge_alarm", "overload_alarm", "leakagecurr_alarm", "temp_dif_fault",
    "fire_alarm", "high_power_alarm", "self_test_alarm", "ov_cr", "unbalance_alarm", "ov_vol",
    "undervoltage_alarm", "miss_phase_alarm", "outage_alarm", "magnetism_alarm", "credit_alarm",
    "no_balance_alarm", "overcur_early_warning", "overvol_early_warning", "overpow_early_warning",
    "undvol_early_warning", "higtemp_early_warning",
};
constexpr Expose kExp307[] = {
    {"state", ExposeType::Binary, Access::StateSet, nullptr, "Circuit breaker switch", nullptr, 0},
    {"energy", ExposeType::Numeric, Access::State, "kWh", "Total forward energy", nullptr, 0},
    {"power", ExposeType::Numeric, Access::State, "W", "Active power", nullptr, 0},
    {"voltage", ExposeType::Numeric, Access::State, "V", nullptr, nullptr, 0},
    {"current", ExposeType::Numeric, Access::State, "A", nullptr, nullptr, 0},
    {"ac_frequency", ExposeType::Numeric, Access::State, "Hz", nullptr, nullptr, 0},
    {"temperature", ExposeType::Numeric, Access::State, "°C", "Current temperature", nullptr, 0},
    {"leakage_current", ExposeType::Numeric, Access::State, "A", "Residual current", nullptr, 0},
    {"over_current_breaker", ExposeType::Binary, Access::StateSet, nullptr, "Overcurrent alarm enabled", nullptr, 0},
    {"over_current_threshold", ExposeType::Numeric, Access::StateSet, "A", "Overcurrent threshold", nullptr, 0,
     ExposeCategory::State, 1, 63, 0},
    {"over_voltage_breaker", ExposeType::Binary, Access::StateSet, nullptr, "Overvoltage alarm enabled", nullptr, 0},
    {"over_voltage_threshold", ExposeType::Numeric, Access::StateSet, "V", "Overvoltage threshold", nullptr, 0,
     ExposeCategory::State, 1, 265, 0},
    {"under_voltage_breaker", ExposeType::Binary, Access::StateSet, nullptr, "Undervoltage alarm enabled", nullptr, 0},
    {"under_voltage_threshold", ExposeType::Numeric, Access::StateSet, "V", "Undervoltage threshold", nullptr, 0,
     ExposeCategory::State, 1, 265, 0},
    {"over_load_breaker", ExposeType::Binary, Access::StateSet, nullptr, "Overload alarm enabled", nullptr, 0},
    {"over_load_threshold", ExposeType::Numeric, Access::StateSet, "W", "Overload threshold", nullptr, 0,
     ExposeCategory::State, 1, 15000, 0},
    {"high_temperature_breaker", ExposeType::Binary, Access::StateSet, nullptr, "Temperature alarm enabled", nullptr, 0},
    {"high_temperature_threshold", ExposeType::Numeric, Access::StateSet, "°C", "Temperature threshold", nullptr, 0,
     ExposeCategory::State, 1, 150, 0},
    {"switch_prepayment", ExposeType::Binary, Access::StateSet, nullptr, "Prepaid function switch", nullptr, 0},
    {"clear_energy", ExposeType::Binary, Access::Set, nullptr, "Clear remaining available energy", nullptr, 0},
    {"balance_energy", ExposeType::Numeric, Access::State, "kWh", "Remaining available energy", nullptr, 0},
    {"charge_energy", ExposeType::Numeric, Access::Set, "kWh", "Energy recharge", nullptr, 0,
     ExposeCategory::State, 0, 999999, 0},
    {"switch_times", ExposeType::Numeric, Access::State, nullptr, "Total accumulated switch on/off times", nullptr, 0},
    {"status", ExposeType::Enum, Access::State, nullptr, "Switch status (off, on, manual on)", kStatusOpts, 3},
    {"remote_mode", ExposeType::Enum, Access::StateSet, nullptr, "Switch control mode", kRemoteOpts, 3},
    {"relay_power_on_state", ExposeType::Enum, Access::StateSet, nullptr, "Relay power-on state setting",
     kRelayOpts, 3},
    {"maintenance_lock", ExposeType::Binary, Access::StateSet, nullptr, "Maintenance lock", nullptr, 0},
    {"data_refresh", ExposeType::Enum, Access::StateSet, nullptr, "Refresh current, voltage, power", kRefreshOpts, 2},
    {"factory_reset", ExposeType::Binary, Access::Set, nullptr, "Factory reset", nullptr, 0},
    {"fault", ExposeType::Enum, Access::State, nullptr, "Fault alarm", kFaultOpts,
     sizeof(kFaultOpts) / sizeof(kFaultOpts[0])},
};

constexpr const char* kM107[] = { "ZG-107Z" };
constexpr const char* kM307[] = { "ZG-307Z" };
constexpr const char* kM807[] = { "ZG-807ZP" };
}  // namespace

extern const PreparedDefinition kDef_ZG_107Z{
    .zigbee_models=kM107, .zigbee_models_count=sizeof(kM107)/sizeof(kM107[0]),
    .manufacturer_name_prefix=nullptr, .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="ZG-107Z", .vendor="HOBEIAN",
    .meta=nullptr, .exposes=kExp107, .exposes_count=sizeof(kExp107)/sizeof(kExp107[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=FX107::fz_list, .from_zigbee_count=FX107::fz_count,
    .to_zigbee=FX107::tz_list, .to_zigbee_count=FX107::tz_count,
    .configure=::zhc::tuya::extend::tuya_base_configure(), .on_event=nullptr,
    .config_steps=::zhc::tuya::kConfigStepsTuyaMagicPacket,
    .config_steps_count=::zhc::tuya::kConfigStepsTuyaMagicPacketCount,
};

extern const PreparedDefinition kDef_ZG_307Z{
    .zigbee_models=kM307, .zigbee_models_count=sizeof(kM307)/sizeof(kM307[0]),
    .manufacturer_name_prefix=nullptr, .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="ZG-307Z", .vendor="HOBEIAN",
    .meta=nullptr, .exposes=kExp307, .exposes_count=sizeof(kExp307)/sizeof(kExp307[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=FX307::fz_list, .from_zigbee_count=FX307::fz_count,
    .to_zigbee=FX307::tz_list, .to_zigbee_count=FX307::tz_count,
    .configure=::zhc::tuya::extend::tuya_base_configure(), .on_event=nullptr,
    .config_steps=::zhc::tuya::kConfigStepsTuyaMagicPacket,
    .config_steps_count=::zhc::tuya::kConfigStepsTuyaMagicPacketCount,
};

extern const PreparedDefinition kDef_ZG_807ZP{
    .zigbee_models=kM807, .zigbee_models_count=sizeof(kM807)/sizeof(kM807[0]),
    .manufacturer_name_prefix=nullptr, .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="ZG-807ZP", .vendor="HOBEIAN",
    .meta=nullptr, .exposes=nullptr, .exposes_count=0,
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=nullptr, .from_zigbee_count=0,
    .to_zigbee=nullptr, .to_zigbee_count=0,
    .configure=nullptr, .on_event=nullptr,
};

}  // namespace zhc::devices::tuya
