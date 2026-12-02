// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: Atlantic Group 100050768800, Divali Neo connected radiator, vertical, with light
// (new in z2m v26.139.0). z2m atlanticPlusRadiatorExtend({horizontal: false, light: true}): the
// 100052994200 radiator (thermostat 7..30 off / heat, occupancy, seMetering energy in Wh) plus
// m.light on endpoint 233 (state_233, brightness_233, power_on_behavior_233; no reporting).
// Only endpoint 233 is mapped: the thermostat, occupancy and energy keys z2m lists in
// multiEndpointSkip come from endpoint 1 and stay bare.
// Not ported: light effect_233, identify.
// z2m-source: atlantic.ts #100050768800.
#include "definitions/_generic/_shared.hpp"

namespace zhc::devices::atlantic {
namespace {
// currentSummDelivered is in Wh (z2m forces multiplier 1 / divisor 1000).
constexpr ::zhc::generic::ZclAttrRow kMeterRows[] = { { 0x0000, "energy", 1000 } };
constexpr ::zhc::generic::ZclAttrMap kMeterMap{ kMeterRows, sizeof(kMeterRows) / sizeof(kMeterRows[0]) };
constexpr FzConverter kFzEnergyWh = ::zhc::generic::zcl_attr_fz("seMetering", &kMeterMap);
const FzConverter* const kFz[] = {
    &::zhc::generic::kFzThermostat,
    &::zhc::generic::kFzOccupancy,
    &kFzEnergyWh,
    &::zhc::generic::kFzOnOff,
    &::zhc::generic::kFzBrightness,
    &::zhc::generic::kFzPowerOnBehavior1,
};
const TzConverter* const kTz[] = {
    &::zhc::generic::kTzOnOff,
    &::zhc::generic::kTzBrightness,
    &::zhc::generic::kTzPowerOnBehavior1,
    &::zhc::generic::kTzThermostat,
};
constexpr const char* kModes[] = { "off", "heat" };
constexpr const char* kPob[] = { "off", "on", "toggle", "previous" };
constexpr Expose kExp[] = {
    {"local_temperature", ExposeType::Numeric, Access::State, "°C", nullptr, nullptr, 0},
    {"current_heating_setpoint", ExposeType::Numeric, Access::StateSet, "°C", nullptr, nullptr, 0},
    {"system_mode", ExposeType::Enum, Access::StateSet, nullptr, nullptr, kModes, sizeof(kModes) / sizeof(kModes[0])},
    {"occupancy", ExposeType::Binary, Access::State, nullptr, nullptr, nullptr, 0},
    {"energy", ExposeType::Numeric, Access::State, "kWh", nullptr, nullptr, 0},
    {"state_233", ExposeType::Binary, Access::StateSet, nullptr, "Light", nullptr, 0},
    {"brightness_233", ExposeType::Numeric, Access::StateSet, nullptr, "Light brightness", nullptr, 0,
     ExposeCategory::State, 0, 254, 0},
    {"power_on_behavior_233", ExposeType::Enum, Access::StateSet, nullptr, "Light state after a power outage", kPob,
     sizeof(kPob) / sizeof(kPob[0]), ExposeCategory::Config},
};
constexpr ::zhc::EndpointLabel kEndpoints[] = { {"233", 233} };
constexpr const char* kM[] = { "100050768800" };
constexpr BindingSpec kBind[] = {
    {1, 0x0201},
    {1, 0x0406},
    {1, 0x0702},
};
constexpr ReportingSpec kRep[] = {
    {1, 0x0201, 0x0000, 0x29, 0, 3600, 10, 0},
    {1, 0x0201, 0x0012, 0x29, 0, 3600, 10, 0},
    {1, 0x0201, 0x001C, 0x30, 10, 3600, 0, 0},
    {1, 0x0406, 0x0000, 0x18, 0, 3600, 0, 0},
    {1, 0x0702, 0x0000, 0x25, 10, 3600, 100, 0},
};
}  // namespace

extern const PreparedDefinition kDef_D100050768800{
    .zigbee_models=kM, .zigbee_models_count=sizeof(kM)/sizeof(kM[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="100050768800", .vendor="Atlantic",
    .meta=nullptr, .exposes=kExp, .exposes_count=sizeof(kExp)/sizeof(kExp[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBind, .bindings_count=sizeof(kBind)/sizeof(kBind[0]),
    .reports=kRep, .reports_count=sizeof(kRep)/sizeof(kRep[0]),
    .endpoint_map=kEndpoints, .endpoint_map_count=sizeof(kEndpoints)/sizeof(kEndpoints[0]),
};

}  // namespace zhc::devices::atlantic
