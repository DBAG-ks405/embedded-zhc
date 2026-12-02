// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 2: Trust ZLED-TUNE9 — hand-rewritten for parity (CT axis).
// Smart tunable LED bulb (m.light({colorTemp})).
// z2m-source: trust.ts #ZLED-TUNE9.
#include "definitions/_generic/_shared.hpp"

namespace zhc::devices::trust {
namespace {
const FzConverter* const kFz_ZLED_TUNE9[] = {
    &::zhc::generic::kFzOnOff,
    &::zhc::generic::kFzBrightness,
    &::zhc::generic::kFzColorTemperature,
};
const TzConverter* const kTz_ZLED_TUNE9[] = {
    &::zhc::generic::kTzOnOff,
    &::zhc::generic::kTzBrightness,
    &::zhc::generic::kTzColorTemp,
};
constexpr const char* kModels_ZLED_TUNE9[] = { "ZLL-ColorTempera", "ZLL-ColorTemperature" };

}  // namespace

constexpr Expose kAutoExposes[] = {
    {"state",      ExposeType::Binary,  Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"brightness", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"color_temp", ExposeType::Numeric, Access::StateSet, "mired", nullptr, nullptr, 0},
};

constexpr BindingSpec kAutoBindings[] = {
    {1, 0x0006},
    {1, 0x0008},
    {1, 0x0300},
};

constexpr FingerprintPair kFp_ZLED_TUNE9[] = { {"ZLL-ColorTempera", "Trust International B.V."} };

extern const PreparedDefinition kDef_ZLED_TUNE9{
    .zigbee_models=kModels_ZLED_TUNE9, .zigbee_models_count=sizeof(kModels_ZLED_TUNE9)/sizeof(kModels_ZLED_TUNE9[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="ZLED-TUNE9", .vendor="Trust",
    .meta=nullptr, .exposes=kAutoExposes, .exposes_count=sizeof(kAutoExposes)/sizeof(kAutoExposes[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz_ZLED_TUNE9, .from_zigbee_count=sizeof(kFz_ZLED_TUNE9)/sizeof(kFz_ZLED_TUNE9[0]),
    .to_zigbee=kTz_ZLED_TUNE9, .to_zigbee_count=sizeof(kTz_ZLED_TUNE9)/sizeof(kTz_ZLED_TUNE9[0]),
    .configure=nullptr, .on_event=nullptr,
    .bindings=kAutoBindings, .bindings_count=sizeof(kAutoBindings)/sizeof(kAutoBindings[0]),
    .fingerprints=kFp_ZLED_TUNE9, .fingerprints_count=sizeof(kFp_ZLED_TUNE9)/sizeof(kFp_ZLED_TUNE9[0]),
};

}  // namespace zhc::devices::trust
