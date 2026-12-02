// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 1: Gledopto GL-H-001 — auto-generated.
// Zigbee RF Hub
// z2m-source: gledopto.ts #GL-H-001.
#include "definitions/_generic/_shared.hpp"
#include "definitions/gledopto/_shared.hpp"

namespace zhc::devices::gledopto {
namespace {
}  // namespace

constexpr FingerprintPair kFp_GL_H_001[] = { {"GL-H-001", "GLEDOPTO"} };

extern const PreparedDefinition kDef_GL_H_001{
    .zigbee_models=nullptr,
    .zigbee_models_count=0,
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="GL-H-001", .vendor="Gledopto",
    .meta=nullptr,
    .exposes=kExposesGledoptoColorCTLight, .exposes_count=kExposesGledoptoColorCTLightCount,
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFzGledoptoColorCTLight, .from_zigbee_count=kFzGledoptoColorCTLightCount,
    .to_zigbee=kTzGledoptoColorCTLight,   .to_zigbee_count=kTzGledoptoColorCTLightCount,
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBindingsGledoptoColorCTLight, .bindings_count=kBindingsGledoptoColorCTLightCount,
    .fingerprints=kFp_GL_H_001, .fingerprints_count=sizeof(kFp_GL_H_001)/sizeof(kFp_GL_H_001[0]),
};

}  // namespace zhc::devices::gledopto
