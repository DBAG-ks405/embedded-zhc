// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: Efekta EFEKTA_TH_DUO_Max / EFEKTA_TH_DUO_Max_LR (z2m v26.139.0) — internal and external
// temperature + humidity sensors on AA batteries; the LR adds tx_radio_power 4 / 19 dBm.
// Before this def both models fell to EFEKTA_TH_DUO by substring (no second probe, no offsets).
// z2m deviceEndpoints {1, 2}: temperature, humidity, dew_point / air_enthalpy / vpd (int16 / 100),
// temperature_offset (0x0210, int16 / 10) and humidity_offset (0x0210 on msRelativeHumidity) are
// declared per sensor (`_1` / `_2`). The thresholds, switching_temperature_sensor /
// switching_humidity_sensor (0x0229), battery % + voltage (3600 / 21600 / 1), uptime (genTime,
// hours) and the genPowerCfg settings are device-level and stay bare through the skip list.
// Not ported: identify.
// z2m-source: efekta.ts #EFEKTA_TH_DUO_Max, #EFEKTA_TH_DUO_Max_LR.
#include "definitions/efekta/_shared.hpp"

namespace zhc::devices::efekta {
namespace {

constexpr ZclAttrRow kTempExtraRows[] = {
    { 0x0210, "temperature_offset", 10 },
    { 0x0229, "switching_temperature_sensor", 1, nullptr, 0, kZclAttrFlagBool },
};
constexpr ZclAttrMap kTempExtraMap{ kTempExtraRows, sizeof(kTempExtraRows) / sizeof(kTempExtraRows[0]) };
constexpr FzConverter kFzTempExtra = zcl_attr_fz("msTemperatureMeasurement", &kTempExtraMap);
constexpr ZclAttrRow kHumExtraRows[] = {
    { 0x0210, "humidity_offset" },
    { 0x0229, "switching_humidity_sensor", 1, nullptr, 0, kZclAttrFlagBool },
};
constexpr ZclAttrMap kHumExtraMap{ kHumExtraRows, sizeof(kHumExtraRows) / sizeof(kHumExtraRows[0]) };
constexpr FzConverter kFzHumExtra = zcl_attr_fz("msRelativeHumidity", &kHumExtraMap);

constexpr ZclWriteSpec kTempOffsetSpec{ "temperature_offset", 0x0210, 0x29, 0, nullptr, 0, 0, 10, -500, 500 };
constexpr ZclWriteSpec kHumOffsetSpec{ "humidity_offset", 0x0210, 0x29, 0, nullptr, 0 };
constexpr ZclWriteSpec kSwitchTempSpec{ "switching_temperature_sensor", 0x0229, 0x10, 0, kOnOffWords,
                                        kOnOffWordsCount };
constexpr ZclWriteSpec kSwitchHumSpec{ "switching_humidity_sensor", 0x0229, 0x10, 0, kOnOffWords, kOnOffWordsCount };
constexpr TzConverter kTzTempOffset = zcl_write_tz("msTemperatureMeasurement", 0x0402, &kTempOffsetSpec);
constexpr TzConverter kTzHumOffset = zcl_write_tz("msRelativeHumidity", 0x0405, &kHumOffsetSpec);
constexpr TzConverter kTzSwitchTemp = zcl_write_tz("msTemperatureMeasurement", 0x0402, &kSwitchTempSpec);
constexpr TzConverter kTzSwitchHum = zcl_write_tz("msRelativeHumidity", 0x0405, &kSwitchHumSpec);

const FzConverter* const kFz[] = {
    &::zhc::generic::kFzTemperature, &::zhc::generic::kFzHumidity, &::zhc::generic::kFzBattery, &kFzDerived,
    &kFzTempExtra, &kFzHumExtra, &kFzTempControls, &kFzHumControls, &kFzPowerCfgSettings, &kFzUptimeHours,
};
const FzConverter* const kFzLR[] = {
    &::zhc::generic::kFzTemperature, &::zhc::generic::kFzHumidity, &::zhc::generic::kFzBattery, &kFzDerived,
    &kFzTempExtra, &kFzHumExtra, &kFzTempControls, &kFzHumControls, &kFzPowerCfgSettings, &kFzUptimeHours,
    &kFzTx4and19,
};
const TzConverter* const kTz[] = {
    &kTzTempOffset, &kTzHumOffset, &kTzSwitchTemp, &kTzSwitchHum, &kTzEnableTemp, &kTzInvertTemp, &kTzHighTemp,
    &kTzLowTemp, &kTzEnableHum, &kTzInvertHum, &kTzHighHum, &kTzLowHum, &kTzReadingInterval, &kTzSmartSleep,
    &kTzConfigReport, &kTzComparison,
};
const TzConverter* const kTzLR[] = {
    &kTzTempOffset, &kTzHumOffset, &kTzSwitchTemp, &kTzSwitchHum, &kTzEnableTemp, &kTzInvertTemp, &kTzHighTemp,
    &kTzLowTemp, &kTzEnableHum, &kTzInvertHum, &kTzHighHum, &kTzLowHum, &kTzReadingInterval, &kTzSmartSleep,
    &kTzConfigReport, &kTzComparison, &kTzTx4and19,
};

#define EFEKTA_DUO_SENSOR(N)                                                                                    \
    {"temperature_" N, ExposeType::Numeric, Access::State, "°C", nullptr, nullptr, 0},                         \
    {"humidity_" N, ExposeType::Numeric, Access::State, "%", nullptr, nullptr, 0},                             \
    {"dew_point_" N, ExposeType::Numeric, Access::State, "°C", "Dew point", nullptr, 0},                       \
    {"air_enthalpy_" N, ExposeType::Numeric, Access::State, "kJ/kg", "Air enthalpy", nullptr, 0},              \
    {"vpd_" N, ExposeType::Numeric, Access::State, "kPa", "Vapor pressure deficit", nullptr, 0},               \
    {"temperature_offset_" N, ExposeType::Numeric, Access::StateSet, "°C", "Temperature offset", nullptr, 0,   \
     ExposeCategory::Config, -50, 50, 0},                                                                       \
    {"humidity_offset_" N, ExposeType::Numeric, Access::StateSet, "%", "Humidity offset", nullptr, 0,          \
     ExposeCategory::Config, -50, 50, 0}
#define EFEKTA_DUO_EXPOSES                                                                                      \
    EFEKTA_DUO_SENSOR("1"), EFEKTA_DUO_SENSOR("2"),                                                             \
    {"battery", ExposeType::Numeric, Access::State, "%", nullptr, nullptr, 0},                                 \
    {"voltage", ExposeType::Numeric, Access::State, "mV", nullptr, nullptr, 0},                                \
    {"battery_low", ExposeType::Binary, Access::State, nullptr, nullptr, nullptr, 0},                          \
    {"reading_interval", ExposeType::Numeric, Access::StateSet, "sec", "Sensor reading interval", nullptr, 0,  \
     ExposeCategory::Config, 10, 360, 0},                                                                       \
    {"smart_sleep", ExposeType::Binary, Access::StateSet, nullptr, "Smart sleep", nullptr, 0,                  \
     ExposeCategory::Config},                                                                                   \
    {"uptime", ExposeType::Numeric, Access::State, "Hours", "Uptime", nullptr, 0, ExposeCategory::Diagnostic}, \
    {"config_report_enable", ExposeType::Binary, Access::StateSet, nullptr, "Enable reporting config",         \
     nullptr, 0, ExposeCategory::Config},                                                                       \
    {"comparison_previous_data", ExposeType::Binary, Access::StateSet, nullptr,                                \
     "Report only changed values", nullptr, 0, ExposeCategory::Config},                                        \
    {"enable_temperature", ExposeType::Binary, Access::StateSet, nullptr, "Enable temperature control",        \
     nullptr, 0, ExposeCategory::Config},                                                                       \
    {"switching_temperature_sensor", ExposeType::Binary, Access::StateSet, nullptr,                            \
     "Temperature sensor used for control", nullptr, 0, ExposeCategory::Config},                               \
    {"invert_logic_temperature", ExposeType::Binary, Access::StateSet, nullptr,                                \
     "Invert temperature control logic", nullptr, 0, ExposeCategory::Config},                                  \
    {"high_temperature", ExposeType::Numeric, Access::StateSet, "°C", "High temperature threshold", nullptr, 0, \
     ExposeCategory::Config, -40, 90, 0},                                                                       \
    {"low_temperature", ExposeType::Numeric, Access::StateSet, "°C", "Low temperature threshold", nullptr, 0,  \
     ExposeCategory::Config, -40, 90, 0},                                                                       \
    {"enable_humidity", ExposeType::Binary, Access::StateSet, nullptr, "Enable humidity control", nullptr, 0,  \
     ExposeCategory::Config},                                                                                   \
    {"switching_humidity_sensor", ExposeType::Binary, Access::StateSet, nullptr,                               \
     "Humidity sensor used for control", nullptr, 0, ExposeCategory::Config},                                  \
    {"invert_logic_humidity", ExposeType::Binary, Access::StateSet, nullptr, "Invert humidity control logic",  \
     nullptr, 0, ExposeCategory::Config},                                                                       \
    {"high_humidity", ExposeType::Numeric, Access::StateSet, "%", "High humidity threshold", nullptr, 0,       \
     ExposeCategory::Config, 0, 99, 0},                                                                         \
    {"low_humidity", ExposeType::Numeric, Access::StateSet, "%", "Low humidity threshold", nullptr, 0,         \
     ExposeCategory::Config, 0, 99, 0}

constexpr Expose kExp[] = { EFEKTA_DUO_EXPOSES };
constexpr Expose kExpLR[] = {
    EFEKTA_DUO_EXPOSES,
    {"tx_radio_power", ExposeType::Enum, Access::StateSet, "dBm", "Transmit power", kTx4and19Labels,
     sizeof(kTx4and19Labels) / sizeof(kTx4and19Labels[0]), ExposeCategory::Config},
};
#undef EFEKTA_DUO_EXPOSES
#undef EFEKTA_DUO_SENSOR

constexpr ::zhc::EndpointLabel kEndpoints[] = { {"1", 1}, {"2", 2} };
// Device-level keys (no endpointNames upstream): bare from either endpoint.
constexpr const char* kSkip[] = {
    "enable_temperature", "switching_temperature_sensor", "invert_logic_temperature", "high_temperature",
    "low_temperature", "enable_humidity", "switching_humidity_sensor", "invert_logic_humidity", "high_humidity",
    "low_humidity", "reading_interval", "smart_sleep", "uptime", "config_report_enable",
    "comparison_previous_data", "tx_radio_power",
};
constexpr BindingSpec kBind[] = { {1, 0x0001}, {1, 0x0402}, {1, 0x0405}, {2, 0x0402}, {2, 0x0405} };
constexpr ReportingSpec kRep[] = {
    {1, 0x0402, 0x0000, 0x29, 30, 1800, 10, 0},
    {1, 0x0405, 0x0000, 0x21, 30, 1800, 10, 0},
    {2, 0x0402, 0x0000, 0x29, 30, 1800, 10, 0},
    {2, 0x0405, 0x0000, 0x21, 30, 1800, 10, 0},
    {1, 0x0001, 0x0021, 0x20, 3600, 21600, 1, 0},
    {1, 0x0001, 0x0020, 0x20, 3600, 21600, 1, 0},
};
constexpr const char* kModels[] = { "EFEKTA_TH_DUO_Max" };
constexpr const char* kModelsLR[] = { "EFEKTA_TH_DUO_Max_LR" };

}  // namespace

extern const PreparedDefinition kDef_EFEKTA_TH_DUO_Max{
    .zigbee_models=kModels, .zigbee_models_count=sizeof(kModels)/sizeof(kModels[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="EFEKTA_TH_DUO_Max", .vendor="Efekta",
    .meta=nullptr, .exposes=kExp, .exposes_count=sizeof(kExp)/sizeof(kExp[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBind, .bindings_count=sizeof(kBind)/sizeof(kBind[0]),
    .reports=kRep, .reports_count=sizeof(kRep)/sizeof(kRep[0]),
    .endpoint_map=kEndpoints, .endpoint_map_count=sizeof(kEndpoints)/sizeof(kEndpoints[0]),
    .endpoint_skip_keys=kSkip, .endpoint_skip_keys_count=sizeof(kSkip)/sizeof(kSkip[0]),
};

extern const PreparedDefinition kDef_EFEKTA_TH_DUO_Max_LR{
    .zigbee_models=kModelsLR, .zigbee_models_count=sizeof(kModelsLR)/sizeof(kModelsLR[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="EFEKTA_TH_DUO_Max_LR", .vendor="Efekta",
    .meta=nullptr, .exposes=kExpLR, .exposes_count=sizeof(kExpLR)/sizeof(kExpLR[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFzLR, .from_zigbee_count=sizeof(kFzLR)/sizeof(kFzLR[0]),
    .to_zigbee=kTzLR, .to_zigbee_count=sizeof(kTzLR)/sizeof(kTzLR[0]),
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBind, .bindings_count=sizeof(kBind)/sizeof(kBind[0]),
    .reports=kRep, .reports_count=sizeof(kRep)/sizeof(kRep[0]),
    .endpoint_map=kEndpoints, .endpoint_map_count=sizeof(kEndpoints)/sizeof(kEndpoints[0]),
    .endpoint_skip_keys=kSkip, .endpoint_skip_keys_count=sizeof(kSkip)/sizeof(kSkip[0]),
};

}  // namespace zhc::devices::efekta
