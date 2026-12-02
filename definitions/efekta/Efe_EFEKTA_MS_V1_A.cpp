// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: Efekta EFEKTA_MS_V1_A (new in z2m v26.139.0) — CO2, temperature, humidity, light and
// pressure station. Every reading has `reporting: false` upstream (no binds or reports): the
// device pushes on its own reporting_interval (genBasic 0x0201). Pressure is kPa (scale 10);
// dew_point / air_enthalpy / absolute_humidity / vpd / lux_factor are float32 (0x39) attributes.
// Threshold controls for CO2, light, temperature (scale 10) and humidity on their clusters.
// Not ported: lux_factor write (float32 attribute write; exposed read-only), identify, OTA.
// z2m-source: efekta.ts #EFEKTA_MS_V1_A.
#include "definitions/efekta/_shared.hpp"

namespace zhc::devices::efekta {
namespace {

constexpr ZclAttrRow kBasicRows[] = {
    { 0x0201, "reporting_interval" },
    { 0x0205, "comparison_previous_data", 1, nullptr, 0, kZclAttrFlagBool },
};
constexpr ZclAttrMap kBasicMap{ kBasicRows, sizeof(kBasicRows) / sizeof(kBasicRows[0]) };
constexpr ZclAttrRow kTimeRows[] = { { 0x0006, "lifetime" } };   // genTime standardTime
constexpr ZclAttrMap kTimeMap{ kTimeRows, sizeof(kTimeRows) / sizeof(kTimeRows[0]) };
constexpr ZclAttrRow kTempRows[] = {
    { 0x0450, "dew_point" },
    { 0x0451, "air_enthalpy" },
    { 0x0210, "temperature_offset", 10 },
    { 0x0225, "invert_temperature_control", 1, nullptr, 0, kZclAttrFlagBool },
    { 0x0220, "enable_temperature_control", 1, nullptr, 0, kZclAttrFlagBool },
    { 0x0221, "high_temperature", 10 },
    { 0x0222, "low_temperature", 10 },
};
constexpr ZclAttrMap kTempMap{ kTempRows, sizeof(kTempRows) / sizeof(kTempRows[0]) };
constexpr ZclAttrRow kHumRows[] = {
    { 0x0460, "absolute_humidity" },
    { 0x0210, "humidity_offset" },
    { 0x0225, "invert_humidity_control", 1, nullptr, 0, kZclAttrFlagBool },
    { 0x0220, "enable_humidity_control", 1, nullptr, 0, kZclAttrFlagBool },
    { 0x0221, "high_humidity" },
    { 0x0222, "low_humidity" },
};
constexpr ZclAttrMap kHumMap{ kHumRows, sizeof(kHumRows) / sizeof(kHumRows[0]) };
constexpr ZclAttrRow kPressRows[] = { { 0x0000, "pressure", 10 }, { 0x0461, "vpd" } };
constexpr ZclAttrMap kPressMap{ kPressRows, sizeof(kPressRows) / sizeof(kPressRows[0]) };
constexpr ZclAttrRow kLightRows[] = {
    { 0x0310, "lux_factor" },
    { 0x0225, "invert_illuminance_control", 1, nullptr, 0, kZclAttrFlagBool },
    { 0x0220, "enable_illuminance_control", 1, nullptr, 0, kZclAttrFlagBool },
    { 0x0221, "high_illuminance" },
    { 0x0222, "low_illuminance" },
};
constexpr ZclAttrMap kLightMap{ kLightRows, sizeof(kLightRows) / sizeof(kLightRows[0]) };
constexpr ZclAttrRow kCo2Rows[] = {
    { 0x0202, "forced_recalibration", 1, nullptr, 0, kZclAttrFlagBool },
    { 0x0207, "manual_forced_recalibration" },
    { 0x0402, "automatic_self_calibration", 1, nullptr, 0, kZclAttrFlagBool },
    { 0x0206, "factory_reset_co2", 1, nullptr, 0, kZclAttrFlagBool },
    { 0x0225, "invert_gas", 1, nullptr, 0, kZclAttrFlagBool },
    { 0x0220, "enable_co2_gas", 1, nullptr, 0, kZclAttrFlagBool },
    { 0x0221, "high_co2_gas" },
    { 0x0222, "low_co2_gas" },
};
constexpr ZclAttrMap kCo2Map{ kCo2Rows, sizeof(kCo2Rows) / sizeof(kCo2Rows[0]) };

constexpr FzConverter kFzBasic = zcl_attr_fz("genBasic", &kBasicMap);
constexpr FzConverter kFzTime = zcl_attr_fz("genTime", &kTimeMap);
constexpr FzConverter kFzTemp = zcl_attr_fz("msTemperatureMeasurement", &kTempMap);
constexpr FzConverter kFzHum = zcl_attr_fz("msRelativeHumidity", &kHumMap);
constexpr FzConverter kFzPress = zcl_attr_fz("msPressureMeasurement", &kPressMap);
constexpr FzConverter kFzLight = zcl_attr_fz("msIlluminanceMeasurement", &kLightMap);
constexpr FzConverter kFzCo2 = zcl_attr_fz("msCO2", &kCo2Map);

const FzConverter* const kFz[] = {
    &::zhc::generic::kFzCO2, &::zhc::generic::kFzTemperature, &::zhc::generic::kFzHumidity,
    &::zhc::generic::kFzIlluminance, &kFzBasic, &kFzTime, &kFzTemp, &kFzHum, &kFzPress, &kFzLight, &kFzCo2,
};

// One ZclWriteSpec + TzConverter per writable key: MS_WRITE(key, cluster, cluster_id, attr, type, ...)
// where the tail is the spec's lookup / flags / multiplier / range.
#define MS_WRITE(KEY, CLUSTER, CID, ATTR, TYPE, ...)                                   \
    constexpr ZclWriteSpec kSpec_##KEY{ #KEY, ATTR, TYPE, 0, __VA_ARGS__ };           \
    constexpr TzConverter kTz_##KEY = zcl_write_tz(CLUSTER, CID, &kSpec_##KEY);
#define MS_WRITE_BOOL(KEY, CLUSTER, CID, ATTR) MS_WRITE(KEY, CLUSTER, CID, ATTR, 0x10, kOnOffWords, kOnOffWordsCount)
MS_WRITE(reporting_interval, "genBasic", 0x0000, 0x0201, 0x21, nullptr, 0)
MS_WRITE_BOOL(comparison_previous_data, "genBasic", 0x0000, 0x0205)
MS_WRITE(temperature_offset, "msTemperatureMeasurement", 0x0402, 0x0210, 0x29, nullptr, 0, 0, 10, -500, 500)
MS_WRITE(humidity_offset, "msRelativeHumidity", 0x0405, 0x0210, 0x29, nullptr, 0)
MS_WRITE_BOOL(forced_recalibration, "msCO2", 0x040D, 0x0202)
MS_WRITE(manual_forced_recalibration, "msCO2", 0x040D, 0x0207, 0x21, nullptr, 0)
MS_WRITE_BOOL(automatic_self_calibration, "msCO2", 0x040D, 0x0402)
MS_WRITE_BOOL(factory_reset_co2, "msCO2", 0x040D, 0x0206)
MS_WRITE_BOOL(invert_gas, "msCO2", 0x040D, 0x0225)
MS_WRITE_BOOL(enable_co2_gas, "msCO2", 0x040D, 0x0220)
MS_WRITE(high_co2_gas, "msCO2", 0x040D, 0x0221, 0x21, nullptr, 0)
MS_WRITE(low_co2_gas, "msCO2", 0x040D, 0x0222, 0x21, nullptr, 0)
MS_WRITE_BOOL(invert_illuminance_control, "msIlluminanceMeasurement", 0x0400, 0x0225)
MS_WRITE_BOOL(enable_illuminance_control, "msIlluminanceMeasurement", 0x0400, 0x0220)
MS_WRITE(high_illuminance, "msIlluminanceMeasurement", 0x0400, 0x0221, 0x21, nullptr, 0)
MS_WRITE(low_illuminance, "msIlluminanceMeasurement", 0x0400, 0x0222, 0x21, nullptr, 0)
MS_WRITE_BOOL(invert_temperature_control, "msTemperatureMeasurement", 0x0402, 0x0225)
MS_WRITE_BOOL(enable_temperature_control, "msTemperatureMeasurement", 0x0402, 0x0220)
MS_WRITE(high_temperature, "msTemperatureMeasurement", 0x0402, 0x0221, 0x29, nullptr, 0, 0, 10, -100, 600)
MS_WRITE(low_temperature, "msTemperatureMeasurement", 0x0402, 0x0222, 0x29, nullptr, 0, 0, 10, -100, 600)
MS_WRITE_BOOL(invert_humidity_control, "msRelativeHumidity", 0x0405, 0x0225)
MS_WRITE_BOOL(enable_humidity_control, "msRelativeHumidity", 0x0405, 0x0220)
MS_WRITE(high_humidity, "msRelativeHumidity", 0x0405, 0x0221, 0x21, nullptr, 0)
MS_WRITE(low_humidity, "msRelativeHumidity", 0x0405, 0x0222, 0x21, nullptr, 0)
#undef MS_WRITE_BOOL
#undef MS_WRITE

const TzConverter* const kTz[] = {
    &kTz_reporting_interval, &kTz_comparison_previous_data, &kTz_temperature_offset, &kTz_humidity_offset,
    &kTz_forced_recalibration, &kTz_manual_forced_recalibration, &kTz_automatic_self_calibration,
    &kTz_factory_reset_co2, &kTz_invert_gas, &kTz_enable_co2_gas, &kTz_high_co2_gas, &kTz_low_co2_gas,
    &kTz_invert_illuminance_control, &kTz_enable_illuminance_control, &kTz_high_illuminance,
    &kTz_low_illuminance, &kTz_invert_temperature_control, &kTz_enable_temperature_control,
    &kTz_high_temperature, &kTz_low_temperature, &kTz_invert_humidity_control, &kTz_enable_humidity_control,
    &kTz_high_humidity, &kTz_low_humidity,
};

constexpr auto kCfg = ExposeCategory::Config;
constexpr Expose kExp[] = {
    {"co2", ExposeType::Numeric, Access::State, "ppm", nullptr, nullptr, 0},
    {"temperature", ExposeType::Numeric, Access::State, "°C", nullptr, nullptr, 0},
    {"humidity", ExposeType::Numeric, Access::State, "%", nullptr, nullptr, 0},
    {"illuminance", ExposeType::Numeric, Access::State, "lx", nullptr, nullptr, 0},
    {"pressure", ExposeType::Numeric, Access::State, "kPa", nullptr, nullptr, 0},
    {"dew_point", ExposeType::Numeric, Access::State, "°C", "Dew point", nullptr, 0},
    {"air_enthalpy", ExposeType::Numeric, Access::State, "kJ/kg", "Air enthalpy", nullptr, 0},
    {"absolute_humidity", ExposeType::Numeric, Access::State, "g/m³", "Absolute humidity", nullptr, 0},
    {"vpd", ExposeType::Numeric, Access::State, "kPa", "Vapor pressure deficit", nullptr, 0},
    {"lifetime", ExposeType::Numeric, Access::State, "Hours", "Uptime", nullptr, 0, ExposeCategory::Diagnostic},
    {"reporting_interval", ExposeType::Numeric, Access::StateSet, "sec", "Reporting interval", nullptr, 0, kCfg,
     10, 300, 0},
    {"comparison_previous_data", ExposeType::Binary, Access::StateSet, nullptr, "Report only changed values",
     nullptr, 0, kCfg},
    {"temperature_offset", ExposeType::Numeric, Access::StateSet, "°C", "Temperature offset", nullptr, 0, kCfg,
     -50, 50, 0},
    {"humidity_offset", ExposeType::Numeric, Access::StateSet, "%", "Humidity offset", nullptr, 0, kCfg, -50, 50,
     0},
    {"lux_factor", ExposeType::Numeric, Access::State, nullptr, "Illuminance factor (0.1-30)", nullptr, 0, kCfg},
    {"forced_recalibration", ExposeType::Binary, Access::StateSet, nullptr, "Start FRC (perform if outdoors)",
     nullptr, 0, kCfg},
    {"manual_forced_recalibration", ExposeType::Numeric, Access::StateSet, "ppm", "Manual FRC target", nullptr,
     0, kCfg, 400, 5000, 0},
    {"automatic_self_calibration", ExposeType::Binary, Access::StateSet, nullptr, "Automatic self calibration",
     nullptr, 0, kCfg},
    {"factory_reset_co2", ExposeType::Binary, Access::StateSet, nullptr, "Factory reset CO2 sensor", nullptr, 0,
     kCfg},
    {"invert_gas", ExposeType::Binary, Access::StateSet, nullptr, "Invert CO2 control logic", nullptr, 0, kCfg},
    {"enable_co2_gas", ExposeType::Binary, Access::StateSet, nullptr, "Enable CO2 control", nullptr, 0, kCfg},
    {"high_co2_gas", ExposeType::Numeric, Access::StateSet, "ppm", "High CO2 threshold", nullptr, 0, kCfg, 400,
     5000, 0},
    {"low_co2_gas", ExposeType::Numeric, Access::StateSet, "ppm", "Low CO2 threshold", nullptr, 0, kCfg, 400,
     5000, 0},
    {"invert_illuminance_control", ExposeType::Binary, Access::StateSet, nullptr, "Invert light control logic",
     nullptr, 0, kCfg},
    {"enable_illuminance_control", ExposeType::Binary, Access::StateSet, nullptr, "Enable light control",
     nullptr, 0, kCfg},
    {"high_illuminance", ExposeType::Numeric, Access::StateSet, "raw", "High light threshold", nullptr, 0, kCfg,
     0, 65535, 0},
    {"low_illuminance", ExposeType::Numeric, Access::StateSet, "raw", "Low light threshold", nullptr, 0, kCfg, 0,
     65535, 0},
    {"invert_temperature_control", ExposeType::Binary, Access::StateSet, nullptr,
     "Invert temperature control logic", nullptr, 0, kCfg},
    {"enable_temperature_control", ExposeType::Binary, Access::StateSet, nullptr, "Enable temperature control",
     nullptr, 0, kCfg},
    {"high_temperature", ExposeType::Numeric, Access::StateSet, "°C", "High temperature threshold", nullptr, 0,
     kCfg, -10, 60, 0},
    {"low_temperature", ExposeType::Numeric, Access::StateSet, "°C", "Low temperature threshold", nullptr, 0,
     kCfg, -10, 60, 0},
    {"invert_humidity_control", ExposeType::Binary, Access::StateSet, nullptr, "Invert humidity control logic",
     nullptr, 0, kCfg},
    {"enable_humidity_control", ExposeType::Binary, Access::StateSet, nullptr, "Enable humidity control",
     nullptr, 0, kCfg},
    {"high_humidity", ExposeType::Numeric, Access::StateSet, "%", "High humidity threshold", nullptr, 0, kCfg, 0,
     100, 0},
    {"low_humidity", ExposeType::Numeric, Access::StateSet, "%", "Low humidity threshold", nullptr, 0, kCfg, 0,
     100, 0},
};
constexpr const char* kModels[] = { "EFEKTA_MS_V1_A" };

}  // namespace

extern const PreparedDefinition kDef_EFEKTA_MS_V1_A{
    .zigbee_models=kModels, .zigbee_models_count=sizeof(kModels)/sizeof(kModels[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="EFEKTA_MS_V1_A", .vendor="Efekta",
    .meta=nullptr, .exposes=kExp, .exposes_count=sizeof(kExp)/sizeof(kExp[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr, .on_event=nullptr,
};

}  // namespace zhc::devices::efekta
