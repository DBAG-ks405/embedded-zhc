// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 1: Sonoff MINI-ZB2GS-L — auto-generated.
// Hand-fixed (z2m v26.139.0, sonoff.ts #MINI-ZB2GS-L): the same
// externalSwitchActions surface as MINI-ZB2GS (l1 = EP1, l2 = EP2): the
// external switch's genOnOff `toggle` plus eWeLink 0xFC11 attribute 0x0028
// (detachRelayActionEvent) 2 double_click / 3 long_press / 4 switch_on /
// 5 switch_off, as `action_l1` / `action_l2` via endpoint_action_suffix.
// Configure binds genOnOff + 0xFC11 and reports onOff 1 s .. 30 min on both
// endpoints. Not ported: as MINI-ZB2GS (0xFC11 relay settings, inching, ...).
// Zigbee dual-channel smart switch
// z2m-source: sonoff.ts #MINI-ZB2GS-L.
#include "definitions/_generic/_shared.hpp"

namespace zhc::devices::sonoff {
namespace {
constexpr ::zhc::generic::ZclWriteLookup kRelayActions_MINI_ZB2GS_L[] = {
    {"double_click", 2}, {"long_press", 3}, {"switch_on", 4}, {"switch_off", 5},
};
constexpr ::zhc::generic::ZclAttrRow kActionRows_MINI_ZB2GS_L[] = {
    { 0x0028, "action", 1, kRelayActions_MINI_ZB2GS_L,
      sizeof(kRelayActions_MINI_ZB2GS_L)/sizeof(kRelayActions_MINI_ZB2GS_L[0]) },
};
constexpr ::zhc::generic::ZclAttrMap kActionMap_MINI_ZB2GS_L{
    kActionRows_MINI_ZB2GS_L, sizeof(kActionRows_MINI_ZB2GS_L)/sizeof(kActionRows_MINI_ZB2GS_L[0]) };
constexpr FzConverter kFzRelayAction_MINI_ZB2GS_L =
    ::zhc::generic::zcl_attr_fz("manuSpecificWoolley", &kActionMap_MINI_ZB2GS_L);   // 0xFC11

const FzConverter* const kFz_MINI_ZB2GS_L[] = {
    &::zhc::generic::kFzOnOff,
    &::zhc::generic::kFzCommandToggle,
    &kFzRelayAction_MINI_ZB2GS_L,
};
const TzConverter* const kTz_MINI_ZB2GS_L[] = {
    &::zhc::generic::kTzOnOff,
};
constexpr const char* kModels_MINI_ZB2GS_L[] = { "MINI-ZB2GS-L" };

constexpr ::zhc::EndpointLabel kEndpoints_MINI_ZB2GS_L[] = { {"l1", 1}, {"l2", 2} };

constexpr const char* kActionOpts_MINI_ZB2GS_L[] = {
    "toggle", "double_click", "long_press", "switch_on", "switch_off",
};
constexpr Expose kExposes_MINI_ZB2GS_L[] = {
    {"state", ExposeType::Binary, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"action", ExposeType::Enum, Access::State, nullptr, "Triggered action (e.g. a button click)",
     kActionOpts_MINI_ZB2GS_L, sizeof(kActionOpts_MINI_ZB2GS_L)/sizeof(kActionOpts_MINI_ZB2GS_L[0])},
};

constexpr BindingSpec kBindings_MINI_ZB2GS_L[] = {
    {1, 0x0006},
    {1, 0xFC11},
    {2, 0x0006},
    {2, 0xFC11},
};
constexpr ReportingSpec kReports_MINI_ZB2GS_L[] = {
    {1, 0x0006, 0x0000, 0x10, 1, 1800, 0, 0},
    {2, 0x0006, 0x0000, 0x10, 1, 1800, 0, 0},
};

}  // namespace

extern const PreparedDefinition kDef_MINI_ZB2GS_L{
    .zigbee_models=kModels_MINI_ZB2GS_L, .zigbee_models_count=sizeof(kModels_MINI_ZB2GS_L)/sizeof(kModels_MINI_ZB2GS_L[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="MINI-ZB2GS-L", .vendor="Sonoff",
    .meta=nullptr, .exposes=kExposes_MINI_ZB2GS_L, .exposes_count=sizeof(kExposes_MINI_ZB2GS_L)/sizeof(kExposes_MINI_ZB2GS_L[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz_MINI_ZB2GS_L, .from_zigbee_count=sizeof(kFz_MINI_ZB2GS_L)/sizeof(kFz_MINI_ZB2GS_L[0]),
    .to_zigbee=kTz_MINI_ZB2GS_L, .to_zigbee_count=sizeof(kTz_MINI_ZB2GS_L)/sizeof(kTz_MINI_ZB2GS_L[0]),
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBindings_MINI_ZB2GS_L, .bindings_count=sizeof(kBindings_MINI_ZB2GS_L)/sizeof(kBindings_MINI_ZB2GS_L[0]),
    .reports=kReports_MINI_ZB2GS_L, .reports_count=sizeof(kReports_MINI_ZB2GS_L)/sizeof(kReports_MINI_ZB2GS_L[0]),
    .endpoint_map       = kEndpoints_MINI_ZB2GS_L,
    .endpoint_map_count = sizeof(kEndpoints_MINI_ZB2GS_L)/sizeof(kEndpoints_MINI_ZB2GS_L[0]),
    .endpoint_action_suffix = true,  // action -> action_l1 / action_l2 (z2m: toggle_l1 / toggle_l2)
};

}  // namespace zhc::devices::sonoff
