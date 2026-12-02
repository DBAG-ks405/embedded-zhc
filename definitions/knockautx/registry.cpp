// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
#include "zhc/devices/knockautx_registry.hpp"

namespace zhc::devices::knockautx {

extern const PreparedDefinition kDef_WTFHA025;

const PreparedDefinition* const kKnockautxRegistry[] = {
    &kDef_WTFHA025,
};

const std::size_t kKnockautxRegistryCount = sizeof(kKnockautxRegistry) / sizeof(kKnockautxRegistry[0]);

}  // namespace zhc::devices::knockautx
