// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 1: Paulmann 501.22 — hand-rewritten to use shared Light bundle.
// White E27 LED bulb, dimmable
// z2m-source: paulmann.ts #501.22.
#include "definitions/_generic/_shared.hpp"
#include "definitions/paulmann/_shared.hpp"

namespace zhc::devices::paulmann {
namespace {
}  // namespace

constexpr FingerprintPair kFp_D501_22[] = {
    {"Dimmable Light", "Paulmann lamp"},
    {"Dimmable Light ", "Paulmann lamp "},
};

extern const PreparedDefinition kDef_D501_22{
    .zigbee_models=nullptr, .zigbee_models_count=0,
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="501.22", .vendor="Paulmann",
    .meta=nullptr, .exposes=kExposesPaulmannLight, .exposes_count=kExposesPaulmannLightCount,
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFzPaulmannLight, .from_zigbee_count=kFzPaulmannLightCount,
    .to_zigbee=kTzPaulmannLight, .to_zigbee_count=kTzPaulmannLightCount,
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBindingsPaulmannLight, .bindings_count=kBindingsPaulmannLightCount,
    .fingerprints=kFp_D501_22, .fingerprints_count=sizeof(kFp_D501_22)/sizeof(kFp_D501_22[0]),
};

}  // namespace zhc::devices::paulmann
