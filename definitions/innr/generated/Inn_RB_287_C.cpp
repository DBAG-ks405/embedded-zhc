// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 2: Innr RB 287 C — hand-ported (z2m v26.139.0, innr.ts #RB 287 C).
// Smart Bulb Colour E27 1200lm
// m.light({colorTemp: {range: [50, 1000]}, color: {modes: [xy, hs], enhancedHue: true}, turnsOffAtBrightness1: true}):
// v26.137.0 widened the colour temperature range (was [153, 556]). The generated
// def had on/off and brightness only; it now uses the Innr colour bundle.
// Not ported: enhancedHue (hue goes through moveToHueAndSaturation, R10 ruling) and
// turnsOffAtBrightness1 (no ZHAC equivalent).
// z2m-source: innr.ts #RB 287 C.
#include "definitions/_generic/_shared.hpp"
#include "definitions/innr/_shared.hpp"

namespace zhc::devices::innr {
namespace {
constexpr const char* kModels_RB_287_C[] = { "RB 287 C" };

// kExposesInnrColorCTLight with the colour temperature bounds: the send clamps to them.
constexpr Expose kExposes_RB_287_C[] = {
    {"state", ExposeType::Binary, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"brightness", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"color_temp", ExposeType::Numeric, Access::StateSet, "mired", nullptr, nullptr, 0, ExposeCategory::State, 50, 1000},
    {"color_xy", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"color_hs", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
};
}  // namespace

extern const PreparedDefinition kDef_RB_287_C{
    .zigbee_models=kModels_RB_287_C, .zigbee_models_count=sizeof(kModels_RB_287_C)/sizeof(kModels_RB_287_C[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="RB 287 C", .vendor="Innr",
    .meta=nullptr, .exposes=kExposes_RB_287_C, .exposes_count=sizeof(kExposes_RB_287_C)/sizeof(kExposes_RB_287_C[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFzInnrColorCTLight, .from_zigbee_count=kFzInnrColorCTLightCount,
    .to_zigbee=kTzInnrColorCTLight, .to_zigbee_count=kTzInnrColorCTLightCount,
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBindingsInnrColorCTLight, .bindings_count=kBindingsInnrColorCTLightCount,
};

}  // namespace zhc::devices::innr
