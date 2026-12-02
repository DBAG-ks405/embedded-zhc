// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 1: Adurosmart 81849 — hand-rewritten to use Adu_Light bundle.
// ERIA built-in multi dimmer module 300W.
// z2m extend: m.light({configureReporting: true}).
// z2m-source: adurosmart.ts #81849.
#include "definitions/_generic/_shared.hpp"
#include "definitions/adurosmart/_shared.hpp"

namespace zhc::devices::adurosmart {
namespace {


}  // namespace

constexpr FingerprintPair kFp_D81849[] = {
    {"AD-Dimmer", "AduroSmart ERIA"},
    {"AD-Dimmer", "ERIA"},
    {"AD-Dimmer", "AduroSmart Eria"},
};

extern const PreparedDefinition kDef_D81849{
    .zigbee_models=nullptr,
    .zigbee_models_count=0,
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="81849", .vendor="Adurosmart",
    .meta=nullptr,
    .exposes=kExposesAduLight, .exposes_count=kExposesAduLightCount,
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFzAduLight, .from_zigbee_count=kFzAduLightCount,
    .to_zigbee=kTzAduLight, .to_zigbee_count=kTzAduLightCount,
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBindingsAduLight, .bindings_count=kBindingsAduLightCount,
    .fingerprints=kFp_D81849, .fingerprints_count=sizeof(kFp_D81849)/sizeof(kFp_D81849[0]),
};

}  // namespace zhc::devices::adurosmart
