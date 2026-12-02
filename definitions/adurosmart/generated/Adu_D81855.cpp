// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 1: Adurosmart 81855 — hand-rewritten to use Adu_Light bundle.
// ERIA smart plug (dimmer).
// z2m extend: m.light({configureReporting: true}).
// z2m-source: adurosmart.ts #81855.
#include "definitions/_generic/_shared.hpp"
#include "definitions/adurosmart/_shared.hpp"

namespace zhc::devices::adurosmart {
namespace {


}  // namespace

constexpr FingerprintPair kFp_D81855[] = {
    {"BDP3001", "AduroSmart ERIA"},
    {"BDP3001", "AduroSmart Eria"},
    {"BDP3", "AduroSmart ERIA"},
    {"BDP3", "AduroSmart Eria"},
    {"BDP3001", "ERIA"},  // upstream adurosmart/81860 not ported
};

extern const PreparedDefinition kDef_D81855{
    .zigbee_models=nullptr,
    .zigbee_models_count=0,
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="81855", .vendor="Adurosmart",
    .meta=nullptr,
    .exposes=kExposesAduLight, .exposes_count=kExposesAduLightCount,
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFzAduLight, .from_zigbee_count=kFzAduLightCount,
    .to_zigbee=kTzAduLight, .to_zigbee_count=kTzAduLightCount,
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBindingsAduLight, .bindings_count=kBindingsAduLightCount,
    .fingerprints=kFp_D81855, .fingerprints_count=sizeof(kFp_D81855)/sizeof(kFp_D81855[0]),
};

}  // namespace zhc::devices::adurosmart
