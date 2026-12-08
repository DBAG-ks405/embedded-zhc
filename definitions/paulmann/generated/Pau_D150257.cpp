// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 1: Paulmann 150257 — hand-rewritten to use shared ColorLight bundle.
// SimpLED SmartHome dimmable RGB LED-stripe
// z2m-source: paulmann.ts #150257.
#include "definitions/_generic/_shared.hpp"
#include "definitions/paulmann/_shared.hpp"

namespace zhc::devices::paulmann {
namespace {
}  // namespace

constexpr FingerprintPair kFp_D150257[] = { {"RGB", "Paulmann Licht GmbH"} };

extern const PreparedDefinition kDef_D150257{
    .zigbee_models=nullptr, .zigbee_models_count=0,
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="150257", .vendor="Paulmann",
    .meta=nullptr, .exposes=kExposesPaulmannColorLight, .exposes_count=kExposesPaulmannColorLightCount,
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFzPaulmannColorLight, .from_zigbee_count=kFzPaulmannColorLightCount,
    .to_zigbee=kTzPaulmannColorLight, .to_zigbee_count=kTzPaulmannColorLightCount,
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBindingsPaulmannColorLight, .bindings_count=kBindingsPaulmannColorLightCount,
    .fingerprints=kFp_D150257, .fingerprints_count=sizeof(kFp_D150257)/sizeof(kFp_D150257[0]),
};

}  // namespace zhc::devices::paulmann
