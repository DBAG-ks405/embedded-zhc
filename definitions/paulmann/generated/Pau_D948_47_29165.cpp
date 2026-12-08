// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 1: Paulmann 948.47/29165 — hand-rewritten to use shared ColorCTLight bundle.
// RGBW light
// z2m-source: paulmann.ts #948.47/29165.
#include "definitions/_generic/_shared.hpp"
#include "definitions/paulmann/_shared.hpp"

namespace zhc::devices::paulmann {
namespace {
}  // namespace

constexpr FingerprintPair kFp_D948_47_29165[] = { {"RGBW", "Paulmann Licht GmbH"} };

extern const PreparedDefinition kDef_D948_47_29165{
    .zigbee_models=nullptr, .zigbee_models_count=0,
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="948.47/29165", .vendor="Paulmann",
    .meta=nullptr, .exposes=kExposesPaulmannColorCTLight, .exposes_count=kExposesPaulmannColorCTLightCount,
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFzPaulmannColorCTLight, .from_zigbee_count=kFzPaulmannColorCTLightCount,
    .to_zigbee=kTzPaulmannColorCTLight, .to_zigbee_count=kTzPaulmannColorCTLightCount,
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBindingsPaulmannColorCTLight, .bindings_count=kBindingsPaulmannColorCTLightCount,
    .fingerprints=kFp_D948_47_29165, .fingerprints_count=sizeof(kFp_D948_47_29165)/sizeof(kFp_D948_47_29165[0]),
};

}  // namespace zhc::devices::paulmann
