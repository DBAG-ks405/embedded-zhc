// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: Sygonix SY-6872860, battery tubular motor, TS0601 _TZE284_hva0ao7p
// (z2m v26.139.0).
// tuyaBase({dp}); configure = magic packet.
//   DP1  read: motor_state {opening 0, stopped 1, closing 2};
//        write: state via coverAction {OPEN 0, STOP 1, CLOSE 2, CONTINUE 3}
//   DP2  write only: position (raw 0..100), goto_favorite
//   DP3  report: position, and state (CLOSE at 0, else OPEN)
//   DP5  motor_direction {normal 0, reversed 1}, DP10 travel_time (ms),
//   DP13 battery, DP16 cover_limit {up 0, down 1}, DP19 favorite_position
// goto_favorite "recall" writes the favorite the motor last reported on DP19
// to DP2 (1..100; refused until one is reported or when it is 0 = unset). It
// is kept in DeviceRuntimeState::scratch[0] (rule 6: a hub restart forgets it
// until the next report) and dropped on a favorite_position / cover_limit /
// motor_direction write, as upstream (the motor resets its limits).
// Not ported: the invert_cover option (no per-device options) and the
// dataQuery on configure / start / announce (DP-query gap).
// z2m-source: sygonix.ts #SY-6872860.
#include <cstring>
#include "definitions/tuya/_shared.hpp"
#include "definitions/tuya/dp.hpp"
#include "definitions/tuya/extend.hpp"
#include "definitions/tuya/factories.hpp"
#include "zhc/runtime/dispatch.hpp"
#include "zhc/runtime/store.hpp"

namespace zhc::devices::sygonix {
namespace {
using ::zhc::tuya::TuyaDpMapEntry;
using ::zhc::tuya::TuyaEnumEntry;
using Payload = FixedPayload<ZHC_FIXED_PAYLOAD_CAP>;

constexpr std::size_t kFavSlot = 0;   // favorite + 1; 0 = not reported since boot

bool int_of(const Value& raw, std::int64_t& v) {
    if (raw.type == ValueType::Int)  { v = raw.i; return true; }
    if (raw.type == ValueType::Uint) { v = static_cast<std::int64_t>(raw.u); return true; }
    return false;
}

// DP3: position, and state from it.
bool expand_position(const TuyaDpMapEntry& e, const Value& raw, RuntimeContext&, Payload& out) {
    std::int64_t p = 0;
    if (!int_of(raw, p)) return false;
    Value pos{}; pos.type = ValueType::Int; pos.i = p;
    out.put(e.out_key, pos);
    Value st{}; st.type = ValueType::StringRef; st.str = p == 0 ? "CLOSE" : "OPEN";
    out.put("state", st);
    return true;
}

// DP19: publish, and keep it for goto_favorite.
bool expand_favorite(const TuyaDpMapEntry& e, const Value& raw, RuntimeContext& ctx, Payload& out) {
    std::int64_t f = 0;
    if (!int_of(raw, f)) return false;
    if (auto* st = ctx.device_state())
        st->scratch[kFavSlot] = (f >= 0 && f <= 100) ? static_cast<std::uint8_t>(f + 1) : 0;
    Value v{}; v.type = ValueType::Int; v.i = f;
    out.put(e.out_key, v);
    return true;
}

constexpr TuyaEnumEntry kMotorState[] = { {0, "opening"}, {1, "stopped"}, {2, "closing"} };
constexpr TuyaEnumEntry kCoverAction[] = { {0, "OPEN"}, {1, "STOP"}, {2, "CLOSE"}, {3, "CONTINUE"} };
constexpr TuyaEnumEntry kDirection[] = { {0, "normal"}, {1, "reversed"} };
constexpr TuyaEnumEntry kLimit[] = { {0, "up"}, {1, "down"} };

struct cfg {
    static constexpr TuyaDpMapEntry e[] = {
        ::zhc::tuya::dp::enum_lookup(1, "motor_state", kMotorState, 3),
        // Write-only rows: the ignore expander claims their reports and publishes nothing.
        { 1, "state", ::zhc::TuyaDpType::Enum, 1, kCoverAction, 4, 0, 0.0f, &::zhc::tuya::tuya_dp_expand_ignore, nullptr },
        { 2, "position", ::zhc::TuyaDpType::Numeric, 1, nullptr, 0, 0, 0.0f, &::zhc::tuya::tuya_dp_expand_ignore, nullptr },
        { 3, "position", ::zhc::TuyaDpType::Numeric, 1, nullptr, 0, 0, 0.0f, &expand_position, nullptr },
        ::zhc::tuya::dp::enum_lookup(5, "motor_direction", kDirection, 2),
        ::zhc::tuya::dp::numeric(10, "travel_time", 1),
        ::zhc::tuya::dp::numeric(13, "battery", 1),
        ::zhc::tuya::dp::enum_lookup(16, "cover_limit", kLimit, 2),
        { 19, "favorite_position", ::zhc::TuyaDpType::Numeric, 1, nullptr, 0, 0, 0.0f, &expand_favorite, nullptr },
    };
    static constexpr ::zhc::tuya::TuyaDatapointMap dp_map{ e, sizeof(e) / sizeof(e[0]) };
};

bool tz_sygonix(std::string_view key, const Value& in, const TzConverter& self, const PreparedDefinition& def,
                RuntimeContext& ctx, std::span<std::uint8_t> out, std::size_t& out_size) {
    out_size = 0;
    auto* st = ctx.device_state();
    if (key == "goto_favorite") {
        if (in.type != ValueType::StringRef || !in.str || std::strcmp(in.str, "recall") != 0) return false;
        const int fav = st ? st->scratch[kFavSlot] - 1 : -1;
        if (fav < 1) return false;   // not reported since boot, or 0 = unset
        Value v{}; v.type = ValueType::Int; v.i = fav;
        return ::zhc::tuya::tz_tuya_datapoints("position", v, self, def, ctx, out, out_size);
    }
    if (st && (key == "favorite_position" || key == "cover_limit" || key == "motor_direction"))
        st->scratch[kFavSlot] = 0;
    return ::zhc::tuya::tz_tuya_datapoints(key, in, self, def, ctx, out, out_size);
}

constexpr TzConverter kTzDp{
    .key = nullptr, .cluster = "manuSpecificTuya", .cluster_id = 0xEF00,
    .command_id = 0x00, .fn = &tz_sygonix, .user_config = &cfg::dp_map };
const FzConverter* const kFz[] = {
    &::zhc::tuya::kFzTuyaMcuSyncTime, &::zhc::tuya::factory::detail::BoundFz<cfg>::converter };
const TzConverter* const kTz[] = { &kTzDp };

constexpr const char* kStateOpts[]  = { "OPEN", "CLOSE", "STOP" };
constexpr const char* kMotorOpts[]  = { "opening", "closing", "stopped" };
constexpr const char* kDirOpts[]    = { "normal", "reversed" };
constexpr const char* kLimitOpts[]  = { "up", "down" };
constexpr const char* kRecallOpts[] = { "recall" };
constexpr Expose kExposes[] = {
    {"state", ExposeType::Enum, Access::StateSet, nullptr, nullptr, kStateOpts, 3},
    {"position", ExposeType::Numeric, Access::StateSet, "%", nullptr, nullptr, 0, ExposeCategory::State, 0, 100, 1},
    {"battery", ExposeType::Numeric, Access::State, "%", nullptr, nullptr, 0, ExposeCategory::Diagnostic, 0, 100, 0},
    {"motor_state", ExposeType::Enum, Access::State, nullptr, "Current motor movement status", kMotorOpts, 3,
     ExposeCategory::Diagnostic},
    {"motor_direction", ExposeType::Enum, Access::StateSet, nullptr,
     "Motor rotation direction. Changing direction clears the limit positions and preferred position", kDirOpts, 2,
     ExposeCategory::Config},
    {"cover_limit", ExposeType::Enum, Access::Set, nullptr,
     "Move to the desired position, stop, then save it as the upper or lower limit", kLimitOpts, 2,
     ExposeCategory::Config},
    {"favorite_position", ExposeType::Numeric, Access::StateSet, "%",
     "Preferred position in the motor's native scale; 0 means unset", nullptr, 0, ExposeCategory::Config, 0, 100, 1},
    {"goto_favorite", ExposeType::Enum, Access::Set, nullptr, "Move to the preferred position reported by the motor",
     kRecallOpts, 1},
    {"travel_time", ExposeType::Numeric, Access::State, "ms", "Calibrated travel time", nullptr, 0,
     ExposeCategory::Diagnostic},
};
constexpr const char* kModels[] = { "TS0601" };
constexpr const char* kManus[]  = { "_TZE284_hva0ao7p" };
}  // namespace

extern const PreparedDefinition kDef_SY_6872860{
    .zigbee_models=kModels, .zigbee_models_count=sizeof(kModels)/sizeof(kModels[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kManus, .manufacturer_names_count=sizeof(kManus)/sizeof(kManus[0]),
    .model="SY-6872860", .vendor="Sygonix",
    .meta=nullptr, .exposes=kExposes, .exposes_count=sizeof(kExposes)/sizeof(kExposes[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=::zhc::tuya::extend::tuya_base_configure(), .on_event=nullptr,
    .config_steps=::zhc::tuya::kConfigStepsTuyaMagicPacket,
    .config_steps_count=::zhc::tuya::kConfigStepsTuyaMagicPacketCount,
};

}  // namespace zhc::devices::sygonix
