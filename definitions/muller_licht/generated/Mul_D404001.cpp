// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 1: MullerLicht 404001 — auto-generated.
// LED bulb E27 806 lumen, dimmable
// z2m-source: muller_licht.ts #404001.
#include "definitions/_generic/_shared.hpp"
#include "definitions/muller_licht/_shared.hpp"

namespace zhc::devices::muller_licht {
namespace {



}  // namespace

constexpr FingerprintPair kFp_D404001[] = { {"ZBT-DimmableLight", "MLI"} };

extern const PreparedDefinition kDef_D404001{
    .zigbee_models=nullptr, .zigbee_models_count=0,
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="404001", .vendor="MullerLicht",
    .meta=nullptr, .exposes=kExposesMullerLichtLight, .exposes_count=kExposesMullerLichtLightCount,
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFzMullerLichtLight, .from_zigbee_count=kFzMullerLichtLightCount,
    .to_zigbee=kTzMullerLichtLight, .to_zigbee_count=kTzMullerLichtLightCount,
    .configure=nullptr, .on_event=nullptr,
    .bindings                 = kBindingsMullerLichtLight,
    .bindings_count           = kBindingsMullerLichtLightCount,
    .fingerprints=kFp_D404001, .fingerprints_count=sizeof(kFp_D404001)/sizeof(kFp_D404001[0]),
};

}  // namespace zhc::devices::muller_licht
