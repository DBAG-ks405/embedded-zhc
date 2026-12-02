// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: TZE204_q9xty0ad cover motor — z2m parity v26.95.0.
// GRADUATED from definitions/tuya/generated/Gen__TZE204_q9xty0ad.cpp.
// z2m v26.95.0 renamed the motor_direction labels: the inline lookup
// {forward:0, back:1} became valueConverter.tubularMotorDirection,
// {normal:0, reversed:1}. Wire values unchanged; only the published
// strings differ. Renamed for z2m parity (product decision).
// Auto-generated from z2m devices/tuya.ts (fingerprint TS0601 / _TZE204_q9xty0ad).
#include "definitions/tuya/_shared.hpp"
#include "definitions/tuya/extend.hpp"
namespace zhc::devices::tuya {
namespace {

constexpr ::zhc::tuya::TuyaEnumEntry kEnum__TZE204_q9xty0ad_motor_direction_dp11[] = {
    { 0, "normal" },
    { 1, "reverse" },
};

constexpr ::zhc::tuya::TuyaDpMapEntry kEntries__TZE204_q9xty0ad[] = {
    { 9, "position", ::zhc::TuyaDpType::Numeric, 1, nullptr, 0, 0 },
    { 11, "motor_direction", ::zhc::TuyaDpType::Enum, 1, kEnum__TZE204_q9xty0ad_motor_direction_dp11, sizeof(kEnum__TZE204_q9xty0ad_motor_direction_dp11)/sizeof(kEnum__TZE204_q9xty0ad_motor_direction_dp11[0]) },
};
constexpr ::zhc::tuya::TuyaDatapointMap kMap__TZE204_q9xty0ad{ kEntries__TZE204_q9xty0ad, 2 };
constexpr FzConverter kFzDp__TZE204_q9xty0ad{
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
    .user_config       = &kMap__TZE204_q9xty0ad,
};
const FzConverter* const kFz__TZE204_q9xty0ad[] = {
    &::zhc::tuya::kFzTuyaMcuSyncTime,
    &kFzDp__TZE204_q9xty0ad,
};
constexpr TzConverter kTzDp__TZE204_q9xty0ad{
    .key         = nullptr,                // wildcard — claims any mapped key
    .cluster     = "manuSpecificTuya",
    .cluster_id  = 0xEF00,
    .command_id  = 0x00,
    .fn          = &::zhc::tuya::tz_tuya_datapoints,
    .user_config = &kMap__TZE204_q9xty0ad,
};
const TzConverter* const kTz__TZE204_q9xty0ad[] = { &kTzDp__TZE204_q9xty0ad };
constexpr const char* kM__TZE204_q9xty0ad[] = { "TS0601" };
constexpr const char* kN__TZE204_q9xty0ad[] = { "_TZE204_q9xty0ad", "_TZE284_q9xty0ad" };   // _TZE284_: z2m v26.139.0
}  // namespace
extern const PreparedDefinition kDef_TZE204_q9xty0ad{
    .zigbee_models=kM__TZE204_q9xty0ad,.zigbee_models_count=1,
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kN__TZE204_q9xty0ad,.manufacturer_names_count=sizeof(kN__TZE204_q9xty0ad)/sizeof(kN__TZE204_q9xty0ad[0]),
    .model="TS0601__TZE204_q9xty0ad",.vendor="Tuya",
    .meta=nullptr,.exposes=nullptr,.exposes_count=0,
    .white_labels=nullptr,.white_labels_count=0,
    .from_zigbee=kFz__TZE204_q9xty0ad,
    .from_zigbee_count=sizeof(kFz__TZE204_q9xty0ad)/sizeof(kFz__TZE204_q9xty0ad[0]),
    .to_zigbee=kTz__TZE204_q9xty0ad,
    .to_zigbee_count=sizeof(kTz__TZE204_q9xty0ad)/sizeof(kTz__TZE204_q9xty0ad[0]),
    .configure=::zhc::tuya::extend::tuya_base_configure(),
    .on_event=nullptr };
}  // namespace zhc::devices::tuya
