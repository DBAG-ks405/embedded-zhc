// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: ADEO ZB-Keyfob-D0000 security system key fob (new in z2m v26.139.0).
// z2m: fz.command_arm + fz.command_panic -> action panic / disarm / arm_day_zones /
// arm_all_zones. ssIasAce bound on endpoint 1 like the Linkind ZS130000178 fob, so the
// fob's commands reach the hub (z2m has no configure for it).
// Not ported: m.iasArmCommandDefaultResponse (the hub answers arm commands generically).
// z2m-source: adeo.ts #ZB-Keyfob-D0000.
#include "definitions/_generic/_shared.hpp"

namespace zhc::devices::adeo {
namespace {
const FzConverter* const kFz[] = {
    &::zhc::generic::kFzIasAceArm,
    &::zhc::generic::kFzIasAcePanic,
};
constexpr const char* kActions[] = { "panic", "disarm", "arm_day_zones", "arm_all_zones" };
constexpr Expose kExp[] = {
    {"action", ExposeType::Enum, Access::State, nullptr, nullptr, kActions, sizeof(kActions) / sizeof(kActions[0])},
};
constexpr BindingSpec kBind[] = { {1, 0x0501} };
constexpr const char* kModels[] = { "ZB-Keyfob-D0000" };
}  // namespace

extern const PreparedDefinition kDef_ZB_Keyfob_D0000{
    .zigbee_models=kModels, .zigbee_models_count=sizeof(kModels)/sizeof(kModels[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="ZB-Keyfob-D0000", .vendor="Adeo",
    .meta=nullptr, .exposes=kExp, .exposes_count=sizeof(kExp)/sizeof(kExp[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=nullptr, .to_zigbee_count=0,
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBind, .bindings_count=sizeof(kBind)/sizeof(kBind[0]),
};

}  // namespace zhc::devices::adeo
