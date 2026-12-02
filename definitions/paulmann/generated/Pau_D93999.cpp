// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 1: Paulmann 93999 — hand-rewritten to use shared Light bundle.
// Plug Shine Zigbee controller
// z2m-source: paulmann.ts #93999.
#include "definitions/_generic/_shared.hpp"
#include "definitions/paulmann/_shared.hpp"

namespace zhc::devices::paulmann {
namespace {
constexpr const char* kModels_D93999[] = { "H036-0001", "Dimmable" };
}  // namespace

constexpr FingerprintPair kFp_D93999[] = { {"Dimmable", "Paulmann Licht GmbH"} };

extern const PreparedDefinition kDef_D93999{
    .zigbee_models=kModels_D93999, .zigbee_models_count=sizeof(kModels_D93999)/sizeof(kModels_D93999[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="93999", .vendor="Paulmann",
    .meta=nullptr, .exposes=kExposesPaulmannLight, .exposes_count=kExposesPaulmannLightCount,
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFzPaulmannLight, .from_zigbee_count=kFzPaulmannLightCount,
    .to_zigbee=kTzPaulmannLight, .to_zigbee_count=kTzPaulmannLightCount,
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBindingsPaulmannLight, .bindings_count=kBindingsPaulmannLightCount,
    .fingerprints=kFp_D93999, .fingerprints_count=sizeof(kFp_D93999)/sizeof(kFp_D93999[0]),
};

}  // namespace zhc::devices::paulmann
