// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Auto-generated from z2m devices/tuya.ts (fingerprint TS0301 / _TZE210_inpjmc0h).
// Hand-fixed (z2m v26.139.0, tuya.ts #TS0301_dual_rail): adds TS0301 `_TZE210_yqwse3h5`
// and YKV24SAED / Yooksmart (one model list and one manu list, so the cross pairs
// match too) with the Yooksmart YKV24SAED white label.
// Hand-fixed (z2m v26.139.0, tuya.ts #TS0301_dual_rail): the control and set-position
// DPs (109 / 101 bottom, 1 / 2 top) are write-only (tuya_dp_expand_ignore claims their
// echoes); only the current-position DPs 102 / 3 publish, position plus state_<rail>
// (CLOSE at 0), and only from a 4-byte value report of at most 100, the last one in
// the frame winning (dualRailPosition).
#include <cstring>
#include "definitions/tuya/_shared.hpp"
#include "definitions/tuya/extend.hpp"
namespace zhc::devices::tuya {
namespace {

struct DualRail { const char* position_key; const char* state_key; bool inverted; };
constexpr DualRail kRailBottom{ "position_bottom", "state_bottom", true };
constexpr DualRail kRailTop{ "position_top", "state_top", false };
void put_last(FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out, const char* key, const Value& v) {
    for (std::uint8_t i = 0; i < out.count; ++i)
        if (std::strcmp(out.items[i].key, key) == 0) { out.items[i].value = v; return; }
    out.put(key, v);
}
// DP102 / DP3: claimed always; published only for a value DP within 0..100.
bool expand_dual_rail(const ::zhc::tuya::TuyaDpMapEntry& e, const Value& raw, RuntimeContext&,
                      FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const auto* rail = static_cast<const DualRail*>(e.expand_cfg);
    if (!rail) return false;
    if (raw.type != ValueType::Int || raw.i < 0 || raw.i > 100) return true;
    Value pos{}; pos.type = ValueType::Int; pos.i = rail->inverted ? 100 - raw.i : raw.i;
    Value st{}; st.type = ValueType::StringRef; st.str = pos.i == 0 ? "CLOSE" : "OPEN";
    put_last(out, rail->state_key, st);
    put_last(out, rail->position_key, pos);
    return true;
}

constexpr ::zhc::tuya::TuyaEnumEntry kEnum__TZE210_inpjmc0h_state_bottom_dp109[] = {
    { 0, "OPEN" },
    { 1, "CLOSE" },
    { 2, "STOP" },
};

constexpr ::zhc::tuya::TuyaEnumEntry kEnum__TZE210_inpjmc0h_state_top_dp1[] = {
    { 1, "OPEN" },
    { 0, "CLOSE" },
    { 2, "STOP" },
};

constexpr ::zhc::tuya::TuyaDpMapEntry kEntries__TZE210_inpjmc0h[] = {
    { 109, "state_bottom", ::zhc::TuyaDpType::Enum, 1, kEnum__TZE210_inpjmc0h_state_bottom_dp109, sizeof(kEnum__TZE210_inpjmc0h_state_bottom_dp109)/sizeof(kEnum__TZE210_inpjmc0h_state_bottom_dp109[0]), 0, 0.0f, &::zhc::tuya::tuya_dp_expand_ignore, nullptr },
    { 101, "position_bottom", ::zhc::TuyaDpType::Numeric, 1, nullptr, 0, ::zhc::tuya::kTuyaDpFlagInvertPosition, 0.0f, &::zhc::tuya::tuya_dp_expand_ignore, nullptr },
    { 102, nullptr, ::zhc::TuyaDpType::Numeric, 1, nullptr, 0, 0, 0.0f, &expand_dual_rail, &kRailBottom },
    { 1, "state_top", ::zhc::TuyaDpType::Enum, 1, kEnum__TZE210_inpjmc0h_state_top_dp1, sizeof(kEnum__TZE210_inpjmc0h_state_top_dp1)/sizeof(kEnum__TZE210_inpjmc0h_state_top_dp1[0]), 0, 0.0f, &::zhc::tuya::tuya_dp_expand_ignore, nullptr },
    { 2, "position_top", ::zhc::TuyaDpType::Numeric, 1, nullptr, 0, 0, 0.0f, &::zhc::tuya::tuya_dp_expand_ignore, nullptr },
    { 3, nullptr, ::zhc::TuyaDpType::Numeric, 1, nullptr, 0, 0, 0.0f, &expand_dual_rail, &kRailTop },
    { 13, "battery", ::zhc::TuyaDpType::Numeric, 1, nullptr, 0, 0 },
};
constexpr ::zhc::tuya::TuyaDatapointMap kMap__TZE210_inpjmc0h{ kEntries__TZE210_inpjmc0h, 7 };
constexpr FzConverter kFzDp__TZE210_inpjmc0h{
    .family            = FrameFamily::TuyaDp,
    .cluster           = "manuSpecificTuya",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .tuya_fn = &::zhc::tuya::fz_tuya_datapoints },
    .user_config       = &kMap__TZE210_inpjmc0h,
};
const FzConverter* const kFz__TZE210_inpjmc0h[] = {
    &::zhc::tuya::kFzTuyaMcuSyncTime,
    &kFzDp__TZE210_inpjmc0h,
};
constexpr TzConverter kTzDp__TZE210_inpjmc0h{
    .key         = nullptr,                // wildcard — claims any mapped key
    .cluster     = "manuSpecificTuya",
    .cluster_id  = 0xEF00,
    .command_id  = 0x00,
    .fn          = &::zhc::tuya::tz_tuya_datapoints,
    .user_config = &kMap__TZE210_inpjmc0h,
};
const TzConverter* const kTz__TZE210_inpjmc0h[] = { &kTzDp__TZE210_inpjmc0h };
constexpr const char* kM__TZE210_inpjmc0h[] = { "TS0301", "YKV24SAED" };
constexpr const char* kN__TZE210_inpjmc0h[] = { "_TZE210_inpjmc0h", "_TZE210_yqwse3h5", "Yooksmart" };
constexpr WhiteLabel kWL__TZE210_inpjmc0h[] = { {"Yooksmart","YKV24SAED"} };
// --- auto-generated exposes by zhac-tools/emit/emit_exposes.py (26.105.0) ---
constexpr const char* kAutoOpts__TZE210_inpjmc0h_0[] = {"OPEN", "CLOSE", "STOP"};
constexpr const char* kAutoOpts__TZE210_inpjmc0h_2[] = {"OPEN", "CLOSE", "STOP"};
constexpr Expose kAutoExposes__TZE210_inpjmc0h[] = {
    {"state_bottom", ExposeType::Enum, Access::StateSet, nullptr, nullptr, kAutoOpts__TZE210_inpjmc0h_0, 3},
    {"position_bottom", ExposeType::Numeric, Access::StateSet, "%", nullptr, nullptr, 0, ExposeCategory::State, 0, 100, 0},
    {"state_top", ExposeType::Enum, Access::StateSet, nullptr, nullptr, kAutoOpts__TZE210_inpjmc0h_2, 3},
    {"position_top", ExposeType::Numeric, Access::StateSet, "%", nullptr, nullptr, 0, ExposeCategory::State, 0, 100, 0},
    {"battery", ExposeType::Numeric, Access::State, "%", nullptr, nullptr, 0, ExposeCategory::Diagnostic, 0, 100, 0},
};
// --- end auto-generated exposes ---
}  // namespace
extern const PreparedDefinition kDefGen__TZE210_inpjmc0h{
    .zigbee_models=kM__TZE210_inpjmc0h,.zigbee_models_count=sizeof(kM__TZE210_inpjmc0h)/sizeof(kM__TZE210_inpjmc0h[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kN__TZE210_inpjmc0h,.manufacturer_names_count=sizeof(kN__TZE210_inpjmc0h)/sizeof(kN__TZE210_inpjmc0h[0]),
    .model="TS0301__TZE210_inpjmc0h",.vendor="Tuya",
    .meta=nullptr,.exposes=kAutoExposes__TZE210_inpjmc0h,.exposes_count=sizeof(kAutoExposes__TZE210_inpjmc0h)/sizeof(kAutoExposes__TZE210_inpjmc0h[0]),
    .white_labels=kWL__TZE210_inpjmc0h,.white_labels_count=sizeof(kWL__TZE210_inpjmc0h)/sizeof(kWL__TZE210_inpjmc0h[0]),
    .from_zigbee=kFz__TZE210_inpjmc0h,
    .from_zigbee_count=sizeof(kFz__TZE210_inpjmc0h)/sizeof(kFz__TZE210_inpjmc0h[0]),
    .to_zigbee=kTz__TZE210_inpjmc0h,
    .to_zigbee_count=sizeof(kTz__TZE210_inpjmc0h)/sizeof(kTz__TZE210_inpjmc0h[0]),
    .configure=::zhc::tuya::extend::tuya_base_configure(),
    .on_event=nullptr };
}  // namespace zhc::devices::tuya
