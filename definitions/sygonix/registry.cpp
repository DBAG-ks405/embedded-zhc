// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
#include "zhc/devices/sygonix_registry.hpp"

namespace zhc::devices::sygonix {

extern const PreparedDefinition kDef_SY_6872860;

const PreparedDefinition* const kSygonixRegistry[] = {
    &kDef_SY_6872860,
};

const std::size_t kSygonixRegistryCount = sizeof(kSygonixRegistry) / sizeof(kSygonixRegistry[0]);

}  // namespace zhc::devices::sygonix
