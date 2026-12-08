// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 1: MullerLicht 404021 — auto-generated.
// Tint smart switch
// z2m-source: muller_licht.ts #404021.
#include "definitions/_generic/_shared.hpp"
#include "definitions/muller_licht/_shared.hpp"

namespace zhc::devices::muller_licht {
namespace {


}  // namespace

constexpr FingerprintPair kFp_D404021[] = { {"tint Smart Switch", "MLI"}, {"switch01", "MLI"} };

extern const PreparedDefinition kDef_D404021{
    .zigbee_models=nullptr, .zigbee_models_count=0,
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="404021", .vendor="MullerLicht",
    .meta=nullptr, .exposes=kExposesMullerLichtOnOff, .exposes_count=kExposesMullerLichtOnOffCount,
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFzMullerLichtOnOff, .from_zigbee_count=kFzMullerLichtOnOffCount,
    .to_zigbee=kTzMullerLichtOnOff, .to_zigbee_count=kTzMullerLichtOnOffCount,
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBindingsMullerLichtOnOff, .bindings_count=kBindingsMullerLichtOnOffCount,
    .fingerprints=kFp_D404021, .fingerprints_count=sizeof(kFp_D404021)/sizeof(kFp_D404021[0]),
};

}  // namespace zhc::devices::muller_licht
