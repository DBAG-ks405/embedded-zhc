// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: Develco ZHOT201 (also zigbeeModel "ZHOT101 - ZigBee Occupancy, Temperature & Light
// Sensor"), motion, temperature and illuminance sensor, new in z2m v26.139.0.
// m.occupancy with pirConfig otu_delay / uto_delay / uto_threshold -> occupancy_timeout
// (0x0010), pir_uto_delay (0x0011), pir_uto_threshold (0x0012) on msOccupancySensing;
// m.temperature, m.illuminance; ssIasZone tamper + battery_low. z2m's raw ssIasZone converter
// reads the short (6-byte) zoneStatusChangeNotification this device sends: kFzIasZoneStatusChange
// needs only the status word, so it decodes that frame too (it also publishes the unexposed
// alarm_1 / alarm_2).
// Not ported: binds and reporting. z2m configures the clusters on whichever endpoints carry them,
// and Develco sensors spread them over vendor endpoints (35 / 38 / 39 on the MOSZB family) that
// z2m does not name for this model; the device's own default reporting applies.
// z2m-source: develco.ts #ZHOT201.
#include "definitions/_generic/_shared.hpp"

namespace zhc::devices::develco {
namespace {
constexpr ::zhc::generic::ZclAttrRow kPirRows[] = {
    { 0x0010, "occupancy_timeout" },
    { 0x0011, "pir_uto_delay" },
    { 0x0012, "pir_uto_threshold" },
};
constexpr ::zhc::generic::ZclAttrMap kPirMap{ kPirRows, sizeof(kPirRows) / sizeof(kPirRows[0]) };
constexpr FzConverter kFzPir = ::zhc::generic::zcl_attr_fz("msOccupancySensing", &kPirMap);
constexpr ::zhc::generic::ZclWriteSpec kOtuDelaySpec{ "occupancy_timeout", 0x0010, 0x21, 0, nullptr, 0 };
constexpr ::zhc::generic::ZclWriteSpec kUtoDelaySpec{ "pir_uto_delay", 0x0011, 0x21, 0, nullptr, 0 };
constexpr ::zhc::generic::ZclWriteSpec kUtoThresholdSpec{ "pir_uto_threshold", 0x0012, 0x20, 0, nullptr, 0 };
constexpr TzConverter kTzOtuDelay = ::zhc::generic::zcl_write_tz("msOccupancySensing", 0x0406, &kOtuDelaySpec);
constexpr TzConverter kTzUtoDelay = ::zhc::generic::zcl_write_tz("msOccupancySensing", 0x0406, &kUtoDelaySpec);
constexpr TzConverter kTzUtoThreshold = ::zhc::generic::zcl_write_tz("msOccupancySensing", 0x0406, &kUtoThresholdSpec);

const FzConverter* const kFz[] = {
    &::zhc::generic::kFzOccupancy,
    &kFzPir,
    &::zhc::generic::kFzTemperature,
    &::zhc::generic::kFzIlluminance,
    &::zhc::generic::kFzIasZoneStatusChange,
};
const TzConverter* const kTz[] = { &kTzOtuDelay, &kTzUtoDelay, &kTzUtoThreshold };
constexpr Expose kExp[] = {
    {"occupancy", ExposeType::Binary, Access::State, nullptr, nullptr, nullptr, 0},
    {"occupancy_timeout", ExposeType::Numeric, Access::StateSet, "s",
     "Time in seconds before occupancy is cleared after the last detected movement.", nullptr, 0,
     ExposeCategory::Config, 0, 65534, 0},
    {"pir_uto_delay", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0,
     ExposeCategory::Config, 0, 65534, 0},
    {"pir_uto_threshold", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0,
     ExposeCategory::Config, 1, 254, 0},
    {"temperature", ExposeType::Numeric, Access::State, "°C", nullptr, nullptr, 0},
    {"illuminance", ExposeType::Numeric, Access::State, "lx", nullptr, nullptr, 0},
    {"tamper", ExposeType::Binary, Access::State, nullptr, nullptr, nullptr, 0},
    {"battery_low", ExposeType::Binary, Access::State, nullptr, nullptr, nullptr, 0},
};
constexpr const char* kModels[] = { "ZHOT201", "ZHOT101 - ZigBee Occupancy, Temperature & Light Sensor" };
}  // namespace

extern const PreparedDefinition kDef_ZHOT201{
    .zigbee_models=kModels, .zigbee_models_count=sizeof(kModels)/sizeof(kModels[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="ZHOT201", .vendor="Develco",
    .meta=nullptr, .exposes=kExp, .exposes_count=sizeof(kExp)/sizeof(kExp[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr, .on_event=nullptr,
};

}  // namespace zhc::devices::develco
