// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 2: Domraem DOM-Z-105P_RGBCCT — hand-rewritten ColorCTLight bundle.
// LED controller 5 in 1.
// z2m extend: m.light({colorTemp: {range: [158, 495]},
//                      color: {modes: ["xy", "hs"], enhancedHue: true}})
//   → on/off + level + colorTemp + color (xy + hs).
// The auto-generator collapses m.light() to on/off + brightness only; this
// file is hand-maintained and carries the rest of m.light: colour temperature
// (+ color_temp_startup, move / step), colour (hs writes go out as
// enhancedMoveToHueAndSaturation 0x43), effect (+ colorloop), power_on_behavior,
// brightness move / step, hue / saturation move / step.
// z2m-source: domraem.ts #DOM-Z-105P_RGBCCT (modelID "RGBWC").
#include "definitions/_generic/_shared.hpp"

namespace zhc::devices::domraem {
namespace {
const FzConverter* const kFz_DOM_Z_105P_RGBCCT[] = {
    &::zhc::generic::kFzOnOff,
    &::zhc::generic::kFzBrightness,
    &::zhc::generic::kFzColorTemperature,
    &::zhc::generic::kFzColor,
    &::zhc::generic::kFzColorTempStartup,
    &::zhc::generic::kFzPowerOnBehavior1,
};
const TzConverter* const kTz_DOM_Z_105P_RGBCCT[] = {
    &::zhc::generic::kTzOnOff,
    &::zhc::generic::kTzBrightness,
    &::zhc::generic::kTzColorTemp,
    &::zhc::generic::kTzColorEnhancedHue,
    &::zhc::generic::kTzColorTempStartup,
    &::zhc::generic::kTzPowerOnBehavior1,
    &::zhc::generic::kTzEffect,
    &::zhc::generic::kTzEffectColorLoop,
    &::zhc::generic::kTzBrightnessMove,
    &::zhc::generic::kTzBrightnessStep,
    &::zhc::generic::kTzColorTempMove,
    &::zhc::generic::kTzColorTempStep,
    &::zhc::generic::kTzHueSatMove,
    &::zhc::generic::kTzHueSatStep,
};

constexpr const char* kEffects[] = {
    "blink", "breathe", "okay", "channel_change", "finish_effect", "stop_effect",
    "colorloop", "stop_colorloop" };
constexpr const char* kPowerOn[] = { "off", "on", "toggle", "previous" };

}  // namespace

// Hand-curated ColorCTLight surface (CT range 158–495 mired per z2m).
constexpr Expose kAutoExposes[] = {
    {"state",      ExposeType::Binary,  Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"brightness", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"color_temp", ExposeType::Numeric, Access::StateSet, "mired", nullptr, nullptr, 0, ExposeCategory::State, 158, 495, 0},
    {"color_x",    ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"color_y",    ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"hue",        ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"saturation", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"color_temp_startup", ExposeType::Numeric, Access::StateSet, "mired", "Color temperature after cold power on of this light", nullptr, 0, ExposeCategory::State, 158, 495, 0},
    {"effect", ExposeType::Enum, Access::Set, nullptr, "Triggers an effect on the light (e.g. make light blink for a few seconds)",
     kEffects, sizeof(kEffects)/sizeof(kEffects[0])},
    {"power_on_behavior", ExposeType::Enum, Access::StateSet, nullptr, "Controls the behavior when the device is powered on after power loss",
     kPowerOn, sizeof(kPowerOn)/sizeof(kPowerOn[0]), ExposeCategory::Config},
};

constexpr BindingSpec kAutoBindings[] = {
    {1, 0x0006},  // genOnOff
    {1, 0x0008},  // genLevelCtrl
    {1, 0x0300},  // lightingColorCtrl (CT + color)
};
// --- end hand-curated block ---

constexpr FingerprintPair kFp_DOM_Z_105P_RGBCCT[] = { {"RGBWC", "DOMRAEM"} };

extern const PreparedDefinition kDef_DOM_Z_105P_RGBCCT{
    .zigbee_models=nullptr, .zigbee_models_count=0,
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="DOM-Z-105P_RGBCCT", .vendor="DOMRAEM",
    .meta=nullptr, .exposes=kAutoExposes, .exposes_count=sizeof(kAutoExposes)/sizeof(kAutoExposes[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz_DOM_Z_105P_RGBCCT, .from_zigbee_count=sizeof(kFz_DOM_Z_105P_RGBCCT)/sizeof(kFz_DOM_Z_105P_RGBCCT[0]),
    .to_zigbee=kTz_DOM_Z_105P_RGBCCT, .to_zigbee_count=sizeof(kTz_DOM_Z_105P_RGBCCT)/sizeof(kTz_DOM_Z_105P_RGBCCT[0]),
    .configure=nullptr, .on_event=nullptr,
.bindings=kAutoBindings,.bindings_count=sizeof(kAutoBindings)/sizeof(kAutoBindings[0]),
    .fingerprints=kFp_DOM_Z_105P_RGBCCT, .fingerprints_count=sizeof(kFp_DOM_Z_105P_RGBCCT)/sizeof(kFp_DOM_Z_105P_RGBCCT[0]),
};

}  // namespace zhc::devices::domraem
