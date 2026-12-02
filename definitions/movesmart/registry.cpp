// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
#include "zhc/devices/movesmart_registry.hpp"

namespace zhc::devices::movesmart {

extern const PreparedDefinition kDef_MS_JT_63;

const PreparedDefinition* const kMovesmartRegistry[] = {
    &kDef_MS_JT_63,
};

const std::size_t kMovesmartRegistryCount = sizeof(kMovesmartRegistry) / sizeof(kMovesmartRegistry[0]);

}  // namespace zhc::devices::movesmart
