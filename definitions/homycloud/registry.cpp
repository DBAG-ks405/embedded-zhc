// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
#include "zhc/devices/homycloud_registry.hpp"

namespace zhc::devices::homycloud {

extern const PreparedDefinition kDef_EPT_A30Z_GY_PL;

const PreparedDefinition* const kHomycloudRegistry[] = {
    &kDef_EPT_A30Z_GY_PL,
};

const std::size_t kHomycloudRegistryCount = sizeof(kHomycloudRegistry) / sizeof(kHomycloudRegistry[0]);

}  // namespace zhc::devices::homycloud
