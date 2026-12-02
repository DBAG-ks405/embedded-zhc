// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: Repenic Ltd. RST-2GCCZG 2-channel smart plug with power monitoring (new in z2m
// v26.139.0). Endpoints l1 / l2: state, power_on_behavior and the electricity meter (power,
// current, energy) per channel. voltage stays a single bare key (always-global in this library;
// z2m suffixes voltage_l1 / voltage_l2).
// Binds genOnOff / seMetering / haElectricalMeasurement per channel and reports onOff (0 / 3600);
// the metering reports z2m scales by the device's divisors are left to the device defaults.
// z2m-source: repenic_ltd.ts #RST-2GCCZG.
#include "definitions/_generic/_shared.hpp"

namespace zhc::devices::repenic_ltd {
namespace {
const FzConverter* const kFz[] = {
    &::zhc::generic::kFzOnOff, &::zhc::generic::kFzPowerOnBehavior1, &::zhc::generic::kFzElectricalMeasurement,
    &::zhc::generic::kFzMetering,
};
const TzConverter* const kTz[] = { &::zhc::generic::kTzOnOff, &::zhc::generic::kTzPowerOnBehavior1 };
constexpr const char* kPob[] = { "off", "on", "toggle", "previous" };
#define RST_CHANNEL(L)                                                                                      \
    {"state_" L, ExposeType::Binary, Access::StateSet, nullptr, nullptr, nullptr, 0},                       \
    {"power_on_behavior_" L, ExposeType::Enum, Access::StateSet, nullptr, nullptr, kPob,                    \
     sizeof(kPob) / sizeof(kPob[0]), ExposeCategory::Config},                                               \
    {"power_" L, ExposeType::Numeric, Access::State, "W", nullptr, nullptr, 0},                             \
    {"current_" L, ExposeType::Numeric, Access::State, "A", nullptr, nullptr, 0},                           \
    {"energy_" L, ExposeType::Numeric, Access::State, "kWh", nullptr, nullptr, 0}
constexpr Expose kExp[] = {
    RST_CHANNEL("l1"), RST_CHANNEL("l2"),
    {"voltage", ExposeType::Numeric, Access::State, "V", nullptr, nullptr, 0},
};
#undef RST_CHANNEL
constexpr ::zhc::EndpointLabel kEndpoints[] = { {"l1", 1}, {"l2", 2} };
constexpr BindingSpec kBind[] = {
    {1, 0x0006}, {2, 0x0006}, {1, 0x0702}, {2, 0x0702}, {1, 0x0B04}, {2, 0x0B04},
};
constexpr ReportingSpec kRep[] = {
    {1, 0x0006, 0x0000, 0x10, 0, 3600, 0, 0},
    {2, 0x0006, 0x0000, 0x10, 0, 3600, 0, 0},
};
constexpr const char* kModels[] = { "RST-2GCCZG" };
}  // namespace

extern const PreparedDefinition kDef_RST_2GCCZG{
    .zigbee_models=kModels, .zigbee_models_count=sizeof(kModels)/sizeof(kModels[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="RST-2GCCZG", .vendor="RepenicLtd",
    .meta=nullptr, .exposes=kExp, .exposes_count=sizeof(kExp)/sizeof(kExp[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBind, .bindings_count=sizeof(kBind)/sizeof(kBind[0]),
    .reports=kRep, .reports_count=sizeof(kRep)/sizeof(kRep[0]),
    .endpoint_map=kEndpoints, .endpoint_map_count=sizeof(kEndpoints)/sizeof(kEndpoints[0]),
};

}  // namespace zhc::devices::repenic_ltd
