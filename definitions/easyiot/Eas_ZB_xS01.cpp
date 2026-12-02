// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: easyiot ZB-DS01 contact, ZB-MS01 motion and ZB-WS01 water leak sensors (new in z2m
// v26.139.0). Fingerprints DS01 / ZB-DS01, MS01 / ZB-MS01, WS01 / ZB-WS01 with manufacturerName
// easyiot: until this port the short IDs fell to the eWeLink defs (SNZB-04, SNZB-03, WS01),
// which keep their own fingerprints (manufacturer-gated matches win here).
// m.battery (percentage, reported 1 h .. MAX on change 10) + m.iasZoneAlarm generic zone with
// alarm_1 and battery_low (kFzIasZoneStatusChange also publishes the unexposed alarm_2 / tamper).
// Not ported: the fingerprints' `type: "EndDevice"` (the matcher has no device-type gate).
// z2m-source: easyiot.ts #ZB-DS01, #ZB-MS01, #ZB-WS01.
#include "definitions/_generic/_shared.hpp"

namespace zhc::devices::easyiot {
namespace {
const FzConverter* const kFz[] = { &::zhc::generic::kFzBattery, &::zhc::generic::kFzIasZoneStatusChange };
constexpr Expose kExp[] = {
    {"battery", ExposeType::Numeric, Access::State, "%", nullptr, nullptr, 0},
    {"alarm_1", ExposeType::Binary, Access::State, nullptr, nullptr, nullptr, 0},
    {"battery_low", ExposeType::Binary, Access::State, nullptr, nullptr, nullptr, 0},
};
constexpr BindingSpec kBind[] = { {1, 0x0001} };
constexpr ReportingSpec kRep[] = { {1, 0x0001, 0x0021, 0x20, 3600, 65000, 10, 0} };
constexpr const char* kManus[] = { "easyiot" };
constexpr const char* kModelsDS[] = { "DS01", "ZB-DS01" };
constexpr const char* kModelsMS[] = { "MS01", "ZB-MS01" };
constexpr const char* kModelsWS[] = { "WS01", "ZB-WS01" };
}  // namespace

extern const PreparedDefinition kDef_ZB_DS01{
    .zigbee_models=kModelsDS, .zigbee_models_count=sizeof(kModelsDS)/sizeof(kModelsDS[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kManus, .manufacturer_names_count=sizeof(kManus)/sizeof(kManus[0]),
    .model="ZB-DS01", .vendor="Easyiot",
    .meta=nullptr, .exposes=kExp, .exposes_count=sizeof(kExp)/sizeof(kExp[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=nullptr, .to_zigbee_count=0,
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBind, .bindings_count=sizeof(kBind)/sizeof(kBind[0]),
    .reports=kRep, .reports_count=sizeof(kRep)/sizeof(kRep[0]),
};

extern const PreparedDefinition kDef_ZB_MS01{
    .zigbee_models=kModelsMS, .zigbee_models_count=sizeof(kModelsMS)/sizeof(kModelsMS[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kManus, .manufacturer_names_count=sizeof(kManus)/sizeof(kManus[0]),
    .model="ZB-MS01", .vendor="Easyiot",
    .meta=nullptr, .exposes=kExp, .exposes_count=sizeof(kExp)/sizeof(kExp[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=nullptr, .to_zigbee_count=0,
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBind, .bindings_count=sizeof(kBind)/sizeof(kBind[0]),
    .reports=kRep, .reports_count=sizeof(kRep)/sizeof(kRep[0]),
};

extern const PreparedDefinition kDef_ZB_WS01{
    .zigbee_models=kModelsWS, .zigbee_models_count=sizeof(kModelsWS)/sizeof(kModelsWS[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kManus, .manufacturer_names_count=sizeof(kManus)/sizeof(kManus[0]),
    .model="ZB-WS01", .vendor="Easyiot",
    .meta=nullptr, .exposes=kExp, .exposes_count=sizeof(kExp)/sizeof(kExp[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=nullptr, .to_zigbee_count=0,
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBind, .bindings_count=sizeof(kBind)/sizeof(kBind[0]),
    .reports=kRep, .reports_count=sizeof(kRep)/sizeof(kRep[0]),
};

}  // namespace zhc::devices::easyiot
