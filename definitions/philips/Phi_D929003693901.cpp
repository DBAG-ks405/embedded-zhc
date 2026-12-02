// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: Philips colour lights new in the z2m v26.139.0 window, on the
// 929004320801 surface (philips.m.light: colour xy + hs, colour temperature):
//   929003693901 Hue Signe table lamp (zm 929003693901), CT 153-500, gradient;
//   929003736801 Hue White and Color Ambiance Datura Ceiling Light Rectangle
//                (zm 929003736801_01 / _02), CT 153-500;
//   9290038538A  Hue white and color ambiance A19 1100lm E26 (zm LCA024), CT 50-1000.
// m.light's power_on_behavior (genOnOff 0x4003); no binds or reports
// (configureReporting false). Not ported: the Signe gradient segments, Hue
// effects, enhancedHue (hue via moveToHueAndSaturation), identify, OTA.
// z2m-source: philips.ts #929003693901, #929003736801, #9290038538A
#include "definitions/_generic/_shared.hpp"

#include <iterator>

namespace zhc::devices::philips {
namespace {
const FzConverter* const kFz[] = {
    &::zhc::generic::kFzOnOff,
    &::zhc::generic::kFzBrightness,
    &::zhc::generic::kFzColorTemperature,
    &::zhc::generic::kFzColor,
    &::zhc::generic::kFzPowerOnBehavior1,
};
const TzConverter* const kTz[] = {
    &::zhc::generic::kTzOnOff,
    &::zhc::generic::kTzBrightness,
    &::zhc::generic::kTzColorTemp,
    &::zhc::generic::kTzColor,
    &::zhc::generic::kTzPowerOnBehavior1,
};
constexpr const char* kPobOpts[] = { "off", "on", "toggle", "previous" };

constexpr Expose kExp153[] = {
    {"state", ExposeType::Binary, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"brightness", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"color_temp", ExposeType::Numeric, Access::StateSet, "mired", nullptr, nullptr, 0, ExposeCategory::State, 153, 500, 1},
    {"color_x", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"color_y", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"hue", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"saturation", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"power_on_behavior", ExposeType::Enum, Access::StateSet, nullptr, nullptr, kPobOpts, std::size(kPobOpts),
     ExposeCategory::Config},
};
constexpr Expose kExp50[] = {
    {"state", ExposeType::Binary, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"brightness", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"color_temp", ExposeType::Numeric, Access::StateSet, "mired", nullptr, nullptr, 0, ExposeCategory::State, 50, 1000, 1},
    {"color_x", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"color_y", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"hue", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"saturation", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"power_on_behavior", ExposeType::Enum, Access::StateSet, nullptr, nullptr, kPobOpts, std::size(kPobOpts),
     ExposeCategory::Config},
};

constexpr const char* kModels_D929003693901[] = { "929003693901" };
constexpr const char* kModels_D929003736801[] = { "929003736801_01", "929003736801_02" };
constexpr const char* kModels_D9290038538A[] = { "LCA024" };
}  // namespace

extern const PreparedDefinition kDef_D929003693901{
    .zigbee_models=kModels_D929003693901, .zigbee_models_count=sizeof(kModels_D929003693901)/sizeof(kModels_D929003693901[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="929003693901", .vendor="Philips",
    .meta=nullptr, .exposes=kExp153, .exposes_count=sizeof(kExp153)/sizeof(kExp153[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr, .on_event=nullptr,
};

extern const PreparedDefinition kDef_D929003736801{
    .zigbee_models=kModels_D929003736801, .zigbee_models_count=sizeof(kModels_D929003736801)/sizeof(kModels_D929003736801[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="929003736801", .vendor="Philips",
    .meta=nullptr, .exposes=kExp153, .exposes_count=sizeof(kExp153)/sizeof(kExp153[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr, .on_event=nullptr,
};

extern const PreparedDefinition kDef_D9290038538A{
    .zigbee_models=kModels_D9290038538A, .zigbee_models_count=sizeof(kModels_D9290038538A)/sizeof(kModels_D9290038538A[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="9290038538A", .vendor="Philips",
    .meta=nullptr, .exposes=kExp50, .exposes_count=sizeof(kExp50)/sizeof(kExp50[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr, .on_event=nullptr,
};

}  // namespace zhc::devices::philips
