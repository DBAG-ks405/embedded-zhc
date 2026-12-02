// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: ENGO EREL-16ZB, 1x16 A smart relay that reports itself as TS0002
// _TZ3218_sfjr4fnz with a single endpoint (z2m v26.139.0). Without it the
// device matched the generic 2-gang TS0002.
// tuyaOnOff({switchType, powerOnBehavior2, indicatorMode, onOffCountdown}):
//   power_on_behavior  0xE001 0xD010 enum off / on / previous
//   switch_type        0xE001 0xD030 enum toggle / state / momentary
//   indicator_mode     genOnOff 0x8001 enum off / off/on / on/off / on
//   countdown          genOnOff onTime 0x4001 / offWaitTime 0x4002, onWithTimedOff
// Configure = magic packet + bind genOnOff (endpoint 1), as upstream.
// z2m-source: engo.ts #EREL-16ZB.
#include "definitions/_generic/_shared.hpp"
#include "definitions/tuya/_shared.hpp"

namespace zhc::devices::engo {
namespace {
const FzConverter* const kFz[] = {
    &::zhc::generic::kFzOnOff,
    &::zhc::generic::kFzOnOffCountdown,
    &::zhc::tuya::kFzTuyaPowerOnBehavior2,
    &::zhc::tuya::kFzTuyaSwitchType,
    &::zhc::tuya::kFzTuyaIndicatorMode,
};
const TzConverter* const kTz[] = {
    &::zhc::generic::kTzOnOff,
    &::zhc::generic::kTzOnWithTimedOff,
    &::zhc::tuya::kTzTuyaPowerOnBehavior2,
    &::zhc::tuya::kTzTuyaSwitchType,
    &::zhc::tuya::kTzTuyaIndicatorMode,
};
constexpr const char* kPowerOnOpts[]    = { "off", "on", "previous" };
constexpr const char* kSwitchTypeOpts[] = { "toggle", "state", "momentary" };
constexpr const char* kIndicatorOpts[]  = { "off", "off/on", "on/off", "on" };
constexpr Expose kExposes[] = {
    { "state",             ExposeType::Binary,  Access::StateSet, nullptr, nullptr, nullptr, 0 },
    { "countdown",         ExposeType::Numeric, Access::StateSet, "s",
      "Toggle the device after a set duration (one time action)", nullptr, 0, ExposeCategory::State, 0, 43200, 1 },
    { "power_on_behavior", ExposeType::Enum,    Access::StateSet, nullptr, "Controls the behavior when the device is powered on after power loss",
      kPowerOnOpts, 3, ExposeCategory::Config },
    { "switch_type",       ExposeType::Enum,    Access::StateSet, nullptr, "Type of the switch", kSwitchTypeOpts, 3,
      ExposeCategory::Config },
    { "indicator_mode",    ExposeType::Enum,    Access::StateSet, nullptr, "LED indicator mode", kIndicatorOpts, 4,
      ExposeCategory::Config },
};
constexpr BindingSpec kBindings[] = { {1, 0x0006} };
constexpr const char* kModels[] = { "TS0002" };
constexpr const char* kManus[]  = { "_TZ3218_sfjr4fnz" };
}  // namespace

extern const PreparedDefinition kDef_EREL_16ZB{
    .zigbee_models=kModels, .zigbee_models_count=sizeof(kModels)/sizeof(kModels[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kManus, .manufacturer_names_count=sizeof(kManus)/sizeof(kManus[0]),
    .model="EREL-16ZB", .vendor="ENGO",
    .meta=nullptr, .exposes=kExposes, .exposes_count=sizeof(kExposes)/sizeof(kExposes[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBindings, .bindings_count=sizeof(kBindings)/sizeof(kBindings[0]),
    .config_steps=::zhc::tuya::kConfigStepsTuyaMagicPacket,
    .config_steps_count=::zhc::tuya::kConfigStepsTuyaMagicPacketCount,
};

}  // namespace zhc::devices::engo
