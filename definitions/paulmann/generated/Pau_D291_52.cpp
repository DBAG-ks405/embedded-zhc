// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 1: Paulmann 291.52 — hand-rewritten to use shared ColorCTLight bundle.
// Smart Home Zigbee LED bulb 4,9W Matt E14 RGBW
// z2m-source: paulmann.ts #291.52.
#include "definitions/_generic/_shared.hpp"
#include "definitions/paulmann/_shared.hpp"

namespace zhc::devices::paulmann {
namespace {
}  // namespace

constexpr FingerprintPair kFp_D291_52[] = {
    {"RGBWW", "Paulmann Licht GmbH"},  // upstream paulmann/291.45, paulmann/291.46, paulmann/291.48 not ported
};

extern const PreparedDefinition kDef_D291_52{
    .zigbee_models=nullptr, .zigbee_models_count=0,
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="291.52", .vendor="Paulmann",
    .meta=nullptr, .exposes=kExposesPaulmannColorCTLight, .exposes_count=kExposesPaulmannColorCTLightCount,
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFzPaulmannColorCTLight, .from_zigbee_count=kFzPaulmannColorCTLightCount,
    .to_zigbee=kTzPaulmannColorCTLight, .to_zigbee_count=kTzPaulmannColorCTLightCount,
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBindingsPaulmannColorCTLight, .bindings_count=kBindingsPaulmannColorCTLightCount,
    .fingerprints=kFp_D291_52, .fingerprints_count=sizeof(kFp_D291_52)/sizeof(kFp_D291_52[0]),
};

}  // namespace zhc::devices::paulmann
