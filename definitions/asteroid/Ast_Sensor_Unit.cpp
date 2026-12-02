// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: AsteroID Sensor Unit T1 Z (DS18B20 temperature) and Sensor Unit TP1 Z (temperature +
// XDB401 liquid pressure, with display), new in z2m v26.139.0.
// sensor_status: genBinaryInput presentValue OK / ERROR (probe connection), reported 1 / 60 s.
// temperature_offset / pressure_offset: genAnalogOutput presentValue (float32), per endpoint on
// the TP1 Z (z2m endpointNames "1" / "2"); exposed read-only, the float32 write is not ported.
// display (TP1 Z, endpoint 1) and reset_pairing (endpoint 2 on the TP1 Z) write genBinaryOutput
// presentValue. temperature, pressure and sensor_status stay bare on the TP1 Z (no endpointNames).
// Binds / reports: z2m configures the clusters on whichever endpoints carry them; this port binds
// temperature on endpoint 1 and pressure on endpoint 2 (the offsets' layout).
// Not ported: overrideHaDiscoveryPayload (HA availability from sensor_status), offset writes.
// z2m-source: asteroid.ts #Sensor Unit T1 Z, #Sensor Unit TP1 Z.
#include "definitions/_generic/_shared.hpp"

namespace zhc::devices::asteroid {
namespace {

using ::zhc::generic::ZclAttrMap;
using ::zhc::generic::ZclAttrRow;
using ::zhc::generic::ZclWriteLookup;
using ::zhc::generic::ZclWriteSpec;
using ::zhc::generic::zcl_attr_fz;
using ::zhc::generic::zcl_write_tz;

constexpr FzConverter on_endpoint(FzConverter c, std::uint8_t ep) {
    c.endpoint = ep;
    return c;
}

constexpr ZclWriteLookup kStatus[] = { {"OK", 1}, {"ERROR", 0} };
constexpr const char* kStatusLabels[] = { "OK", "ERROR" };
constexpr ZclAttrRow kStatusRows[] = {
    { 0x0055, "sensor_status", 1, kStatus, sizeof(kStatus) / sizeof(kStatus[0]) } };
constexpr ZclAttrMap kStatusMap{ kStatusRows, sizeof(kStatusRows) / sizeof(kStatusRows[0]) };
constexpr FzConverter kFzStatus = zcl_attr_fz("genBinaryInput", &kStatusMap);

constexpr ZclAttrRow kTempOffsetRows[] = { { 0x0055, "temperature_offset" } };
constexpr ZclAttrMap kTempOffsetMap{ kTempOffsetRows, sizeof(kTempOffsetRows) / sizeof(kTempOffsetRows[0]) };
constexpr ZclAttrRow kPressOffsetRows[] = { { 0x0055, "pressure_offset" } };
constexpr ZclAttrMap kPressOffsetMap{ kPressOffsetRows, sizeof(kPressOffsetRows) / sizeof(kPressOffsetRows[0]) };
constexpr FzConverter kFzTempOffset = zcl_attr_fz("genAnalogOutput", &kTempOffsetMap);
constexpr FzConverter kFzTempOffsetEp1 = on_endpoint(zcl_attr_fz("genAnalogOutput", &kTempOffsetMap), 1);
constexpr FzConverter kFzPressOffsetEp2 = on_endpoint(zcl_attr_fz("genAnalogOutput", &kPressOffsetMap), 2);

constexpr ZclAttrRow kDisplayRows[] = { { 0x0055, "display", 1, nullptr, 0, ::zhc::generic::kZclAttrFlagBool } };
constexpr ZclAttrMap kDisplayMap{ kDisplayRows, sizeof(kDisplayRows) / sizeof(kDisplayRows[0]) };
constexpr FzConverter kFzDisplayEp1 = on_endpoint(zcl_attr_fz("genBinaryOutput", &kDisplayMap), 1);

constexpr ZclWriteLookup kReset[] = { {"RESET", 1} };
constexpr const char* kResetLabels[] = { "RESET" };
constexpr ZclWriteSpec kResetSpec{ "reset_pairing", 0x0055, 0x10, 0, kReset, sizeof(kReset) / sizeof(kReset[0]) };
constexpr ZclWriteLookup kOnOff[] = { {"ON", 1}, {"OFF", 0} };
constexpr ZclWriteSpec kDisplaySpec{ "display", 0x0055, 0x10, 0, kOnOff, sizeof(kOnOff) / sizeof(kOnOff[0]) };
constexpr TzConverter kTzReset = zcl_write_tz("genBinaryOutput", 0x0010, &kResetSpec);
constexpr TzConverter kTzResetEp2 = zcl_write_tz("genBinaryOutput", 0x0010, &kResetSpec, 2);
constexpr TzConverter kTzDisplayEp1 = zcl_write_tz("genBinaryOutput", 0x0010, &kDisplaySpec, 1);

// ── Sensor Unit T1 Z ────────────────────────────────────────────────
const FzConverter* const kFzT1[] = { &::zhc::generic::kFzTemperature, &kFzStatus, &kFzTempOffset };
const TzConverter* const kTzT1[] = { &kTzReset };
constexpr Expose kExpT1[] = {
    {"temperature", ExposeType::Numeric, Access::State, "°C", nullptr, nullptr, 0},
    {"sensor_status", ExposeType::Enum, Access::State, nullptr, "DS18B20 connection status", kStatusLabels,
     sizeof(kStatusLabels) / sizeof(kStatusLabels[0]), ExposeCategory::Diagnostic},
    {"temperature_offset", ExposeType::Numeric, Access::State, "°C", "Temperature offset", nullptr, 0,
     ExposeCategory::Config, -10, 10, 0},
    {"reset_pairing", ExposeType::Enum, Access::Set, nullptr, "Reset Zigbee pairing (device leaves the network)",
     kResetLabels, sizeof(kResetLabels) / sizeof(kResetLabels[0]), ExposeCategory::Config},
};
constexpr BindingSpec kBindT1[] = { {1, 0x0402}, {1, 0x000F} };
constexpr ReportingSpec kRepT1[] = {
    {1, 0x0402, 0x0000, 0x29, 10, 3600, 100, 0},
    {1, 0x000F, 0x0055, 0x10, 1, 60, 0, 0},
};
constexpr const char* kModelsT1[] = { "Sensor Unit T1 Z" };

// ── Sensor Unit TP1 Z ───────────────────────────────────────────────
const FzConverter* const kFzTP1[] = {
    &::zhc::generic::kFzTemperature, &::zhc::generic::kFzPressure, &kFzStatus, &kFzTempOffsetEp1,
    &kFzPressOffsetEp2, &kFzDisplayEp1,
};
const TzConverter* const kTzTP1[] = { &kTzDisplayEp1, &kTzResetEp2 };
constexpr Expose kExpTP1[] = {
    {"temperature", ExposeType::Numeric, Access::State, "°C", nullptr, nullptr, 0},
    {"pressure", ExposeType::Numeric, Access::State, "hPa", "The measured liquid pressure", nullptr, 0},
    {"sensor_status", ExposeType::Enum, Access::State, nullptr, "XDB401 connection status", kStatusLabels,
     sizeof(kStatusLabels) / sizeof(kStatusLabels[0]), ExposeCategory::Diagnostic},
    {"temperature_offset_1", ExposeType::Numeric, Access::State, "°C", "Temperature offset", nullptr, 0,
     ExposeCategory::Config, -10, 10, 0},
    {"pressure_offset_2", ExposeType::Numeric, Access::State, "bar", "Pressure offset", nullptr, 0,
     ExposeCategory::Config},
    {"display_1", ExposeType::Binary, Access::StateSet, nullptr, "Display on/off", nullptr, 0,
     ExposeCategory::Config},
    {"reset_pairing_2", ExposeType::Enum, Access::Set, nullptr, "Reset Zigbee pairing (device leaves the network)",
     kResetLabels, sizeof(kResetLabels) / sizeof(kResetLabels[0]), ExposeCategory::Config},
};
constexpr ::zhc::EndpointLabel kEndpointsTP1[] = { {"1", 1}, {"2", 2} };
// z2m keys without endpointNames: bare from either endpoint.
constexpr const char* kSkipTP1[] = { "temperature", "pressure", "sensor_status" };
constexpr BindingSpec kBindTP1[] = { {1, 0x0402}, {2, 0x0403} };
constexpr ReportingSpec kRepTP1[] = {
    {1, 0x0402, 0x0000, 0x29, 10, 3600, 100, 0},
    {2, 0x0403, 0x0000, 0x29, 10, 3600, 5, 0},
};
constexpr const char* kModelsTP1[] = { "Sensor Unit TP1 Z" };

}  // namespace

extern const PreparedDefinition kDef_Sensor_Unit_T1_Z{
    .zigbee_models=kModelsT1, .zigbee_models_count=sizeof(kModelsT1)/sizeof(kModelsT1[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="Sensor Unit T1 Z", .vendor="AsteroID",
    .meta=nullptr, .exposes=kExpT1, .exposes_count=sizeof(kExpT1)/sizeof(kExpT1[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFzT1, .from_zigbee_count=sizeof(kFzT1)/sizeof(kFzT1[0]),
    .to_zigbee=kTzT1, .to_zigbee_count=sizeof(kTzT1)/sizeof(kTzT1[0]),
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBindT1, .bindings_count=sizeof(kBindT1)/sizeof(kBindT1[0]),
    .reports=kRepT1, .reports_count=sizeof(kRepT1)/sizeof(kRepT1[0]),
};

extern const PreparedDefinition kDef_Sensor_Unit_TP1_Z{
    .zigbee_models=kModelsTP1, .zigbee_models_count=sizeof(kModelsTP1)/sizeof(kModelsTP1[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="Sensor Unit TP1 Z", .vendor="AsteroID",
    .meta=nullptr, .exposes=kExpTP1, .exposes_count=sizeof(kExpTP1)/sizeof(kExpTP1[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFzTP1, .from_zigbee_count=sizeof(kFzTP1)/sizeof(kFzTP1[0]),
    .to_zigbee=kTzTP1, .to_zigbee_count=sizeof(kTzTP1)/sizeof(kTzTP1[0]),
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBindTP1, .bindings_count=sizeof(kBindTP1)/sizeof(kBindTP1[0]),
    .reports=kRepTP1, .reports_count=sizeof(kRepTP1)/sizeof(kRepTP1[0]),
    .endpoint_map=kEndpointsTP1, .endpoint_map_count=sizeof(kEndpointsTP1)/sizeof(kEndpointsTP1[0]),
    .endpoint_skip_keys=kSkipTP1, .endpoint_skip_keys_count=sizeof(kSkipTP1)/sizeof(kSkipTP1[0]),
};

}  // namespace zhc::devices::asteroid
