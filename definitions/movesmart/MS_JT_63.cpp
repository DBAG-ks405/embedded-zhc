// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: MoveSmart MS-JT-63, DIN-rail switch with power monitoring and
// auto-reclosing, TS0601 _TZE204_lnsk1ead (z2m v26.139.0).
// tuyaBase({dp}), no time sync; configure = magic packet.
//   DP1 energy /100, DP3 / DP4 ignored, DP6 phaseVariant3 (V u16 /10,
//   I u24 /1000, P u24: the 24-bit expander, as the R10 SPM01 ruling),
//   DP10 fault, DP16 state, DP18 meter_id (u32 BE of the raw bytes),
//   DP23 power_outage_memory, DP102 recover_cnt, DP104 recover_enable,
//   DP107 leak_delay, DP127 status, DP134 relay_power_on_state.
// DP10 / DP23 / DP134 are upstream lookups with plain numbers, which decode a
// value DP and an enum DP alike: a NumericLookup row (first, so writes go out
// as value DPs, as upstream) plus an Enum row (R10 W2). The fault expose lists
// the lookup's labels; upstream's expose lists another table (an upstream
// mismatch the triage chose to resolve towards the decoder).
// z2m-source: movesmart.ts #MS-JT-63.
#include "definitions/tuya/_shared.hpp"
#include "definitions/tuya/dp.hpp"
#include "definitions/tuya/extend.hpp"
#include "definitions/tuya/factories.hpp"

namespace zhc::devices::movesmart {
namespace {
using ::zhc::tuya::TuyaDpMapEntry;
using ::zhc::tuya::TuyaEnumEntry;
using ::zhc::tuya::kTuyaDpFlagNumericLookup;

// DP18: the first four raw bytes as an unsigned big-endian id (a number
// passes through), kept as an integer so ids above 2^24 stay exact.
bool expand_meter_id(const TuyaDpMapEntry& e, const Value& raw, RuntimeContext&,
                     FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    Value v{}; v.type = ValueType::Int;
    if (raw.type == ValueType::BytesRef && raw.bytes.size() >= 4) {
        v.i = (static_cast<std::int64_t>(raw.bytes[0]) << 24) | (raw.bytes[1] << 16) | (raw.bytes[2] << 8) | raw.bytes[3];
    } else if (raw.type == ValueType::Int) {
        v.i = raw.i;
    } else if (raw.type == ValueType::Uint) {
        v.i = static_cast<std::int64_t>(raw.u);
    } else {
        return false;
    }
    out.put(e.out_key, v);
    return true;
}

constexpr TuyaEnumEntry kFault[] = {
    {0, "clear"}, {1, "ov_cr"}, {2, "unbalance_alarm"}, {4, "ov_vol"}, {8, "undervoltage_alarm"},
    {16, "miss_phase_alarm"}, {32, "outage_alarm"}, {64, "magnetism_alarm"}, {128, "terminal_alarm"},
    {256, "cover_alarm"}, {512, "credit_alarm"}, {1024, "no_balance_alarm"}, {2048, "battery_alarm"},
    {4096, "meter_hardware_alarm"},
};
constexpr std::uint8_t kFaultCount = sizeof(kFault) / sizeof(kFault[0]);
constexpr TuyaEnumEntry kOutage[]  = { {0, "on"}, {1, "off"}, {2, "restore"} };
constexpr TuyaEnumEntry kStatus[]  = { {0, "0"}, {1, "1"}, {2, "2"} };
constexpr TuyaEnumEntry kRelayOn[] = { {0, "Off"}, {1, "On"}, {2, "Restore"} };

struct cfg {
    static constexpr TuyaDpMapEntry e[] = {
        ::zhc::tuya::dp::numeric(1, "energy", 100),
        ::zhc::tuya::dp::ignored(3),
        ::zhc::tuya::dp::ignored(4),
        ::zhc::tuya::dp::phase_variant2_with_phase(6, &::zhc::tuya::kTuyaPhaseKeysPlain),
        { 10, "fault", ::zhc::TuyaDpType::Numeric, 1, kFault, kFaultCount, kTuyaDpFlagNumericLookup },
        { 10, "fault", ::zhc::TuyaDpType::Enum, 1, kFault, kFaultCount },
        ::zhc::tuya::dp::binary(16, "state"),
        { 18, "meter_id", ::zhc::TuyaDpType::Raw, 1, nullptr, 0, 0, 0.0f, &expand_meter_id, nullptr },
        { 23, "power_outage_memory", ::zhc::TuyaDpType::Numeric, 1, kOutage, 3, kTuyaDpFlagNumericLookup },
        { 23, "power_outage_memory", ::zhc::TuyaDpType::Enum, 1, kOutage, 3 },
        ::zhc::tuya::dp::numeric(102, "recover_cnt", 1),
        ::zhc::tuya::dp::binary(104, "recover_enable"),
        ::zhc::tuya::dp::numeric(107, "leak_delay", 1),
        ::zhc::tuya::dp::enum_lookup(127, "status", kStatus, 3),
        { 134, "relay_power_on_state", ::zhc::TuyaDpType::Numeric, 1, kRelayOn, 3, kTuyaDpFlagNumericLookup },
        { 134, "relay_power_on_state", ::zhc::TuyaDpType::Enum, 1, kRelayOn, 3 },
    };
    static constexpr ::zhc::tuya::TuyaDatapointMap dp_map{ e, sizeof(e) / sizeof(e[0]) };
};
using FX = ::zhc::tuya::factory::TuyaRw<cfg>;

constexpr const char* kOutageOpts[] = { "on", "off", "restore" };
constexpr const char* kFaultOpts[] = {
    "clear", "ov_cr", "unbalance_alarm", "ov_vol", "undervoltage_alarm", "miss_phase_alarm", "outage_alarm",
    "magnetism_alarm", "terminal_alarm", "cover_alarm", "credit_alarm", "no_balance_alarm", "battery_alarm",
    "meter_hardware_alarm",
};
constexpr const char* kStatusOpts[]  = { "0", "1", "2" };
constexpr const char* kRelayOpts[]   = { "Off", "On", "Restore" };
constexpr Expose kExposes[] = {
    {"state", ExposeType::Binary, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"power", ExposeType::Numeric, Access::State, "W", "Instantaneous measured power", nullptr, 0},
    {"current", ExposeType::Numeric, Access::State, "A", "Instantaneous measured electrical current", nullptr, 0},
    {"voltage", ExposeType::Numeric, Access::State, "V", "Measured electrical potential value", nullptr, 0},
    {"energy", ExposeType::Numeric, Access::State, "kWh", "Consumed energy", nullptr, 0},
    {"power_outage_memory", ExposeType::Enum, Access::StateSet, nullptr, "Recover state after power outage",
     kOutageOpts, 3},
    {"fault", ExposeType::Enum, Access::State, nullptr, "Fault status of the device", kFaultOpts,
     sizeof(kFaultOpts) / sizeof(kFaultOpts[0])},
    {"meter_id", ExposeType::String, Access::State, nullptr, "Meter ID", nullptr, 0},
    {"recover_cnt", ExposeType::Numeric, Access::StateSet, nullptr, "Reclosing attempt limit", nullptr, 0,
     ExposeCategory::State, 1, 99, 0},
    {"recover_enable", ExposeType::Binary, Access::StateSet, nullptr, "Reclosing enable", nullptr, 0},
    {"leak_delay", ExposeType::Numeric, Access::StateSet, nullptr, "Reclosing recovery time", nullptr, 0,
     ExposeCategory::State, 1, 99, 0},
    {"status", ExposeType::Enum, Access::State, nullptr, "Device status", kStatusOpts, 3},
    {"relay_power_on_state", ExposeType::Enum, Access::StateSet, nullptr, "Relay power-on state setting",
     kRelayOpts, 3},
};
constexpr const char* kModels[] = { "TS0601" };
constexpr const char* kManus[]  = { "_TZE204_lnsk1ead" };
}  // namespace

extern const PreparedDefinition kDef_MS_JT_63{
    .zigbee_models=kModels, .zigbee_models_count=sizeof(kModels)/sizeof(kModels[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kManus, .manufacturer_names_count=sizeof(kManus)/sizeof(kManus[0]),
    .model="MS-JT-63", .vendor="MoveSmart",
    .meta=nullptr, .exposes=kExposes, .exposes_count=sizeof(kExposes)/sizeof(kExposes[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=FX::fz_list, .from_zigbee_count=FX::fz_count,
    .to_zigbee=FX::tz_list, .to_zigbee_count=FX::tz_count,
    .configure=::zhc::tuya::extend::tuya_base_configure(), .on_event=nullptr,
    .config_steps=::zhc::tuya::kConfigStepsTuyaMagicPacket,
    .config_steps_count=::zhc::tuya::kConfigStepsTuyaMagicPacketCount,
};

}  // namespace zhc::devices::movesmart
