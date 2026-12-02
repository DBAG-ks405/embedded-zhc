// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: Efekta EFEKTA_TH_Max / EFEKTA_TH_Max_LR (new in z2m v26.139.0) — temperature and humidity
// sensor on AA batteries; the LR adds a signal amplifier (tx_radio_power 4 / 19 dBm instead of 0 / 4).
// Single endpoint: temperature + humidity (reporting 30 / 1800 / 10), absolute_humidity 0x0342 and
// dew_point / air_enthalpy / vpd (int16 / 100) on msTemperatureMeasurement, battery % + voltage
// (3600 / 21600 / 1), uptime (genTime, hours) and the shared EFEKTA settings (efekta/_shared.hpp).
// Not ported: identify.
// z2m-source: efekta.ts #EFEKTA_TH_Max, #EFEKTA_TH_Max_LR.
#include "definitions/efekta/_shared.hpp"

namespace zhc::devices::efekta {
namespace {

constexpr ZclAttrRow kAbsHumRows[] = { { 0x0342, "absolute_humidity", 100 } };
constexpr ZclAttrMap kAbsHumMap{ kAbsHumRows, sizeof(kAbsHumRows) / sizeof(kAbsHumRows[0]) };
constexpr FzConverter kFzAbsHum = zcl_attr_fz("msTemperatureMeasurement", &kAbsHumMap);

const FzConverter* const kFz[] = {
    &::zhc::generic::kFzTemperature, &::zhc::generic::kFzHumidity, &::zhc::generic::kFzBattery,
    &kFzDerived, &kFzAbsHum, &kFzPowerCfgSettings, &kFzTx0and4, &kFzUptimeHours, &kFzTempControls,
    &kFzHumControls,
};
const FzConverter* const kFzLR[] = {
    &::zhc::generic::kFzTemperature, &::zhc::generic::kFzHumidity, &::zhc::generic::kFzBattery,
    &kFzDerived, &kFzAbsHum, &kFzPowerCfgSettings, &kFzTx4and19, &kFzUptimeHours, &kFzTempControls,
    &kFzHumControls,
};
const TzConverter* const kTz[] = {
    &kTzReadingInterval, &kTzSmartSleep, &kTzTx0and4, &kTzConfigReport, &kTzComparison, &kTzEnableTemp,
    &kTzInvertTemp, &kTzHighTemp, &kTzLowTemp, &kTzEnableHum, &kTzInvertHum, &kTzHighHum, &kTzLowHum,
};
const TzConverter* const kTzLR[] = {
    &kTzReadingInterval, &kTzSmartSleep, &kTzTx4and19, &kTzConfigReport, &kTzComparison, &kTzEnableTemp,
    &kTzInvertTemp, &kTzHighTemp, &kTzLowTemp, &kTzEnableHum, &kTzInvertHum, &kTzHighHum, &kTzLowHum,
};

#define EFEKTA_TH_MAX_EXPOSES(TX_LABELS)                                                                        \
    {"temperature", ExposeType::Numeric, Access::State, "°C", nullptr, nullptr, 0},                            \
    {"humidity", ExposeType::Numeric, Access::State, "%", nullptr, nullptr, 0},                                \
    {"absolute_humidity", ExposeType::Numeric, Access::State, "%", "Absolute humidity", nullptr, 0},       \
    {"dew_point", ExposeType::Numeric, Access::State, "°C", "Dew point", nullptr, 0},                          \
    {"air_enthalpy", ExposeType::Numeric, Access::State, "kJ/kg", "Air enthalpy", nullptr, 0},                 \
    {"vpd", ExposeType::Numeric, Access::State, "kPa", "Vapor pressure deficit", nullptr, 0},                  \
    {"battery", ExposeType::Numeric, Access::State, "%", nullptr, nullptr, 0},                                 \
    {"voltage", ExposeType::Numeric, Access::State, "mV", nullptr, nullptr, 0},                                \
    {"battery_low", ExposeType::Binary, Access::State, nullptr, nullptr, nullptr, 0},                          \
    {"reading_interval", ExposeType::Numeric, Access::StateSet, "sec", "Sensor reading interval", nullptr, 0,    \
     ExposeCategory::Config, 10, 360, 0},                                                                       \
    {"smart_sleep", ExposeType::Binary, Access::StateSet, nullptr, "Smart sleep", nullptr, 0,                  \
     ExposeCategory::Config},                                                                                   \
    {"tx_radio_power", ExposeType::Enum, Access::StateSet, "dBm", "Transmit power", TX_LABELS, sizeof(TX_LABELS) / sizeof(TX_LABELS[0]),             \
     ExposeCategory::Config},                                                                                   \
    {"uptime", ExposeType::Numeric, Access::State, "Hours", "Uptime", nullptr, 0, ExposeCategory::Diagnostic},    \
    {"config_report_enable", ExposeType::Binary, Access::StateSet, nullptr, "Enable reporting config",         \
     nullptr, 0, ExposeCategory::Config},                                                                       \
    {"comparison_previous_data", ExposeType::Binary, Access::StateSet, nullptr,                                \
     "Report only changed values", nullptr, 0, ExposeCategory::Config},                                        \
    {"enable_temperature", ExposeType::Binary, Access::StateSet, nullptr, "Enable temperature control",        \
     nullptr, 0, ExposeCategory::Config},                                                                       \
    {"invert_logic_temperature", ExposeType::Binary, Access::StateSet, nullptr,                                \
     "Invert temperature control logic", nullptr, 0, ExposeCategory::Config},                                  \
    {"high_temperature", ExposeType::Numeric, Access::StateSet, "°C", "High temperature threshold", nullptr, 0, \
     ExposeCategory::Config, -40, 90, 0},                                                                       \
    {"low_temperature", ExposeType::Numeric, Access::StateSet, "°C", "Low temperature threshold", nullptr, 0,  \
     ExposeCategory::Config, -40, 90, 0},                                                                       \
    {"enable_humidity", ExposeType::Binary, Access::StateSet, nullptr, "Enable humidity control", nullptr, 0,  \
     ExposeCategory::Config},                                                                                   \
    {"invert_logic_humidity", ExposeType::Binary, Access::StateSet, nullptr, "Invert humidity control logic",  \
     nullptr, 0, ExposeCategory::Config},                                                                       \
    {"high_humidity", ExposeType::Numeric, Access::StateSet, "%", "High humidity threshold", nullptr, 0,       \
     ExposeCategory::Config, 0, 99, 0},                                                                         \
    {"low_humidity", ExposeType::Numeric, Access::StateSet, "%", "Low humidity threshold", nullptr, 0,         \
     ExposeCategory::Config, 0, 99, 0}

constexpr Expose kExp[] = { EFEKTA_TH_MAX_EXPOSES(kTx0and4Labels) };
constexpr Expose kExpLR[] = { EFEKTA_TH_MAX_EXPOSES(kTx4and19Labels) };
#undef EFEKTA_TH_MAX_EXPOSES

constexpr BindingSpec kBind[] = { {1, 0x0001}, {1, 0x0402}, {1, 0x0405} };
constexpr ReportingSpec kRep[] = {
    {1, 0x0402, 0x0000, 0x29, 30, 1800, 10, 0},
    {1, 0x0405, 0x0000, 0x21, 30, 1800, 10, 0},
    {1, 0x0001, 0x0021, 0x20, 3600, 21600, 1, 0},
    {1, 0x0001, 0x0020, 0x20, 3600, 21600, 1, 0},
};
constexpr const char* kModels[] = { "EFEKTA_TH_Max" };
constexpr const char* kModelsLR[] = { "EFEKTA_TH_Max_LR" };

}  // namespace

extern const PreparedDefinition kDef_EFEKTA_TH_Max{
    .zigbee_models=kModels, .zigbee_models_count=sizeof(kModels)/sizeof(kModels[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="EFEKTA_TH_Max", .vendor="Efekta",
    .meta=nullptr, .exposes=kExp, .exposes_count=sizeof(kExp)/sizeof(kExp[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBind, .bindings_count=sizeof(kBind)/sizeof(kBind[0]),
    .reports=kRep, .reports_count=sizeof(kRep)/sizeof(kRep[0]),
};

extern const PreparedDefinition kDef_EFEKTA_TH_Max_LR{
    .zigbee_models=kModelsLR, .zigbee_models_count=sizeof(kModelsLR)/sizeof(kModelsLR[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="EFEKTA_TH_Max_LR", .vendor="Efekta",
    .meta=nullptr, .exposes=kExpLR, .exposes_count=sizeof(kExpLR)/sizeof(kExpLR[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFzLR, .from_zigbee_count=sizeof(kFzLR)/sizeof(kFzLR[0]),
    .to_zigbee=kTzLR, .to_zigbee_count=sizeof(kTzLR)/sizeof(kTzLR[0]),
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBind, .bindings_count=sizeof(kBind)/sizeof(kBind[0]),
    .reports=kRep, .reports_count=sizeof(kRep)/sizeof(kRep[0]),
};

}  // namespace zhc::devices::efekta
