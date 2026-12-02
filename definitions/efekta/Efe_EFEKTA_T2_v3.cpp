// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: Efekta EFEKTA_T2_v3 / EFEKTA_T2_v3_LR (new in z2m v26.139.0) — two-probe temperature
// monitor on AA batteries; the LR adds a signal amplifier (tx_radio_power 4 / 19 dBm instead of 0 / 4).
// z2m deviceEndpoints {1, 2}: temperature, resolution (0x0520), enable_temperature,
// invert_logic_temperature and high_ / low_temperature are declared per probe (`_1` / `_2`, by
// source endpoint); battery % (10 / 600 / 1, no voltage), lifetime (genTime, hours) and the
// genPowerCfg settings are device-level and stay bare through the endpoint skip list.
// Not ported: identify.
// z2m-source: efekta.ts #EFEKTA_T2_v3, #EFEKTA_T2_v3_LR.
#include "definitions/efekta/_shared.hpp"

namespace zhc::devices::efekta {
namespace {

constexpr ZclAttrRow kLifetimeRows[] = { { 0x0006, "lifetime", 3600 } };   // genTime standardTime
constexpr ZclAttrMap kLifetimeMap{ kLifetimeRows, sizeof(kLifetimeRows) / sizeof(kLifetimeRows[0]) };
constexpr FzConverter kFzLifetime = zcl_attr_fz("genTime", &kLifetimeMap);
constexpr FzConverter kFzResolution = zcl_attr_fz("msTemperatureMeasurement", &kResolutionMap);

const FzConverter* const kFz[] = {
    &::zhc::generic::kFzTemperature, &::zhc::generic::kFzBattery, &kFzResolution, &kFzTempControls,
    &kFzPowerCfgSettings, &kFzTx0and4, &kFzLifetime,
};
const FzConverter* const kFzLR[] = {
    &::zhc::generic::kFzTemperature, &::zhc::generic::kFzBattery, &kFzResolution, &kFzTempControls,
    &kFzPowerCfgSettings, &kFzTx4and19, &kFzLifetime,
};
const TzConverter* const kTz[] = {
    &kTzResolution, &kTzEnableTemp, &kTzInvertTemp, &kTzHighTemp, &kTzLowTemp, &kTzReadingInterval,
    &kTzSmartSleep, &kTzTx0and4, &kTzConfigReport, &kTzComparison,
};
const TzConverter* const kTzLR[] = {
    &kTzResolution, &kTzEnableTemp, &kTzInvertTemp, &kTzHighTemp, &kTzLowTemp, &kTzReadingInterval,
    &kTzSmartSleep, &kTzTx4and19, &kTzConfigReport, &kTzComparison,
};

#define EFEKTA_T2_PROBE(N)                                                                                      \
    {"temperature_" N, ExposeType::Numeric, Access::State, "°C", "Probe " N " temperature", nullptr, 0},        \
    {"resolution_" N, ExposeType::Enum, Access::StateSet, nullptr, "Probe " N " resolution", kResolutionLabels, \
     sizeof(kResolutionLabels) / sizeof(kResolutionLabels[0]), ExposeCategory::Config},                        \
    {"enable_temperature_" N, ExposeType::Binary, Access::StateSet, nullptr, "Enable temperature control",     \
     nullptr, 0, ExposeCategory::Config},                                                                       \
    {"invert_logic_temperature_" N, ExposeType::Binary, Access::StateSet, nullptr,                             \
     "Invert temperature control logic", nullptr, 0, ExposeCategory::Config},                                  \
    {"high_temperature_" N, ExposeType::Numeric, Access::StateSet, "°C", "High temperature threshold",         \
     nullptr, 0, ExposeCategory::Config, -40, 90, 0},                                                           \
    {"low_temperature_" N, ExposeType::Numeric, Access::StateSet, "°C", "Low temperature threshold", nullptr,  \
     0, ExposeCategory::Config, -40, 90, 0}
#define EFEKTA_T2_EXPOSES(TX_LABELS)                                                                            \
    EFEKTA_T2_PROBE("1"), EFEKTA_T2_PROBE("2"),                                                                 \
    {"battery", ExposeType::Numeric, Access::State, "%", nullptr, nullptr, 0},                                 \
    {"battery_low", ExposeType::Binary, Access::State, nullptr, nullptr, nullptr, 0},                          \
    {"lifetime", ExposeType::Numeric, Access::State, "Hours", "Uptime", nullptr, 0, ExposeCategory::Diagnostic}, \
    {"reading_interval", ExposeType::Numeric, Access::StateSet, "sec", "Sensor reading interval", nullptr, 0,  \
     ExposeCategory::Config, 3, 300, 0},                                                                        \
    {"smart_sleep", ExposeType::Binary, Access::StateSet, nullptr, "Smart sleep", nullptr, 0,                  \
     ExposeCategory::Config},                                                                                   \
    {"tx_radio_power", ExposeType::Enum, Access::StateSet, "dBm", "Transmit power", TX_LABELS,                \
     sizeof(TX_LABELS) / sizeof(TX_LABELS[0]), ExposeCategory::Config},                                        \
    {"config_report_enable", ExposeType::Binary, Access::StateSet, nullptr, "Enable reporting config",         \
     nullptr, 0, ExposeCategory::Config},                                                                       \
    {"comparison_previous_data", ExposeType::Binary, Access::StateSet, nullptr,                                \
     "Report only changed values", nullptr, 0, ExposeCategory::Config}

constexpr Expose kExp[] = { EFEKTA_T2_EXPOSES(kTx0and4Labels) };
constexpr Expose kExpLR[] = { EFEKTA_T2_EXPOSES(kTx4and19Labels) };
#undef EFEKTA_T2_EXPOSES
#undef EFEKTA_T2_PROBE

constexpr ::zhc::EndpointLabel kEndpoints[] = { {"1", 1}, {"2", 2} };
// Device-level keys (no endpointNames upstream): bare from either endpoint.
constexpr const char* kSkip[] = {
    "reading_interval", "smart_sleep", "tx_radio_power", "config_report_enable", "comparison_previous_data",
    "lifetime",
};
constexpr BindingSpec kBind[] = { {1, 0x0001}, {1, 0x0402}, {2, 0x0402} };
constexpr ReportingSpec kRep[] = {
    {1, 0x0402, 0x0000, 0x29, 30, 1800, 10, 0},
    {2, 0x0402, 0x0000, 0x29, 30, 1800, 10, 0},
    {1, 0x0001, 0x0021, 0x20, 10, 600, 1, 0},
};
constexpr const char* kModels[] = { "EFEKTA_T2_v3" };
constexpr const char* kModelsLR[] = { "EFEKTA_T2_v3_LR" };

}  // namespace

extern const PreparedDefinition kDef_EFEKTA_T2_v3{
    .zigbee_models=kModels, .zigbee_models_count=sizeof(kModels)/sizeof(kModels[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="EFEKTA_T2_v3", .vendor="Efekta",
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

extern const PreparedDefinition kDef_EFEKTA_T2_v3_LR{
    .zigbee_models=kModelsLR, .zigbee_models_count=sizeof(kModelsLR)/sizeof(kModelsLR[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="EFEKTA_T2_v3_LR", .vendor="Efekta",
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
