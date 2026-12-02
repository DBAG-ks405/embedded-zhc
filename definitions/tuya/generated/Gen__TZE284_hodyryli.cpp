// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Auto-generated from z2m devices/tuya.ts (fingerprint TS0601 / _TZE284_hodyryli).
// Hand-fixed (z2m v26.139.0, tuya.ts #ZT08): DP1 / DP38 temperatures are signed
// 16-bit with a junk upper word (`(v << 16) >> 16`), hence kTuyaDpFlagSigned16.
// Hand-fixed (z2m v26.139.0, tuya.ts #ZT08): fzLocal.zt08ClockSync answers mcuSyncTime with
// UTC + local seconds since 1970, so `.tuya_time_start=1` (kFzTuyaMcuSyncTime is already in
// the fz list). Not ported: its DP17 write 500 ms after the reply, and DP17 `time_format`
// (upstream decodes it with valueConverter.onOff, ON / OFF, under a 12h / 24h enum).
#include "definitions/tuya/_shared.hpp"
#include "definitions/tuya/extend.hpp"
namespace zhc::devices::tuya {
namespace {

constexpr ::zhc::tuya::TuyaEnumEntry kEnum__TZE284_hodyryli_battery_state_dp3[] = {
    { 0, "low" },
    { 1, "medium" },
    { 2, "high" },
};

constexpr ::zhc::tuya::TuyaDpMapEntry kEntries__TZE284_hodyryli[] = {
    { 1, "temperature", ::zhc::TuyaDpType::Numeric, 10, nullptr, 0, ::zhc::tuya::kTuyaDpFlagSigned16 },
    { 2, "humidity", ::zhc::TuyaDpType::Numeric, 1, nullptr, 0, 0 },
    { 3, "battery_state", ::zhc::TuyaDpType::Enum, 1, kEnum__TZE284_hodyryli_battery_state_dp3, sizeof(kEnum__TZE284_hodyryli_battery_state_dp3)/sizeof(kEnum__TZE284_hodyryli_battery_state_dp3[0]) },
    { 38, "external_temperature", ::zhc::TuyaDpType::Numeric, 10, nullptr, 0, ::zhc::tuya::kTuyaDpFlagSigned16 },
};
constexpr ::zhc::tuya::TuyaDatapointMap kMap__TZE284_hodyryli{ kEntries__TZE284_hodyryli, sizeof(kEntries__TZE284_hodyryli) / sizeof(kEntries__TZE284_hodyryli[0]) };
constexpr FzConverter kFzDp__TZE284_hodyryli{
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
    .user_config       = &kMap__TZE284_hodyryli,
};
const FzConverter* const kFz__TZE284_hodyryli[] = {
    &::zhc::tuya::kFzTuyaMcuSyncTime,
    &kFzDp__TZE284_hodyryli,
};
constexpr TzConverter kTzDp__TZE284_hodyryli{
    .key         = nullptr,                // wildcard — claims any mapped key
    .cluster     = "manuSpecificTuya",
    .cluster_id  = 0xEF00,
    .command_id  = 0x00,
    .fn          = &::zhc::tuya::tz_tuya_datapoints,
    .user_config = &kMap__TZE284_hodyryli,
};
const TzConverter* const kTz__TZE284_hodyryli[] = { &kTzDp__TZE284_hodyryli };
constexpr const char* kM__TZE284_hodyryli[] = { "TS0601" };
constexpr const char* kN__TZE284_hodyryli[] = { "_TZE284_hodyryli" };
// --- auto-generated exposes by zhac-tools/emit/emit_exposes.py (26.105.0) ---
constexpr const char* kAutoOpts__TZE284_hodyryli_3[] = {"low", "medium", "high"};
constexpr const char* kAutoOpts__TZE284_hodyryli_4[] = {"12h", "24h"};
constexpr Expose kAutoExposes__TZE284_hodyryli[] = {
    {"temperature", ExposeType::Numeric, Access::State, "°C", nullptr, nullptr, 0},
    {"humidity", ExposeType::Numeric, Access::State, "%", nullptr, nullptr, 0},
    {"external_temperature", ExposeType::Numeric, Access::State, "°C", nullptr, nullptr, 0},
    {"battery_state", ExposeType::Enum, Access::State, nullptr, nullptr, kAutoOpts__TZE284_hodyryli_3, 3, ExposeCategory::Diagnostic},
    {"time_format", ExposeType::Enum, Access::State, nullptr, nullptr, kAutoOpts__TZE284_hodyryli_4, 2},
};
// --- end auto-generated exposes ---
}  // namespace
extern const PreparedDefinition kDefGen__TZE284_hodyryli{
    .zigbee_models=kM__TZE284_hodyryli,.zigbee_models_count=1,
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kN__TZE284_hodyryli,.manufacturer_names_count=1,
    .model="TS0601__TZE284_hodyryli",.vendor="Tuya",
    .meta=nullptr,.exposes=kAutoExposes__TZE284_hodyryli,.exposes_count=sizeof(kAutoExposes__TZE284_hodyryli)/sizeof(kAutoExposes__TZE284_hodyryli[0]),
    .white_labels=nullptr,.white_labels_count=0,
    .from_zigbee=kFz__TZE284_hodyryli,
    .from_zigbee_count=sizeof(kFz__TZE284_hodyryli)/sizeof(kFz__TZE284_hodyryli[0]),
    .to_zigbee=kTz__TZE284_hodyryli,
    .to_zigbee_count=sizeof(kTz__TZE284_hodyryli)/sizeof(kTz__TZE284_hodyryli[0]),
    .configure=::zhc::tuya::extend::tuya_base_configure(),
    .on_event=nullptr,
    .tuya_time_start=1 };
}  // namespace zhc::devices::tuya
