// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
#pragma once

// Settings shared by the EFEKTA battery sensors new in z2m v26.139.0 (TH_Max, T2_v3, TH_Combo,
// TH_DUO_Max and their LR twins), all m.numeric / m.binary / m.enumLookup on standard clusters
// without a manufacturer code:
//   genPowerCfg 0x0201 reading_interval (u16 s), 0x0216 smart_sleep, 0x0275 config_report_enable,
//               0x0205 comparison_previous_data (booleans), 0x0236 tx_radio_power (int8 dBm);
//   genTime standardTime (0x0006; 0x0007 is localTime) -> uptime / lifetime;
//   msTemperatureMeasurement 0x0220 enable_temperature, 0x0225 invert_logic_temperature (booleans),
//               0x0221 / 0x0222 high_ / low_temperature (int16 °C), 0x0520 resolution (u8 bits),
//               0x0341 dew_point, 0x0343 air_enthalpy, 0x0340 vpd (int16 / 100);
//   msRelativeHumidity: the same four controls for humidity (int16 %).
// Booleans decode to Bool and take ON / OFF or a bool. Keys are bare: an endpoint_map def
// suffixes the per-endpoint ones and skip-lists the device-level ones.
#include "definitions/_generic/_shared.hpp"

namespace zhc::devices::efekta {

using ::zhc::generic::kZclAttrFlagBool;
using ::zhc::generic::ZclAttrMap;
using ::zhc::generic::ZclAttrRow;
using ::zhc::generic::ZclWriteLookup;
using ::zhc::generic::ZclWriteSpec;
using ::zhc::generic::zcl_attr_fz;
using ::zhc::generic::zcl_write_tz;

inline constexpr ZclWriteLookup kOnOffWords[] = { {"ON", 1}, {"OFF", 0} };
inline constexpr std::uint8_t kOnOffWordsCount = sizeof(kOnOffWords) / sizeof(kOnOffWords[0]);
inline constexpr ZclWriteLookup kTx0and4[] = { {"0dbm", 0}, {"4dbm", 4} };
inline constexpr ZclWriteLookup kTx4and19[] = { {"4dbm", 4}, {"19dbm", 19} };
inline constexpr ZclWriteLookup kResolutions[] = { {"9 bit", 9}, {"10 bit", 10}, {"11 bit", 11}, {"12 bit", 12} };
inline constexpr const char* kTx0and4Labels[] = { "0dbm", "4dbm" };
inline constexpr const char* kTx4and19Labels[] = { "4dbm", "19dbm" };
inline constexpr const char* kResolutionLabels[] = { "9 bit", "10 bit", "11 bit", "12 bit" };

// genPowerCfg device settings.
inline constexpr ZclAttrRow kPowerCfgRows[] = {
    { 0x0201, "reading_interval" },
    { 0x0216, "smart_sleep", 1, nullptr, 0, kZclAttrFlagBool },
    { 0x0275, "config_report_enable", 1, nullptr, 0, kZclAttrFlagBool },
    { 0x0205, "comparison_previous_data", 1, nullptr, 0, kZclAttrFlagBool },
};
inline constexpr ZclAttrMap kPowerCfgMap{ kPowerCfgRows, sizeof(kPowerCfgRows) / sizeof(kPowerCfgRows[0]) };
inline constexpr FzConverter kFzPowerCfgSettings = zcl_attr_fz("genPowerCfg", &kPowerCfgMap);

inline constexpr ZclAttrRow kTx0and4Rows[] = {
    { 0x0236, "tx_radio_power", 1, kTx0and4, sizeof(kTx0and4) / sizeof(kTx0and4[0]) } };
inline constexpr ZclAttrMap kTx0and4Map{ kTx0and4Rows, sizeof(kTx0and4Rows) / sizeof(kTx0and4Rows[0]) };
inline constexpr FzConverter kFzTx0and4 = zcl_attr_fz("genPowerCfg", &kTx0and4Map);
inline constexpr ZclAttrRow kTx4and19Rows[] = {
    { 0x0236, "tx_radio_power", 1, kTx4and19, sizeof(kTx4and19) / sizeof(kTx4and19[0]) } };
inline constexpr ZclAttrMap kTx4and19Map{ kTx4and19Rows, sizeof(kTx4and19Rows) / sizeof(kTx4and19Rows[0]) };
inline constexpr FzConverter kFzTx4and19 = zcl_attr_fz("genPowerCfg", &kTx4and19Map);

// genTime standardTime (0x0006, u32 s): z2m `scale: 3600` -> hours, or the raw count.
inline constexpr ZclAttrRow kUptimeHoursRows[] = { { 0x0006, "uptime", 3600 } };
inline constexpr ZclAttrMap kUptimeHoursMap{ kUptimeHoursRows, sizeof(kUptimeHoursRows) / sizeof(kUptimeHoursRows[0]) };
inline constexpr FzConverter kFzUptimeHours = zcl_attr_fz("genTime", &kUptimeHoursMap);

// msTemperatureMeasurement / msRelativeHumidity threshold controls.
inline constexpr ZclAttrRow kTempControlRows[] = {
    { 0x0220, "enable_temperature", 1, nullptr, 0, kZclAttrFlagBool },
    { 0x0225, "invert_logic_temperature", 1, nullptr, 0, kZclAttrFlagBool },
    { 0x0221, "high_temperature" },
    { 0x0222, "low_temperature" },
};
inline constexpr ZclAttrMap kTempControlMap{ kTempControlRows, sizeof(kTempControlRows) / sizeof(kTempControlRows[0]) };
inline constexpr FzConverter kFzTempControls = zcl_attr_fz("msTemperatureMeasurement", &kTempControlMap);
inline constexpr ZclAttrRow kHumControlRows[] = {
    { 0x0220, "enable_humidity", 1, nullptr, 0, kZclAttrFlagBool },
    { 0x0225, "invert_logic_humidity", 1, nullptr, 0, kZclAttrFlagBool },
    { 0x0221, "high_humidity" },
    { 0x0222, "low_humidity" },
};
inline constexpr ZclAttrMap kHumControlMap{ kHumControlRows, sizeof(kHumControlRows) / sizeof(kHumControlRows[0]) };
inline constexpr FzConverter kFzHumControls = zcl_attr_fz("msRelativeHumidity", &kHumControlMap);

// Values the device derives from temperature and humidity.
inline constexpr ZclAttrRow kDerivedRows[] = {
    { 0x0341, "dew_point", 100 }, { 0x0343, "air_enthalpy", 100 }, { 0x0340, "vpd", 100 },
};
inline constexpr ZclAttrMap kDerivedMap{ kDerivedRows, sizeof(kDerivedRows) / sizeof(kDerivedRows[0]) };
inline constexpr FzConverter kFzDerived = zcl_attr_fz("msTemperatureMeasurement", &kDerivedMap);

inline constexpr ZclAttrRow kResolutionRows[] = {
    { 0x0520, "resolution", 1, kResolutions, sizeof(kResolutions) / sizeof(kResolutions[0]) } };
inline constexpr ZclAttrMap kResolutionMap{ kResolutionRows, sizeof(kResolutionRows) / sizeof(kResolutionRows[0]) };

// Writes (the dispatcher's endpoint suffix is stripped before these see the key).
inline constexpr ZclWriteSpec kReadingIntervalSpec{ "reading_interval", 0x0201, 0x21, 0, nullptr, 0 };
inline constexpr ZclWriteSpec kSmartSleepSpec{ "smart_sleep", 0x0216, 0x10, 0, kOnOffWords, kOnOffWordsCount };
inline constexpr ZclWriteSpec kConfigReportSpec{ "config_report_enable", 0x0275, 0x10, 0, kOnOffWords, kOnOffWordsCount };
inline constexpr ZclWriteSpec kComparisonSpec{ "comparison_previous_data", 0x0205, 0x10, 0, kOnOffWords,
                                               kOnOffWordsCount };
inline constexpr ZclWriteSpec kTx0and4Spec{ "tx_radio_power", 0x0236, 0x28, 0, kTx0and4,
                                            sizeof(kTx0and4) / sizeof(kTx0and4[0]) };
inline constexpr ZclWriteSpec kTx4and19Spec{ "tx_radio_power", 0x0236, 0x28, 0, kTx4and19,
                                             sizeof(kTx4and19) / sizeof(kTx4and19[0]) };
inline constexpr ZclWriteSpec kEnableTempSpec{ "enable_temperature", 0x0220, 0x10, 0, kOnOffWords, kOnOffWordsCount };
inline constexpr ZclWriteSpec kInvertTempSpec{ "invert_logic_temperature", 0x0225, 0x10, 0, kOnOffWords,
                                               kOnOffWordsCount };
inline constexpr ZclWriteSpec kHighTempSpec{ "high_temperature", 0x0221, 0x29, 0, nullptr, 0 };
inline constexpr ZclWriteSpec kLowTempSpec{ "low_temperature", 0x0222, 0x29, 0, nullptr, 0 };
inline constexpr ZclWriteSpec kEnableHumSpec{ "enable_humidity", 0x0220, 0x10, 0, kOnOffWords, kOnOffWordsCount };
inline constexpr ZclWriteSpec kInvertHumSpec{ "invert_logic_humidity", 0x0225, 0x10, 0, kOnOffWords,
                                              kOnOffWordsCount };
inline constexpr ZclWriteSpec kHighHumSpec{ "high_humidity", 0x0221, 0x29, 0, nullptr, 0 };
inline constexpr ZclWriteSpec kLowHumSpec{ "low_humidity", 0x0222, 0x29, 0, nullptr, 0 };
inline constexpr ZclWriteSpec kResolutionSpec{ "resolution", 0x0520, 0x20, 0, kResolutions,
                                               sizeof(kResolutions) / sizeof(kResolutions[0]) };

inline constexpr TzConverter kTzReadingInterval = zcl_write_tz("genPowerCfg", 0x0001, &kReadingIntervalSpec);
inline constexpr TzConverter kTzSmartSleep = zcl_write_tz("genPowerCfg", 0x0001, &kSmartSleepSpec);
inline constexpr TzConverter kTzConfigReport = zcl_write_tz("genPowerCfg", 0x0001, &kConfigReportSpec);
inline constexpr TzConverter kTzComparison = zcl_write_tz("genPowerCfg", 0x0001, &kComparisonSpec);
inline constexpr TzConverter kTzTx0and4 = zcl_write_tz("genPowerCfg", 0x0001, &kTx0and4Spec);
inline constexpr TzConverter kTzTx4and19 = zcl_write_tz("genPowerCfg", 0x0001, &kTx4and19Spec);
inline constexpr TzConverter kTzEnableTemp = zcl_write_tz("msTemperatureMeasurement", 0x0402, &kEnableTempSpec);
inline constexpr TzConverter kTzInvertTemp = zcl_write_tz("msTemperatureMeasurement", 0x0402, &kInvertTempSpec);
inline constexpr TzConverter kTzHighTemp = zcl_write_tz("msTemperatureMeasurement", 0x0402, &kHighTempSpec);
inline constexpr TzConverter kTzLowTemp = zcl_write_tz("msTemperatureMeasurement", 0x0402, &kLowTempSpec);
inline constexpr TzConverter kTzEnableHum = zcl_write_tz("msRelativeHumidity", 0x0405, &kEnableHumSpec);
inline constexpr TzConverter kTzInvertHum = zcl_write_tz("msRelativeHumidity", 0x0405, &kInvertHumSpec);
inline constexpr TzConverter kTzHighHum = zcl_write_tz("msRelativeHumidity", 0x0405, &kHighHumSpec);
inline constexpr TzConverter kTzLowHum = zcl_write_tz("msRelativeHumidity", 0x0405, &kLowHumSpec);
inline constexpr TzConverter kTzResolution = zcl_write_tz("msTemperatureMeasurement", 0x0402, &kResolutionSpec);

// An FzConverter that only takes frames from `ep` (z2m endpointName on a single endpoint).
constexpr FzConverter on_endpoint(FzConverter c, std::uint8_t ep) {
    c.endpoint = ep;
    return c;
}

}  // namespace zhc::devices::efekta
