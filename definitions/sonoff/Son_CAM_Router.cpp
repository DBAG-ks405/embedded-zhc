// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: SONOFF CAM-Router, CAM Outdoor DUO security camera in Zigbee router mode (new in z2m
// v26.139.0). No converters: z2m only reads linkquality from genBasic and forces the power source
// to "Mains (single phase)" (m.forcePowerSource) -> power_source_override 0x01.
// z2m-source: sonoff.ts #CAM-Router.
#include "definitions/_generic/_shared.hpp"

namespace zhc::devices::sonoff {
namespace {
constexpr const char* kModels[] = { "CAM-Router" };
}  // namespace

extern const PreparedDefinition kDef_CAM_Router{
    .zigbee_models=kModels, .zigbee_models_count=sizeof(kModels)/sizeof(kModels[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="CAM-Router", .vendor="Sonoff",
    .meta=nullptr, .exposes=nullptr, .exposes_count=0,
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=nullptr, .from_zigbee_count=0,
    .to_zigbee=nullptr, .to_zigbee_count=0,
    .configure=nullptr, .on_event=nullptr,
    .power_source_override=0x01,  // ZCL Basic 0x0007 = Mains (single phase)
};

}  // namespace zhc::devices::sonoff
