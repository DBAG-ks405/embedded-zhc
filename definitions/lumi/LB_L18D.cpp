// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: Aqara T1 / T2 colour lights new in the z2m v26.139.0 window:
//   LB-L18D Floor lamp T1 (lumi.models.4447_6207);
//   LS-L08D LED downlight T2 RGB CCT (lumi.models.4447_6213), white label Aqara LS-L08E;
//   LS-L05E LED strip T2 (lumi.models.4447_6212).
// m.light({colorTemp: {range: [111, 500]}, color: {modes: ["xy", "hs"]}}) with its
// power_on_behavior (genOnOff 0x4003); no binds or reports (configureReporting
// false). Not ported: effects, identify, OTA (lumiZigbeeOTA).
// z2m-source: lumi.ts #LB-L18D, #LS-L08D, #LS-L05E.
#include "definitions/_generic/_shared.hpp"

#include <iterator>

namespace zhc::devices::lumi {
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
constexpr Expose kExp[] = {
    {"state", ExposeType::Binary, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"brightness", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"color_temp", ExposeType::Numeric, Access::StateSet, "mired", nullptr, nullptr, 0, ExposeCategory::State, 111, 500, 1},
    {"color_x", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"color_y", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"hue", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"saturation", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"power_on_behavior", ExposeType::Enum, Access::StateSet, nullptr, nullptr, kPobOpts, std::size(kPobOpts),
     ExposeCategory::Config},
};
constexpr const char* kM_LB_L18D[] = { "lumi.models.4447_6207" };
constexpr const char* kM_LS_L08D[] = { "lumi.models.4447_6213" };
constexpr const char* kM_LS_L05E[] = { "lumi.models.4447_6212" };
constexpr WhiteLabel kWL_LS_L08D[] = { {"Aqara", "LS-L08E"} };
}  // namespace

extern const PreparedDefinition kDefLB_L18D{
    .zigbee_models=kM_LB_L18D, .zigbee_models_count=sizeof(kM_LB_L18D)/sizeof(kM_LB_L18D[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="LB-L18D", .vendor="Aqara",
    .meta=nullptr, .exposes=kExp, .exposes_count=sizeof(kExp)/sizeof(kExp[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr, .on_event=nullptr,
};

extern const PreparedDefinition kDefLS_L08D{
    .zigbee_models=kM_LS_L08D, .zigbee_models_count=sizeof(kM_LS_L08D)/sizeof(kM_LS_L08D[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="LS-L08D", .vendor="Aqara",
    .meta=nullptr, .exposes=kExp, .exposes_count=sizeof(kExp)/sizeof(kExp[0]),
    .white_labels=kWL_LS_L08D, .white_labels_count=sizeof(kWL_LS_L08D)/sizeof(kWL_LS_L08D[0]),
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr, .on_event=nullptr,
};

extern const PreparedDefinition kDefLS_L05E{
    .zigbee_models=kM_LS_L05E, .zigbee_models_count=sizeof(kM_LS_L05E)/sizeof(kM_LS_L05E[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="LS-L05E", .vendor="Aqara",
    .meta=nullptr, .exposes=kExp, .exposes_count=sizeof(kExp)/sizeof(kExp[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr, .on_event=nullptr,
};

}  // namespace zhc::devices::lumi
