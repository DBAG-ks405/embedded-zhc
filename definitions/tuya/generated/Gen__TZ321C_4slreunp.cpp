// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Auto-generated from z2m devices/tuya.ts (fingerprint TS0225 / _TZ321C_4slreunp).
// Hand-fixed (z2m v26.139.0, tuya.ts #MTD085-ZB): scene_preset 7 is "factory_default"
// in the lookup and the expose (#13848; they disagreed, so it could not be written).
#include "definitions/tuya/_shared.hpp"
#include "definitions/tuya/extend.hpp"
namespace zhc::devices::tuya {
namespace {

constexpr ::zhc::tuya::TuyaEnumEntry kEnum__TZ321C_4slreunp_debug_mode_dp108[] = {
    { 0, "OFF" },
    { 1, "ON" },
};

constexpr ::zhc::tuya::TuyaEnumEntry kEnum__TZ321C_4slreunp_scene_preset_dp111[] = {
    { 0, "Custom" },
    { 1, "Toilet" },
    { 2, "Kitchen" },
    { 3, "Hallway" },
    { 4, "Bedroom" },
    { 5, "Livingroom" },
    { 6, "Meetingroom" },
    { 7, "factory_default" },
};

constexpr ::zhc::tuya::TuyaEnumEntry kEnum__TZ321C_4slreunp_sensor_dp112[] = {
    { 0, "on" },
    { 1, "occupied" },
    { 2, "unoccupied" },
};

constexpr ::zhc::tuya::TuyaEnumEntry kEnum__TZ321C_4slreunp_status_indication_dp114[] = {
    { 0, "OFF" },
    { 1, "ON" },
};

constexpr ::zhc::tuya::TuyaEnumEntry kEnum__TZ321C_4slreunp_distance_report_mode_dp120[] = {
    { 0, "Normal" },
};

constexpr ::zhc::tuya::TuyaDpMapEntry kEntries__TZ321C_4slreunp[] = {
    { 101, "entry_sensitivity", ::zhc::TuyaDpType::Numeric, 1, nullptr, 0, 0 },
    { 102, "entry_distance", ::zhc::TuyaDpType::Numeric, 100, nullptr, 0, 0 },
    { 103, "departure_delay", ::zhc::TuyaDpType::Numeric, 1, nullptr, 0, 0 },
    { 104, "entry_filter_time", ::zhc::TuyaDpType::Numeric, 100, nullptr, 0, 0 },
    { 105, "block_time", ::zhc::TuyaDpType::Numeric, 10, nullptr, 0, 0 },
    { 107, "illuminance", ::zhc::TuyaDpType::Numeric, 10, nullptr, 0, 0 },
    { 108, "debug_mode", ::zhc::TuyaDpType::Enum, 1, kEnum__TZ321C_4slreunp_debug_mode_dp108, sizeof(kEnum__TZ321C_4slreunp_debug_mode_dp108)/sizeof(kEnum__TZ321C_4slreunp_debug_mode_dp108[0]) },
    { 109, "debug_distance", ::zhc::TuyaDpType::Numeric, 100, nullptr, 0, 0 },
    { 110, "debug_countdown", ::zhc::TuyaDpType::Numeric, 1, nullptr, 0, 0 },
    { 111, "scene_preset", ::zhc::TuyaDpType::Enum, 1, kEnum__TZ321C_4slreunp_scene_preset_dp111, sizeof(kEnum__TZ321C_4slreunp_scene_preset_dp111)/sizeof(kEnum__TZ321C_4slreunp_scene_preset_dp111[0]) },
    { 112, "sensor", ::zhc::TuyaDpType::Enum, 1, kEnum__TZ321C_4slreunp_sensor_dp112, sizeof(kEnum__TZ321C_4slreunp_sensor_dp112)/sizeof(kEnum__TZ321C_4slreunp_sensor_dp112[0]) },
    { 113, "cline", ::zhc::TuyaDpType::Numeric, 1, nullptr, 0, 0 },
    { 114, "status_indication", ::zhc::TuyaDpType::Enum, 1, kEnum__TZ321C_4slreunp_status_indication_dp114, sizeof(kEnum__TZ321C_4slreunp_status_indication_dp114)/sizeof(kEnum__TZ321C_4slreunp_status_indication_dp114[0]) },
    { 115, "radar_sensitivity", ::zhc::TuyaDpType::Numeric, 1, nullptr, 0, 0 },
    { 116, "shield_range", ::zhc::TuyaDpType::Numeric, 100, nullptr, 0, 0 },
    { 117, "detection_range", ::zhc::TuyaDpType::Numeric, 100, nullptr, 0, 0 },
    { 118, "equipment_status", ::zhc::TuyaDpType::Numeric, 1, nullptr, 0, 0 },
    { 119, "target_distance", ::zhc::TuyaDpType::Numeric, 100, nullptr, 0, 0 },
    { 120, "distance_report_mode", ::zhc::TuyaDpType::Enum, 1, kEnum__TZ321C_4slreunp_distance_report_mode_dp120, sizeof(kEnum__TZ321C_4slreunp_distance_report_mode_dp120)/sizeof(kEnum__TZ321C_4slreunp_distance_report_mode_dp120[0]) },
};
constexpr ::zhc::tuya::TuyaDatapointMap kMap__TZ321C_4slreunp{ kEntries__TZ321C_4slreunp, 19 };
constexpr FzConverter kFzDp__TZ321C_4slreunp{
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
    .user_config       = &kMap__TZ321C_4slreunp,
};
const FzConverter* const kFz__TZ321C_4slreunp[] = {
    &::zhc::tuya::kFzTuyaMcuSyncTime,
    &kFzDp__TZ321C_4slreunp,
};
constexpr TzConverter kTzDp__TZ321C_4slreunp{
    .key         = nullptr,                // wildcard — claims any mapped key
    .cluster     = "manuSpecificTuya",
    .cluster_id  = 0xEF00,
    .command_id  = 0x00,
    .fn          = &::zhc::tuya::tz_tuya_datapoints,
    .user_config = &kMap__TZ321C_4slreunp,
};
const TzConverter* const kTz__TZ321C_4slreunp[] = { &kTzDp__TZ321C_4slreunp };
constexpr const char* kM__TZ321C_4slreunp[] = { "TS0225" };
constexpr const char* kN__TZ321C_4slreunp[] = { "_TZ321C_4slreunp" };
// --- auto-generated exposes by zhac-tools/emit/emit_exposes.py (26.105.0) ---
constexpr const char* kAutoOpts__TZ321C_4slreunp_11[] = {"OFF", "ON"};
constexpr const char* kAutoOpts__TZ321C_4slreunp_12[] = {"on", "occupied", "unoccupied"};
constexpr const char* kAutoOpts__TZ321C_4slreunp_13[] = {"Custom", "Toilet", "Kitchen", "Hallway", "Bedroom", "Livingroom", "Meetingroom", "factory_default"};
constexpr const char* kAutoOpts__TZ321C_4slreunp_14[] = {"Normal", "Occupancy detection"};
constexpr const char* kAutoOpts__TZ321C_4slreunp_15[] = {"OFF", "ON"};
constexpr Expose kAutoExposes__TZ321C_4slreunp[] = {
    {"occupancy", ExposeType::Binary, Access::State, nullptr, nullptr, nullptr, 0},
    {"illuminance", ExposeType::Numeric, Access::State, "lx", nullptr, nullptr, 0},
    {"target_distance", ExposeType::Numeric, Access::State, "m", nullptr, nullptr, 0},
    {"radar_sensitivity", ExposeType::Numeric, Access::StateSet, "%", nullptr, nullptr, 0, ExposeCategory::State, 10, 100, 10},
    {"detection_range", ExposeType::Numeric, Access::StateSet, "m", nullptr, nullptr, 0, ExposeCategory::State, 0, 8, 0},
    {"shield_range", ExposeType::Numeric, Access::StateSet, "m", nullptr, nullptr, 0, ExposeCategory::State, 0, 8, 0},
    {"entry_sensitivity", ExposeType::Numeric, Access::StateSet, "%", nullptr, nullptr, 0, ExposeCategory::State, 10, 100, 10},
    {"entry_distance", ExposeType::Numeric, Access::StateSet, "m", nullptr, nullptr, 0, ExposeCategory::State, 0, 8, 0},
    {"entry_filter_time", ExposeType::Numeric, Access::StateSet, "s", nullptr, nullptr, 0, ExposeCategory::State, 0, 0, 0},
    {"departure_delay", ExposeType::Numeric, Access::StateSet, "s", nullptr, nullptr, 0, ExposeCategory::State, 5, 7200, 1},
    {"block_time", ExposeType::Numeric, Access::StateSet, "s", nullptr, nullptr, 0, ExposeCategory::State, 0, 10, 0},
    {"status_indication", ExposeType::Enum, Access::StateSet, nullptr, nullptr, kAutoOpts__TZ321C_4slreunp_11, 2},
    {"sensor", ExposeType::Enum, Access::StateSet, nullptr, nullptr, kAutoOpts__TZ321C_4slreunp_12, 3},
    {"scene_preset", ExposeType::Enum, Access::StateSet, nullptr, nullptr, kAutoOpts__TZ321C_4slreunp_13, 8},
    {"distance_report_mode", ExposeType::Enum, Access::StateSet, nullptr, nullptr, kAutoOpts__TZ321C_4slreunp_14, 2},
    {"debug_mode", ExposeType::Enum, Access::StateSet, nullptr, nullptr, kAutoOpts__TZ321C_4slreunp_15, 2},
    {"debug_distance", ExposeType::Numeric, Access::State, "m", nullptr, nullptr, 0},
    {"debug_countdown", ExposeType::Numeric, Access::State, "s", nullptr, nullptr, 0},
};
// --- end auto-generated exposes ---
}  // namespace
extern const PreparedDefinition kDefGen__TZ321C_4slreunp{
    .zigbee_models=kM__TZ321C_4slreunp,.zigbee_models_count=1,
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kN__TZ321C_4slreunp,.manufacturer_names_count=1,
    .model="TS0225__TZ321C_4slreunp",.vendor="Tuya",
    .meta=nullptr,.exposes=kAutoExposes__TZ321C_4slreunp,.exposes_count=sizeof(kAutoExposes__TZ321C_4slreunp)/sizeof(kAutoExposes__TZ321C_4slreunp[0]),
    .white_labels=nullptr,.white_labels_count=0,
    .from_zigbee=kFz__TZ321C_4slreunp,
    .from_zigbee_count=sizeof(kFz__TZ321C_4slreunp)/sizeof(kFz__TZ321C_4slreunp[0]),
    .to_zigbee=kTz__TZ321C_4slreunp,
    .to_zigbee_count=sizeof(kTz__TZ321C_4slreunp)/sizeof(kTz__TZ321C_4slreunp[0]),
    .configure=::zhc::tuya::extend::tuya_base_configure(),
    .on_event=nullptr };
}  // namespace zhc::devices::tuya
