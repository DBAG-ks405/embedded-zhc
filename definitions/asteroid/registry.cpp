// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
#include "zhc/devices/asteroid_registry.hpp"

namespace zhc::devices::asteroid {

extern const PreparedDefinition kDef_Sensor_Unit_T1_Z;
extern const PreparedDefinition kDef_Sensor_Unit_TP1_Z;

const PreparedDefinition* const kAsteroidRegistry[] = {
    &kDef_Sensor_Unit_T1_Z,
    &kDef_Sensor_Unit_TP1_Z,
};

const std::size_t kAsteroidRegistryCount = sizeof(kAsteroidRegistry) / sizeof(kAsteroidRegistry[0]);

}  // namespace zhc::devices::asteroid
