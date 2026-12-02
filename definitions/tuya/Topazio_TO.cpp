// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: Nova Digital "Topazio" wall units (z2m v26.92.0 parity)
//   TO-DM-W/B   _TZE284_5yah8qx4  dimmer                     (added v26.83.0)
//   TO-WK-1W/B  _TZE284_3xnyj4ga  1 gang switch + socket     (added v26.82.0)
//   TO-WK-2W/B  _TZE284_exfilann  2 gang switch + socket     (added v26.89.0)
//   SWDZ-1-B    _TZE28C1000000_1co7rppm  touch dimmer         (added v26.139.0)
// z2m-source: tuya.ts #TO-DM-W/B / #TO-WK-1W/B / #TO-WK-2W/B / #SWDZ-1-B
//
// Divisors resolved from the device-local `convLocal.novaDigital*` converters
// in tuya.ts, not guessed:
//   novaDigitalToDmBrightnessPercent   round(clamp(wire || 10, 10, 1000) / 10)
//                                      <-> round(clamp(value || 1, 1, 100) * 10)
//   energy   divideBy1000   current divideBy1000
//   power    divideBy10     voltage divideBy10
//   countdown = valueConverterBasic.raw()                      => divisor 1
//
// DP2 `brightness` (TO-DM-W/B, SWDZ-1-B): convLocal.novaDigitalToDmBrightness
// is an AFFINE map, round((clamp(wire,10,1000)-10)*254/990) with the inverse
// round(10+clamp(v,0,254)*990/254) — a def-local expander and a "brightness"
// tz (z2m v26.139.0, wave 5). The DP2 row has no key, so the generic DP tz
// never writes brightness unscaled. DP3 / DP5 `brightness_min` / `_max` work the
// same way: key-less rows with an expander, and their own clamping tz.
// SWDZ-1-B = the TO-DM-W/B datapoints without DP21 indicator / DP26 backlight,
// tuyaBase({dp, timeStart 1970}), configure = magic packet. Upstream's
// stateOnAndBrightnessPresent skip on DP1 has no counterpart here: the hub
// encodes one key per frame, so state ON + brightness is two writes.
// DEFERRED datapoints (deliberate, not overlooked):
//   * TO-WK DP19 `inching_l1` / `inching_l2` — convLocal.novaDigitalToWkInching
//     decodes a packed 3-byte buffer (u8 enabled + u16BE seconds) into a single
//     value. Not a scalar DP; needs a struct-DP decoder.
// Everything else on all three devices is covered, including full metering.
#include "definitions/tuya/_shared.hpp"
#include "definitions/tuya/dp.hpp"
#include "definitions/tuya/extend.hpp"
#include "definitions/tuya/factories.hpp"
#include <algorithm>
#include <cmath>
namespace zhc::devices::tuya {
namespace {
using ::zhc::tuya::TuyaDpMapEntry;

// DP2 report -> brightness 0..254 (upstream: Number(value) || 10, clamped).
bool expand_dm_brightness(const TuyaDpMapEntry&, const Value& raw, RuntimeContext&,
                          FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    std::int64_t w = 0;
    if      (raw.type == ValueType::Int)  w = raw.i;
    else if (raw.type == ValueType::Uint) w = static_cast<std::int64_t>(raw.u);
    else return false;
    if (w == 0) w = 10;
    w = std::clamp<std::int64_t>(w, 10, 1000);
    Value v{}; v.type = ValueType::Int; v.i = std::llround(static_cast<double>(w - 10) * 254.0 / 990.0);
    out.put("brightness", v);
    return true;
}
// brightness 0..254 -> DP2 value 10..1000, framed by a one-row map.
constexpr TuyaDpMapEntry kDmBrightnessEntry[] = {
    { 2, "brightness", ::zhc::TuyaDpType::Numeric, 1, nullptr, 0 },
};
constexpr ::zhc::tuya::TuyaDatapointMap kDmBrightnessMap{ kDmBrightnessEntry, 1 };
bool tz_dm_brightness(std::string_view key, const Value& in, const TzConverter& self, const PreparedDefinition& def,
                      RuntimeContext& ctx, std::span<std::uint8_t> out, std::size_t& out_size) {
    double v = 0;
    if      (in.type == ValueType::Int)   v = static_cast<double>(in.i);
    else if (in.type == ValueType::Uint)  v = static_cast<double>(in.u);
    else if (in.type == ValueType::Float) v = in.f;
    else return false;
    if (!(v >= 0)) v = 0;   // NaN too
    v = std::min(v, 254.0);
    Value w{}; w.type = ValueType::Int; w.i = std::llround(10.0 + v * 990.0 / 254.0);
    return ::zhc::tuya::tz_tuya_datapoints(key, w, self, def, ctx, out, out_size);
}
constexpr TzConverter kTzDmBrightness{
    .key = "brightness", .cluster = "manuSpecificTuya", .cluster_id = 0xEF00,
    .command_id = 0x00, .fn = &tz_dm_brightness, .user_config = &kDmBrightnessMap };

// DP3 / DP5 report -> the key in expand_cfg, 1..100 % (upstream: Number(value) || 10, clamped, /10 rounded).
bool expand_dm_brightness_pct(const TuyaDpMapEntry& e, const Value& raw, RuntimeContext&,
                              FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    std::int64_t w = 0;
    if      (raw.type == ValueType::Int)  w = raw.i;
    else if (raw.type == ValueType::Uint) w = static_cast<std::int64_t>(raw.u);
    else return false;
    if (w == 0) w = 10;
    w = std::clamp<std::int64_t>(w, 10, 1000);
    Value v{}; v.type = ValueType::Int; v.i = std::llround(static_cast<double>(w) / 10.0);
    out.put(static_cast<const char*>(e.expand_cfg), v);
    return true;
}
// brightness_min / brightness_max 1..100 % -> DP3 / DP5 value*10 (upstream: Number(value) || 1, clamped).
constexpr TuyaDpMapEntry kDmBrightnessPctEntry[] = {
    { 3, "brightness_min", ::zhc::TuyaDpType::Numeric, 1, nullptr, 0 },
    { 5, "brightness_max", ::zhc::TuyaDpType::Numeric, 1, nullptr, 0 },
};
constexpr ::zhc::tuya::TuyaDatapointMap kDmBrightnessPctMap{
    kDmBrightnessPctEntry, sizeof(kDmBrightnessPctEntry) / sizeof(kDmBrightnessPctEntry[0]) };
bool tz_dm_brightness_pct(std::string_view key, const Value& in, const TzConverter& self, const PreparedDefinition& def,
                          RuntimeContext& ctx, std::span<std::uint8_t> out, std::size_t& out_size) {
    double v = 0;
    if      (in.type == ValueType::Int)   v = static_cast<double>(in.i);
    else if (in.type == ValueType::Uint)  v = static_cast<double>(in.u);
    else if (in.type == ValueType::Float) v = in.f;
    else return false;
    if (!(v >= 1)) v = 1;   // 0 and NaN too
    Value w{}; w.type = ValueType::Int; w.i = std::llround(std::min(v, 100.0) * 10.0);
    return ::zhc::tuya::tz_tuya_datapoints(key, w, self, def, ctx, out, out_size);
}
constexpr TzConverter kTzDmBrightnessMin{
    .key = "brightness_min", .cluster = "manuSpecificTuya", .cluster_id = 0xEF00,
    .command_id = 0x00, .fn = &tz_dm_brightness_pct, .user_config = &kDmBrightnessPctMap };
constexpr TzConverter kTzDmBrightnessMax{
    .key = "brightness_max", .cluster = "manuSpecificTuya", .cluster_id = 0xEF00,
    .command_id = 0x00, .fn = &tz_dm_brightness_pct, .user_config = &kDmBrightnessPctMap };

constexpr ::zhc::tuya::TuyaEnumEntry kOnOff[]          = { {0, "OFF"}, {1, "ON"} };
constexpr ::zhc::tuya::TuyaEnumEntry kLightType[]      = { {0, "led"}, {1, "incandescent"}, {2, "halogen"} };
constexpr ::zhc::tuya::TuyaEnumEntry kPowerOnBehav[]   = { {0, "off"}, {1, "on"}, {2, "previous"} };
constexpr ::zhc::tuya::TuyaEnumEntry kIndicatorDm[]    = { {0, "none"}, {1, "relay"}, {2, "pos"} };
constexpr ::zhc::tuya::TuyaEnumEntry kIndicatorWk[]    = { {0, "none"}, {1, "relay"}, {2, "pos"} };
constexpr ::zhc::tuya::TuyaEnumEntry kVibration[]      = { {0, "off"}, {1, "low"}, {2, "medium"}, {3, "high"} };

// ---- TO-DM-W/B dimmer ---------------------------------------------------
struct cfg_dm {
    static constexpr ::zhc::tuya::TuyaDpMapEntry e[] = {
        ::zhc::tuya::dp::binary(1, "state"),
        { 2, nullptr, ::zhc::TuyaDpType::Numeric, 1, nullptr, 0, 0, 0.0f, &expand_dm_brightness, nullptr },
        { 3, nullptr, ::zhc::TuyaDpType::Numeric, 1, nullptr, 0, 0, 0.0f, &expand_dm_brightness_pct, "brightness_min" },
        ::zhc::tuya::dp::enum_lookup(4, "light_type", kLightType, 3),
        { 5, nullptr, ::zhc::TuyaDpType::Numeric, 1, nullptr, 0, 0, 0.0f, &expand_dm_brightness_pct, "brightness_max" },
        ::zhc::tuya::dp::numeric(6, "countdown", 1),
        ::zhc::tuya::dp::enum_lookup(14, "power_on_behavior", kPowerOnBehav, 3),
        ::zhc::tuya::dp::enum_lookup(21, "indicator_mode", kIndicatorDm, 3),
        ::zhc::tuya::dp::binary(26, "backlight_switch"),
    };
    static constexpr ::zhc::tuya::TuyaDatapointMap dp_map{ e, sizeof(e) / sizeof(e[0]) };
};
const FzConverter* const kFzDm[] = {
    &::zhc::tuya::kFzTuyaMcuSyncTime, &::zhc::tuya::factory::detail::BoundFz<cfg_dm>::converter };
const TzConverter* const kTzDm[] = { &kTzDmBrightness, &kTzDmBrightnessMin, &kTzDmBrightnessMax,
                                     &::zhc::tuya::factory::detail::BoundTz<cfg_dm>::converter };

// ---- SWDZ-1-B touch dimmer: TO-DM-W/B without DP21 / DP26 ----------------
struct cfg_swdz {
    static constexpr ::zhc::tuya::TuyaDpMapEntry e[] = {
        ::zhc::tuya::dp::binary(1, "state"),
        { 2, nullptr, ::zhc::TuyaDpType::Numeric, 1, nullptr, 0, 0, 0.0f, &expand_dm_brightness, nullptr },
        { 3, nullptr, ::zhc::TuyaDpType::Numeric, 1, nullptr, 0, 0, 0.0f, &expand_dm_brightness_pct, "brightness_min" },
        ::zhc::tuya::dp::enum_lookup(4, "light_type", kLightType, 3),
        { 5, nullptr, ::zhc::TuyaDpType::Numeric, 1, nullptr, 0, 0, 0.0f, &expand_dm_brightness_pct, "brightness_max" },
        ::zhc::tuya::dp::numeric(6, "countdown", 1),
        ::zhc::tuya::dp::enum_lookup(14, "power_on_behavior", kPowerOnBehav, 3),
    };
    static constexpr ::zhc::tuya::TuyaDatapointMap dp_map{ e, sizeof(e) / sizeof(e[0]) };
};
const FzConverter* const kFzSwdz[] = {
    &::zhc::tuya::kFzTuyaMcuSyncTime, &::zhc::tuya::factory::detail::BoundFz<cfg_swdz>::converter };
const TzConverter* const kTzSwdz[] = { &kTzDmBrightness, &kTzDmBrightnessMin, &kTzDmBrightnessMax,
                                       &::zhc::tuya::factory::detail::BoundTz<cfg_swdz>::converter };

// ---- TO-WK-1W/B  (2 controllable outputs: gang + socket) ----------------
struct cfg_wk1 {
    static constexpr ::zhc::tuya::TuyaDpMapEntry e[] = {
        ::zhc::tuya::dp::enum_lookup(1, "state_l1", kOnOff, 2),
        ::zhc::tuya::dp::enum_lookup(2, "state_l2", kOnOff, 2),
        ::zhc::tuya::dp::numeric(7, "countdown_l1", 1),
        ::zhc::tuya::dp::numeric(8, "countdown_l2", 1),
        ::zhc::tuya::dp::enum_lookup(14, "power_on_behavior", kPowerOnBehav, 3),
        ::zhc::tuya::dp::enum_lookup(15, "indicator_mode", kIndicatorWk, 3),
        ::zhc::tuya::dp::binary(16, "backlight_switch"),
        // DP19 inching_l1 DEFERRED — packed buffer, see file header.
        ::zhc::tuya::dp::numeric(20, "energy", 1000),
        ::zhc::tuya::dp::numeric(21, "current", 1000),
        ::zhc::tuya::dp::numeric(22, "power", 10),
        ::zhc::tuya::dp::numeric(23, "voltage", 10),
        ::zhc::tuya::dp::binary(101, "induction"),
        ::zhc::tuya::dp::enum_lookup(102, "vibration", kVibration, 4),
    };
    static constexpr ::zhc::tuya::TuyaDatapointMap dp_map{ e, sizeof(e) / sizeof(e[0]) };
};
using FXWK1 = ::zhc::tuya::factory::TuyaRw<cfg_wk1>;

// ---- TO-WK-2W/B  (3 controllable outputs) -------------------------------
struct cfg_wk2 {
    static constexpr ::zhc::tuya::TuyaDpMapEntry e[] = {
        ::zhc::tuya::dp::enum_lookup(1, "state_l1", kOnOff, 2),
        ::zhc::tuya::dp::enum_lookup(2, "state_l2", kOnOff, 2),
        ::zhc::tuya::dp::enum_lookup(3, "state_l3", kOnOff, 2),
        ::zhc::tuya::dp::numeric(7, "countdown_l1", 1),
        ::zhc::tuya::dp::numeric(8, "countdown_l2", 1),
        ::zhc::tuya::dp::numeric(9, "countdown_l3", 1),
        ::zhc::tuya::dp::enum_lookup(14, "power_on_behavior", kPowerOnBehav, 3),
        ::zhc::tuya::dp::enum_lookup(15, "indicator_mode", kIndicatorWk, 3),
        ::zhc::tuya::dp::binary(16, "backlight_switch"),
        // DP19 inching_l1 + inching_l2 DEFERRED — packed buffer, see header.
        ::zhc::tuya::dp::numeric(20, "energy", 1000),
        ::zhc::tuya::dp::numeric(21, "current", 1000),
        ::zhc::tuya::dp::numeric(22, "power", 10),
        ::zhc::tuya::dp::numeric(23, "voltage", 10),
        ::zhc::tuya::dp::binary(101, "induction"),
        ::zhc::tuya::dp::enum_lookup(102, "vibration", kVibration, 4),
    };
    static constexpr ::zhc::tuya::TuyaDatapointMap dp_map{ e, sizeof(e) / sizeof(e[0]) };
};
using FXWK2 = ::zhc::tuya::factory::TuyaRw<cfg_wk2>;

constexpr const char* kOnOffOpts[]        = { "OFF", "ON" };
constexpr const char* kLightTypeOpts[]    = { "led", "incandescent", "halogen" };
constexpr const char* kPowerOnBehavOpts[] = { "off", "on", "previous" };
constexpr const char* kIndicatorOpts[]    = { "none", "relay", "pos" };
constexpr const char* kVibrationOpts[]    = { "off", "low", "medium", "high" };

constexpr Expose kExpDm[] = {
    { "state",             ExposeType::Binary,  ::zhc::Access::StateSet, nullptr, "Light state",             nullptr,            0 },
    { "brightness",        ExposeType::Numeric, ::zhc::Access::StateSet, nullptr, "Brightness of this light", nullptr,           0,
      ExposeCategory::State, 0, 254, 0 },
    { "brightness_min",    ExposeType::Numeric, ::zhc::Access::StateSet, "%",     "Minimum brightness",      nullptr,            0 },
    { "brightness_max",    ExposeType::Numeric, ::zhc::Access::StateSet, "%",     "Maximum brightness",      nullptr,            0 },
    { "light_type",        ExposeType::Enum,    ::zhc::Access::StateSet, nullptr, "Lamp type",               kLightTypeOpts,     3 },
    { "countdown",         ExposeType::Numeric, ::zhc::Access::StateSet, "s",     "Countdown",               nullptr,            0 },
    { "power_on_behavior", ExposeType::Enum,    ::zhc::Access::StateSet, nullptr, "Power-on behaviour",      kPowerOnBehavOpts,  3 },
    { "indicator_mode",    ExposeType::Enum,    ::zhc::Access::StateSet, nullptr, "Indicator light mode",    kIndicatorOpts,     3 },
    { "backlight_switch",  ExposeType::Binary,  ::zhc::Access::StateSet, nullptr, "Backlight",               nullptr,            0 },
};
constexpr Expose kExpSwdz[] = {
    { "state",             ExposeType::Binary,  ::zhc::Access::StateSet, nullptr, "Light state",             nullptr,            0 },
    { "brightness",        ExposeType::Numeric, ::zhc::Access::StateSet, nullptr, "Brightness of this light", nullptr,           0,
      ExposeCategory::State, 0, 254, 0 },
    { "brightness_min",    ExposeType::Numeric, ::zhc::Access::StateSet, "%",     "Minimum brightness limit", nullptr,           0,
      ExposeCategory::State, 1, 100, 1 },
    { "brightness_max",    ExposeType::Numeric, ::zhc::Access::StateSet, "%",     "Maximum brightness limit", nullptr,           0,
      ExposeCategory::State, 1, 100, 1 },
    { "light_type",        ExposeType::Enum,    ::zhc::Access::StateSet, nullptr, "Type of connected light load", kLightTypeOpts, 3 },
    { "power_on_behavior", ExposeType::Enum,    ::zhc::Access::StateSet, nullptr,
      "Controls the behavior when the device is powered on after power loss", kPowerOnBehavOpts, 3 },
    { "countdown",         ExposeType::Numeric, ::zhc::Access::StateSet, "s",     "Countdown timer",         nullptr,            0,
      ExposeCategory::State, 0, 86400, 1 },
};

#define ZHC_TO_WK_METERING_EXPOSES                                                                                     \
    { "energy",            ExposeType::Numeric, ::zhc::Access::State,    "kWh",   "Cumulative energy",       nullptr,           0 },  \
    { "power",             ExposeType::Numeric, ::zhc::Access::State,    "W",     "Active power",            nullptr,           0 },  \
    { "current",           ExposeType::Numeric, ::zhc::Access::State,    "A",     "Current",                 nullptr,           0 },  \
    { "voltage",           ExposeType::Numeric, ::zhc::Access::State,    "V",     "Voltage",                 nullptr,           0 },  \
    { "power_on_behavior", ExposeType::Enum,    ::zhc::Access::StateSet, nullptr, "Power-on behaviour",      kPowerOnBehavOpts, 3 },  \
    { "indicator_mode",    ExposeType::Enum,    ::zhc::Access::StateSet, nullptr, "Indicator light mode",    kIndicatorOpts,    3 },  \
    { "backlight_switch",  ExposeType::Binary,  ::zhc::Access::StateSet, nullptr, "Backlight",               nullptr,           0 },  \
    { "induction",         ExposeType::Binary,  ::zhc::Access::StateSet, nullptr, "Presence induction",      nullptr,           0 },  \
    { "vibration",         ExposeType::Enum,    ::zhc::Access::StateSet, nullptr, "Vibration sensitivity",   kVibrationOpts,    4 }

constexpr Expose kExpWk1[] = {
    { "state_l1",     ExposeType::Enum,    ::zhc::Access::StateSet, nullptr, "Output 1 state",     kOnOffOpts, 2 },
    { "state_l2",     ExposeType::Enum,    ::zhc::Access::StateSet, nullptr, "Output 2 state",     kOnOffOpts, 2 },
    { "countdown_l1", ExposeType::Numeric, ::zhc::Access::StateSet, "s",     "Output 1 countdown", nullptr,    0 },
    { "countdown_l2", ExposeType::Numeric, ::zhc::Access::StateSet, "s",     "Output 2 countdown", nullptr,    0 },
    ZHC_TO_WK_METERING_EXPOSES,
};
constexpr Expose kExpWk2[] = {
    { "state_l1",     ExposeType::Enum,    ::zhc::Access::StateSet, nullptr, "Output 1 state",     kOnOffOpts, 2 },
    { "state_l2",     ExposeType::Enum,    ::zhc::Access::StateSet, nullptr, "Output 2 state",     kOnOffOpts, 2 },
    { "state_l3",     ExposeType::Enum,    ::zhc::Access::StateSet, nullptr, "Output 3 state",     kOnOffOpts, 2 },
    { "countdown_l1", ExposeType::Numeric, ::zhc::Access::StateSet, "s",     "Output 1 countdown", nullptr,    0 },
    { "countdown_l2", ExposeType::Numeric, ::zhc::Access::StateSet, "s",     "Output 2 countdown", nullptr,    0 },
    { "countdown_l3", ExposeType::Numeric, ::zhc::Access::StateSet, "s",     "Output 3 countdown", nullptr,    0 },
    ZHC_TO_WK_METERING_EXPOSES,
};

#undef ZHC_TO_WK_METERING_EXPOSES

constexpr const char* kM[]    = { "TS0601" };
constexpr const char* kNDm[]  = { "_TZE284_5yah8qx4" };
constexpr const char* kNWk1[] = { "_TZE284_3xnyj4ga" };
constexpr const char* kNWk2[] = { "_TZE284_exfilann" };
constexpr const char* kNSwdz[] = { "_TZE28C1000000_1co7rppm" };
}  // namespace

extern const PreparedDefinition kDef_TO_DM_W_B{
    .zigbee_models=kM,.zigbee_models_count=1,
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kNDm,.manufacturer_names_count=1,
    .model="TO-DM-W/B",.vendor="Nova Digital",
    .meta=nullptr,
    .exposes=kExpDm,.exposes_count=sizeof(kExpDm)/sizeof(kExpDm[0]),
    .white_labels=nullptr,.white_labels_count=0,
    .from_zigbee=kFzDm,.from_zigbee_count=sizeof(kFzDm)/sizeof(kFzDm[0]),
    .to_zigbee=kTzDm,.to_zigbee_count=sizeof(kTzDm)/sizeof(kTzDm[0]),
    .configure=::zhc::tuya::extend::tuya_base_configure(),.on_event=nullptr };

extern const PreparedDefinition kDef_SWDZ_1_B{
    .zigbee_models=kM,.zigbee_models_count=1,
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kNSwdz,.manufacturer_names_count=1,
    .model="SWDZ-1-B",.vendor="Nova Digital",
    .meta=nullptr,
    .exposes=kExpSwdz,.exposes_count=sizeof(kExpSwdz)/sizeof(kExpSwdz[0]),
    .white_labels=nullptr,.white_labels_count=0,
    .from_zigbee=kFzSwdz,.from_zigbee_count=sizeof(kFzSwdz)/sizeof(kFzSwdz[0]),
    .to_zigbee=kTzSwdz,.to_zigbee_count=sizeof(kTzSwdz)/sizeof(kTzSwdz[0]),
    .configure=::zhc::tuya::extend::tuya_base_configure(),.on_event=nullptr,
    .config_steps=::zhc::tuya::kConfigStepsTuyaMagicPacket,
    .config_steps_count=::zhc::tuya::kConfigStepsTuyaMagicPacketCount,
    .tuya_time_start=1 };

extern const PreparedDefinition kDef_TO_WK_1W_B{
    .zigbee_models=kM,.zigbee_models_count=1,
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kNWk1,.manufacturer_names_count=1,
    .model="TO-WK-1W/B",.vendor="Nova Digital",
    .meta=nullptr,
    .exposes=kExpWk1,.exposes_count=sizeof(kExpWk1)/sizeof(kExpWk1[0]),
    .white_labels=nullptr,.white_labels_count=0,
    .from_zigbee=FXWK1::fz_list,.from_zigbee_count=FXWK1::fz_count,
    .to_zigbee=FXWK1::tz_list,.to_zigbee_count=FXWK1::tz_count,
    .configure=::zhc::tuya::extend::tuya_base_configure(),.on_event=nullptr };

extern const PreparedDefinition kDef_TO_WK_2W_B{
    .zigbee_models=kM,.zigbee_models_count=1,
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kNWk2,.manufacturer_names_count=1,
    .model="TO-WK-2W/B",.vendor="Nova Digital",
    .meta=nullptr,
    .exposes=kExpWk2,.exposes_count=sizeof(kExpWk2)/sizeof(kExpWk2[0]),
    .white_labels=nullptr,.white_labels_count=0,
    .from_zigbee=FXWK2::fz_list,.from_zigbee_count=FXWK2::fz_count,
    .to_zigbee=FXWK2::tz_list,.to_zigbee_count=FXWK2::tz_count,
    .configure=::zhc::tuya::extend::tuya_base_configure(),.on_event=nullptr };

}  // namespace zhc::devices::tuya
