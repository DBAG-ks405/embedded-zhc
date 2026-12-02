// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: HomyCloud EPT-A30Z/GY-PL, 3-in-1 thermostat panel (AC, fresh air and
// floor heating), TS0601 _TZE200_urvgsb2x (z2m v26.139.0).
// tuyaBase({dp, timeStart 1970}); configure = magic packet; OTA not ported.
// system_mode_ac folds DP1 (AC power, Bool) and DP4 (AC mode enum auto 0,
// cool 1, heat 2, dry 3, fan_only 4): read = "off" while the power is off,
// else the last mode ("cool" until one is reported, as upstream); write "off"
// = DP1 false, any mode = DP1 true + DP4 in one setData frame (upstream sends
// two). Power and mode are kept per device in DeviceRuntimeState::scratch[0]
// and [1], so a hub restart forgets them until the panel reports again.
// DP3 feeds both local_temperature_ac and local_temperature_floor.
// z2m's two climate exposes (endpoints ac / floor, both endpoint 1) ship flat:
// the keys carry their _ac / _floor suffix themselves.
// z2m-source: homycloud.ts #EPT-A30Z/GY-PL.
#include <cstring>
#include "definitions/tuya/_shared.hpp"
#include "definitions/tuya/dp.hpp"
#include "definitions/tuya/extend.hpp"
#include "definitions/tuya/factories.hpp"
#include "zhc/runtime/dispatch.hpp"
#include "zhc/runtime/store.hpp"

namespace zhc::devices::homycloud {
namespace {
using ::zhc::tuya::TuyaDpMapEntry;
using ::zhc::tuya::TuyaEnumEntry;
using Payload = FixedPayload<ZHC_FIXED_PAYLOAD_CAP>;

constexpr const char* kAcModes[] = { "auto", "cool", "heat", "dry", "fan_only" };
constexpr std::uint8_t kAcModeCount = sizeof(kAcModes) / sizeof(kAcModes[0]);
constexpr std::size_t  kPowerSlot = 0;   // 0 unknown, 1 off, 2 on
constexpr std::size_t  kModeSlot  = 1;   // 0 unknown, else mode index + 1

void put_mode(Payload& out, bool power_off, std::uint8_t mode_plus_one) {
    Value v{}; v.type = ValueType::StringRef;
    v.str = power_off ? "off" : (mode_plus_one ? kAcModes[mode_plus_one - 1] : "cool");
    out.put("system_mode_ac", v);
}

// DP1 AC power.
bool expand_ac_power(const TuyaDpMapEntry&, const Value& raw, RuntimeContext& ctx, Payload& out) {
    bool on = false;
    if      (raw.type == ValueType::Bool) on = raw.b;
    else if (raw.type == ValueType::Uint) on = raw.u != 0;
    else if (raw.type == ValueType::Int)  on = raw.i != 0;
    else return false;
    auto* st = ctx.device_state();
    if (st) st->scratch[kPowerSlot] = on ? 2 : 1;
    put_mode(out, !on, st ? st->scratch[kModeSlot] : 0);
    return true;
}

// DP4 AC mode.
bool expand_ac_mode(const TuyaDpMapEntry&, const Value& raw, RuntimeContext& ctx, Payload& out) {
    if (raw.type != ValueType::Uint || raw.u >= kAcModeCount) return false;
    const auto mode = static_cast<std::uint8_t>(raw.u + 1);
    auto* st = ctx.device_state();
    if (st) st->scratch[kModeSlot] = mode;
    put_mode(out, st && st->scratch[kPowerSlot] == 1, mode);
    return true;
}

// system_mode_ac write: "off" = DP1 false; a mode = DP1 true + DP4 enum.
bool tz_system_mode_ac(std::string_view, const Value& in, const TzConverter&, const PreparedDefinition&,
                       RuntimeContext&, std::span<std::uint8_t> out, std::size_t& out_size) {
    out_size = 0;
    if (in.type != ValueType::StringRef || !in.str) return false;
    constexpr auto kBool = static_cast<std::uint8_t>(::zhc::TuyaDpType::Bool);
    constexpr auto kEnum = static_cast<std::uint8_t>(::zhc::TuyaDpType::Enum);
    const bool off = std::strcmp(in.str, "off") == 0;
    std::uint8_t mode = 0;
    while (!off && mode < kAcModeCount && std::strcmp(in.str, kAcModes[mode]) != 0) ++mode;
    if (!off && mode == kAcModeCount) return false;
    const std::uint8_t frame[] = {
        0x01, 0x00, 0x00, 0x00, 0x01,              // fc, tsn (platform patches), setData, seq
        1, kBool, 0x00, 0x01, static_cast<std::uint8_t>(off ? 0 : 1),
        4, kEnum, 0x00, 0x01, mode,
    };
    const std::size_t n = off ? 10 : sizeof(frame);
    if (out.size() < n) return false;
    std::memcpy(out.data(), frame, n);
    out_size = n;
    return true;
}

constexpr TuyaEnumEntry kFanMode[]     = { {0, "low"}, {1, "medium"}, {2, "high"}, {3, "auto"} };
constexpr TuyaEnumEntry kBacklight[]   = { {0, "full"}, {1, "low"}, {2, "off"} };
constexpr TuyaEnumEntry kTimeout[]     = { {0, "always_on"}, {1, "10s"}, {2, "30s"}, {3, "1min"},
                                           {4, "5min"}, {5, "10min"}, {6, "30min"} };
constexpr TuyaEnumEntry kSpeed[]       = { {0, "low"}, {1, "medium"}, {2, "high"} };
constexpr TuyaEnumEntry kPage[]        = { {0, "ac"}, {1, "fresh_air"}, {2, "floor"} };
constexpr TuyaEnumEntry kFloorMode[]   = { {1, "heat"}, {0, "off"} };
constexpr TuyaEnumEntry kSystemCfg[]   = { {0, "AC"}, {1, "HE"}, {2, "AH"}, {3, "NF"}, {4, "AN"}, {5, "NH"}, {6, "AL"} };
constexpr TuyaEnumEntry kAction[]      = { {1, "screen_wake"} };

struct cfg {
    static constexpr TuyaDpMapEntry e[] = {
        // DP1 / DP4: null key, so only tz_system_mode_ac writes them.
        { 1, nullptr, ::zhc::TuyaDpType::Bool, 1, nullptr, 0, 0, 0.0f, &expand_ac_power, nullptr },
        ::zhc::tuya::dp::numeric(2, "current_heating_setpoint_ac", 10),
        ::zhc::tuya::dp::numeric(3, "local_temperature_ac", 10),
        ::zhc::tuya::dp::numeric(3, "local_temperature_floor", 10),
        { 4, nullptr, ::zhc::TuyaDpType::Enum, 1, nullptr, 0, 0, 0.0f, &expand_ac_mode, nullptr },
        ::zhc::tuya::dp::enum_lookup(5, "fan_mode_ac", kFanMode, 4),
        ::zhc::tuya::dp::binary(101, "master_power"),
        ::zhc::tuya::dp::binary(102, "frost_protection"),
        ::zhc::tuya::dp::enum_lookup(103, "backlight_state", kBacklight, 3),
        ::zhc::tuya::dp::enum_lookup(104, "backlight_timeout", kTimeout, 7),
        ::zhc::tuya::dp::binary(105, "state_fresh_air"),
        ::zhc::tuya::dp::enum_lookup(106, "fresh_air_speed", kSpeed, 3),
        ::zhc::tuya::dp::enum_lookup(107, "display_page", kPage, 3),
        { 108, "system_mode_floor", ::zhc::TuyaDpType::Bool, 1, kFloorMode, 2, ::zhc::tuya::kTuyaDpFlagBoolEnum },
        ::zhc::tuya::dp::numeric(109, "current_heating_setpoint_floor", 10),
        ::zhc::tuya::dp::enum_lookup(111, "system_config", kSystemCfg, 7),
        // lookup({screen_wake: 1}) with a plain number: a value DP or an enum DP (R10 W2).
        { 210, "action", ::zhc::TuyaDpType::Numeric, 1, kAction, 1, ::zhc::tuya::kTuyaDpFlagNumericLookup },
        { 210, "action", ::zhc::TuyaDpType::Enum, 1, kAction, 1 },
    };
    static constexpr ::zhc::tuya::TuyaDatapointMap dp_map{ e, sizeof(e) / sizeof(e[0]) };
};

constexpr TzConverter kTzSystemModeAc{
    .key = "system_mode_ac", .cluster = "manuSpecificTuya", .cluster_id = 0xEF00,
    .command_id = 0x00, .fn = &tz_system_mode_ac, .user_config = nullptr };
const FzConverter* const kFz[] = {
    &::zhc::tuya::kFzTuyaMcuSyncTime, &::zhc::tuya::factory::detail::BoundFz<cfg>::converter };
const TzConverter* const kTz[] = { &kTzSystemModeAc, &::zhc::tuya::factory::detail::BoundTz<cfg>::converter };

constexpr const char* kAcModeOpts[]   = { "off", "auto", "cool", "heat", "dry", "fan_only" };
constexpr const char* kFanOpts[]      = { "low", "medium", "high", "auto" };
constexpr const char* kFloorOpts[]    = { "off", "heat" };
constexpr const char* kSpeedOpts[]    = { "low", "medium", "high" };
constexpr const char* kPageOpts[]     = { "ac", "fresh_air", "floor" };
constexpr const char* kActionOpts[]   = { "screen_wake" };
constexpr const char* kBacklightOpts[] = { "full", "low", "off" };
constexpr const char* kTimeoutOpts[]  = { "always_on", "10s", "30s", "1min", "5min", "10min", "30min" };
constexpr const char* kSystemOpts[]   = { "AC", "HE", "AH", "NF", "AN", "NH", "AL" };
constexpr Expose kExposes[] = {
    {"system_mode_ac", ExposeType::Enum, Access::StateSet, nullptr, "AC mode (off = AC powered off)", kAcModeOpts, 6},
    {"current_heating_setpoint_ac", ExposeType::Numeric, Access::StateSet, "°C", nullptr, nullptr, 0,
     ExposeCategory::State, 16, 32, 0},
    {"local_temperature_ac", ExposeType::Numeric, Access::State, "°C", nullptr, nullptr, 0},
    {"fan_mode_ac", ExposeType::Enum, Access::StateSet, nullptr, nullptr, kFanOpts, 4},
    {"system_mode_floor", ExposeType::Enum, Access::StateSet, nullptr, nullptr, kFloorOpts, 2},
    {"current_heating_setpoint_floor", ExposeType::Numeric, Access::StateSet, "°C", nullptr, nullptr, 0,
     ExposeCategory::State, 16, 32, 0},
    {"local_temperature_floor", ExposeType::Numeric, Access::State, "°C", nullptr, nullptr, 0},
    {"state_fresh_air", ExposeType::Binary, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"fresh_air_speed", ExposeType::Enum, Access::StateSet, nullptr, "Fresh air fan speed", kSpeedOpts, 3},
    {"master_power", ExposeType::Binary, Access::StateSet, nullptr, "Master power for all HVAC systems", nullptr, 0},
    {"frost_protection", ExposeType::Binary, Access::StateSet, nullptr, "Low temperature frost protection", nullptr, 0},
    {"display_page", ExposeType::Enum, Access::StateSet, nullptr, "Active page on the screen", kPageOpts, 3},
    {"action", ExposeType::Enum, Access::State, nullptr, nullptr, kActionOpts, 1},
    {"backlight_state", ExposeType::Enum, Access::StateSet, nullptr, "Idle backlight brightness", kBacklightOpts, 3,
     ExposeCategory::Config},
    {"backlight_timeout", ExposeType::Enum, Access::StateSet, nullptr, "Backlight idle timeout", kTimeoutOpts, 7,
     ExposeCategory::Config},
    {"system_config", ExposeType::Enum, Access::StateSet, nullptr, "Enabled HVAC system combination", kSystemOpts, 7,
     ExposeCategory::Config},
};
constexpr const char* kModels[] = { "TS0601" };
constexpr const char* kManus[]  = { "_TZE200_urvgsb2x" };
}  // namespace

extern const PreparedDefinition kDef_EPT_A30Z_GY_PL{
    .zigbee_models=kModels, .zigbee_models_count=sizeof(kModels)/sizeof(kModels[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kManus, .manufacturer_names_count=sizeof(kManus)/sizeof(kManus[0]),
    .model="EPT-A30Z/GY-PL", .vendor="HomyCloud",
    .meta=nullptr, .exposes=kExposes, .exposes_count=sizeof(kExposes)/sizeof(kExposes[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=::zhc::tuya::extend::tuya_base_configure(), .on_event=nullptr,
    .config_steps=::zhc::tuya::kConfigStepsTuyaMagicPacket,
    .config_steps_count=::zhc::tuya::kConfigStepsTuyaMagicPacketCount,
    .tuya_time_start=1,
};

}  // namespace zhc::devices::homycloud
