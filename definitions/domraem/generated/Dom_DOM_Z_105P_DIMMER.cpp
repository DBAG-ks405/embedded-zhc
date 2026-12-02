// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 1: Domraem DOM-Z-105P_DIMMER — generated once, since hand-maintained.
// LED controller 5 in 1
// z2m extend: m.light() → on/off + level + effect + power_on_behavior +
// brightness move / step (no colour axes).
// z2m-source: domraem.ts #DOM-Z-105P_DIMMER.
#include "definitions/_generic/_shared.hpp"

namespace zhc::devices::domraem {
namespace {
const FzConverter* const kFz_DOM_Z_105P_DIMMER[] = {
    &::zhc::generic::kFzOnOff,
    &::zhc::generic::kFzBrightness,
    &::zhc::generic::kFzPowerOnBehavior1,
};
const TzConverter* const kTz_DOM_Z_105P_DIMMER[] = {
    &::zhc::generic::kTzOnOff,
    &::zhc::generic::kTzBrightness,
    &::zhc::generic::kTzPowerOnBehavior1,
    &::zhc::generic::kTzEffect,
    &::zhc::generic::kTzBrightnessMove,
    &::zhc::generic::kTzBrightnessStep,
};

constexpr const char* kEffects[] = {
    "blink", "breathe", "okay", "channel_change", "finish_effect", "stop_effect" };
constexpr const char* kPowerOn[] = { "off", "on", "toggle", "previous" };

}  // namespace

// Hand-curated m.light() surface.
constexpr Expose kAutoExposes[] = {
    {"state", ExposeType::Binary, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"brightness", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"effect", ExposeType::Enum, Access::Set, nullptr, "Triggers an effect on the light (e.g. make light blink for a few seconds)",
     kEffects, sizeof(kEffects)/sizeof(kEffects[0])},
    {"power_on_behavior", ExposeType::Enum, Access::StateSet, nullptr, "Controls the behavior when the device is powered on after power loss",
     kPowerOn, sizeof(kPowerOn)/sizeof(kPowerOn[0]), ExposeCategory::Config},
};

constexpr BindingSpec kAutoBindings[] = {
    {1, 0x0006},
    {1, 0x0008},
};
// --- end hand-curated block ---

constexpr FingerprintPair kFp_DOM_Z_105P_DIMMER[] = { {"DIMMER", "DOMRAEM"} };

extern const PreparedDefinition kDef_DOM_Z_105P_DIMMER{
    .zigbee_models=nullptr, .zigbee_models_count=0,
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="DOM-Z-105P_DIMMER", .vendor="DOMRAEM",
    .meta=nullptr, .exposes=kAutoExposes, .exposes_count=sizeof(kAutoExposes)/sizeof(kAutoExposes[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz_DOM_Z_105P_DIMMER, .from_zigbee_count=sizeof(kFz_DOM_Z_105P_DIMMER)/sizeof(kFz_DOM_Z_105P_DIMMER[0]),
    .to_zigbee=kTz_DOM_Z_105P_DIMMER, .to_zigbee_count=sizeof(kTz_DOM_Z_105P_DIMMER)/sizeof(kTz_DOM_Z_105P_DIMMER[0]),
    .configure=nullptr, .on_event=nullptr,
.bindings=kAutoBindings,.bindings_count=sizeof(kAutoBindings)/sizeof(kAutoBindings[0]),
    .fingerprints=kFp_DOM_Z_105P_DIMMER, .fingerprints_count=sizeof(kFp_DOM_Z_105P_DIMMER)/sizeof(kFp_DOM_Z_105P_DIMMER[0]),
};

}  // namespace zhc::devices::domraem
