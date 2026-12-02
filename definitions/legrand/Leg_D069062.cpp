// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: Legrand 069062 door and window contact sensor (zigbeeModel " MGSC - Contact Sensor",
// with the leading space), new in z2m v26.139.0. contact from genBinaryInput presentValue
// (1 = open, so contact false), reported MIN .. MAX; battery % from batteryVoltage on z2m's
// 3V_2100 curve plus voltage (no battery reporting upstream).
// z2m-source: legrand.ts #069062.
#include "definitions/_generic/_shared.hpp"
#include "definitions/legrand/_shared.hpp"

namespace zhc::devices::legrand {
namespace {
constexpr ::zhc::generic::ZclAttrRow kContactRows[] = {
    { 0x0055, "contact", 1, nullptr, 0, ::zhc::generic::kZclAttrFlagBool | ::zhc::generic::kZclAttrFlagInvert } };
constexpr ::zhc::generic::ZclAttrMap kContactMap{ kContactRows, sizeof(kContactRows) / sizeof(kContactRows[0]) };
constexpr FzConverter kFzContact = ::zhc::generic::zcl_attr_fz("genBinaryInput", &kContactMap);
const FzConverter* const kFz[] = { &kFzContact, &::zhc::legrand::kFzBattery3V2100 };
constexpr Expose kExp[] = {
    {"contact", ExposeType::Binary, Access::State, nullptr, "Indicates whether the contact is opened or closed",
     nullptr, 0},
    {"battery", ExposeType::Numeric, Access::State, "%", nullptr, nullptr, 0},
    {"voltage", ExposeType::Numeric, Access::State, "mV", nullptr, nullptr, 0},
};
constexpr BindingSpec kBind[] = { {1, 0x000F} };
constexpr ReportingSpec kRep[] = { {1, 0x000F, 0x0055, 0x10, 0, 65000, 0, 0} };
constexpr const char* kModels[] = { " MGSC - Contact Sensor" };
}  // namespace

extern const PreparedDefinition kDef_D069062{
    .zigbee_models=kModels, .zigbee_models_count=sizeof(kModels)/sizeof(kModels[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="069062", .vendor="Legrand",
    .meta=nullptr, .exposes=kExp, .exposes_count=sizeof(kExp)/sizeof(kExp[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=nullptr, .to_zigbee_count=0,
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBind, .bindings_count=sizeof(kBind)/sizeof(kBind[0]),
    .reports=kRep, .reports_count=sizeof(kRep)/sizeof(kRep[0]),
};

}  // namespace zhc::devices::legrand
