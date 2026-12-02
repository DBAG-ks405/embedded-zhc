// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: Heiman H1-E smart temperature and humidity sensor (new in z2m v26.139.0).
// Temperature on endpoint 1, humidity on endpoint 2 (z2m binds and reads both measuredValues).
// Comfort zone on the measurement clusters, Heiman manufacturer code 0x120B: 0xF000 / 0xF001
// comfort_temperature_min / _max (int16 / 100 °C), the same pair for humidity (int16 / 100 %),
// 0xF002 temperature_display_mode (u8 celsius / fahrenheit). heimanClusterSpecial (0xFC90, mfg
// 0x120B): temperature_offset 0x100D, humidity_offset 0x1012 (int16 / 100) and the
// reported_packages / rejoin_count / reboot_count diagnostic counters. Battery % reported 1 h .. MAX.
// Deviation: z2m's H1-E extends carry no m.temperature / m.humidity, so z2m binds and reads the
// measured values but never publishes them; this port publishes temperature and humidity.
// Not ported: identify.
// z2m-source: heiman.ts #H1-E.
#include "definitions/_generic/_shared.hpp"
#include "definitions/heiman/_shared.hpp"

namespace zhc::devices::heiman {
namespace {
using ::zhc::heiman::kHeimanMfgCode;
using ::zhc::generic::ZclAttrMap;
using ::zhc::generic::ZclAttrRow;
using ::zhc::generic::ZclWriteLookup;
using ::zhc::generic::ZclWriteSpec;
using ::zhc::generic::zcl_attr_fz;
using ::zhc::generic::zcl_write_tz;

constexpr ZclWriteLookup kDisplay[] = { {"celsius", 0}, {"fahrenheit", 1} };
constexpr const char* kDisplayLabels[] = { "celsius", "fahrenheit" };
constexpr ZclAttrRow kComfortTempRows[] = {
    { 0xF000, "comfort_temperature_min", 100 },
    { 0xF001, "comfort_temperature_max", 100 },
    { 0xF002, "temperature_display_mode", 1, kDisplay, sizeof(kDisplay) / sizeof(kDisplay[0]) },
};
constexpr ZclAttrMap kComfortTempMap{ kComfortTempRows, sizeof(kComfortTempRows) / sizeof(kComfortTempRows[0]),
                                      kHeimanMfgCode };
constexpr ZclAttrRow kComfortHumRows[] = {
    { 0xF000, "comfort_humidity_min", 100 },
    { 0xF001, "comfort_humidity_max", 100 },
};
constexpr ZclAttrMap kComfortHumMap{ kComfortHumRows, sizeof(kComfortHumRows) / sizeof(kComfortHumRows[0]),
                                     kHeimanMfgCode };
constexpr ZclAttrRow kSpecialRows[] = {
    { 0x100D, "temperature_offset", 100 },
    { 0x1012, "humidity_offset", 100 },
    { 0x001B, "reported_packages" },
    { 0x001A, "rejoin_count" },
    { 0x0019, "reboot_count" },
};
constexpr ZclAttrMap kSpecialMap{ kSpecialRows, sizeof(kSpecialRows) / sizeof(kSpecialRows[0]), kHeimanMfgCode };
constexpr FzConverter kFzComfortTemp = zcl_attr_fz("msTemperatureMeasurement", &kComfortTempMap);
constexpr FzConverter kFzComfortHum = zcl_attr_fz("msRelativeHumidity", &kComfortHumMap);
constexpr FzConverter kFzSpecial = zcl_attr_fz("heimanClusterSpecial", &kSpecialMap);

constexpr ZclWriteSpec kTempMinSpec{ "comfort_temperature_min", 0xF000, 0x29, kHeimanMfgCode, nullptr, 0, 0, 100,
                                     -5000, 12000 };
constexpr ZclWriteSpec kTempMaxSpec{ "comfort_temperature_max", 0xF001, 0x29, kHeimanMfgCode, nullptr, 0, 0, 100,
                                     -5000, 12000 };
constexpr ZclWriteSpec kHumMinSpec{ "comfort_humidity_min", 0xF000, 0x29, kHeimanMfgCode, nullptr, 0, 0, 100, 0,
                                    10000 };
constexpr ZclWriteSpec kHumMaxSpec{ "comfort_humidity_max", 0xF001, 0x29, kHeimanMfgCode, nullptr, 0, 0, 100, 0,
                                    10000 };
constexpr ZclWriteSpec kDisplaySpec{ "temperature_display_mode", 0xF002, 0x20, kHeimanMfgCode, kDisplay,
                                     sizeof(kDisplay) / sizeof(kDisplay[0]) };
constexpr ZclWriteSpec kTempOffsetSpec{ "temperature_offset", 0x100D, 0x29, kHeimanMfgCode, nullptr, 0, 0, 100,
                                        -1500, 1500 };
constexpr ZclWriteSpec kHumOffsetSpec{ "humidity_offset", 0x1012, 0x29, kHeimanMfgCode, nullptr, 0, 0, 100, -1500,
                                       1500 };
constexpr TzConverter kTzTempMin = zcl_write_tz("msTemperatureMeasurement", 0x0402, &kTempMinSpec);
constexpr TzConverter kTzTempMax = zcl_write_tz("msTemperatureMeasurement", 0x0402, &kTempMaxSpec);
// msRelativeHumidity lives on endpoint 2 (z2m determineEndpoint picks it), so these writes go there.
constexpr TzConverter kTzHumMin = zcl_write_tz("msRelativeHumidity", 0x0405, &kHumMinSpec, 2);
constexpr TzConverter kTzHumMax = zcl_write_tz("msRelativeHumidity", 0x0405, &kHumMaxSpec, 2);
constexpr TzConverter kTzDisplay = zcl_write_tz("msTemperatureMeasurement", 0x0402, &kDisplaySpec);
constexpr TzConverter kTzTempOffset = zcl_write_tz("heimanClusterSpecial", 0xFC90, &kTempOffsetSpec);
constexpr TzConverter kTzHumOffset = zcl_write_tz("heimanClusterSpecial", 0xFC90, &kHumOffsetSpec);

const FzConverter* const kFz[] = {
    &::zhc::generic::kFzBattery, &::zhc::generic::kFzTemperature, &::zhc::generic::kFzHumidity,
    &kFzComfortTemp, &kFzComfortHum, &kFzSpecial,
};
const TzConverter* const kTz[] = {
    &kTzTempMin, &kTzTempMax, &kTzHumMin, &kTzHumMax, &kTzDisplay, &kTzTempOffset, &kTzHumOffset,
};
constexpr auto kCfg = ExposeCategory::Config;
constexpr auto kDiag = ExposeCategory::Diagnostic;
constexpr Expose kExp[] = {
    {"battery", ExposeType::Numeric, Access::State, "%", nullptr, nullptr, 0},
    {"temperature", ExposeType::Numeric, Access::State, "°C", nullptr, nullptr, 0},
    {"humidity", ExposeType::Numeric, Access::State, "%", nullptr, nullptr, 0},
    {"comfort_temperature_min", ExposeType::Numeric, Access::StateSet, "°C", "Comfort temperature min", nullptr, 0,
     kCfg, -50, 120, 0},
    {"comfort_temperature_max", ExposeType::Numeric, Access::StateSet, "°C", "Comfort temperature max", nullptr, 0,
     kCfg, -50, 120, 0},
    {"comfort_humidity_min", ExposeType::Numeric, Access::StateSet, "%", "Comfort humidity min", nullptr, 0, kCfg,
     0, 100, 0},
    {"comfort_humidity_max", ExposeType::Numeric, Access::StateSet, "%", "Comfort humidity max", nullptr, 0, kCfg,
     0, 100, 0},
    {"temperature_display_mode", ExposeType::Enum, Access::StateSet, nullptr, "Temperature display unit",
     kDisplayLabels, sizeof(kDisplayLabels) / sizeof(kDisplayLabels[0]), kCfg},
    {"temperature_offset", ExposeType::Numeric, Access::StateSet, "°C", "Temperature offset", nullptr, 0, kCfg,
     -15, 15, 0},
    {"humidity_offset", ExposeType::Numeric, Access::StateSet, "%", "Humidity offset", nullptr, 0, kCfg, -15, 15,
     0},
    {"reported_packages", ExposeType::Numeric, Access::State, nullptr,
     "For diagnostic purpose, how many zigbee packages the product reported in a day", nullptr, 0, kDiag, 0,
     60000, 0},
    {"rejoin_count", ExposeType::Numeric, Access::State, nullptr,
     "For diagnostic purpose, how many times the product rejoined the zigbee network", nullptr, 0, kDiag, 0,
     60000, 0},
    {"reboot_count", ExposeType::Numeric, Access::State, nullptr,
     "For diagnostic purpose, how many times the product rebooted", nullptr, 0, kDiag, 0, 60000, 0},
};
constexpr BindingSpec kBind[] = { {1, 0x0001}, {1, 0x0402}, {1, 0xFC90}, {2, 0x0405} };
constexpr ReportingSpec kRep[] = { {1, 0x0001, 0x0021, 0x20, 3600, 65000, 0, 0} };
constexpr const char* kModels[] = { "H1-E" };
}  // namespace

extern const PreparedDefinition kDef_H1_E{
    .zigbee_models=kModels, .zigbee_models_count=sizeof(kModels)/sizeof(kModels[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="H1-E", .vendor="Heiman",
    .meta=nullptr, .exposes=kExp, .exposes_count=sizeof(kExp)/sizeof(kExp[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBind, .bindings_count=sizeof(kBind)/sizeof(kBind[0]),
    .reports=kRep, .reports_count=sizeof(kRep)/sizeof(kRep[0]),
};

}  // namespace zhc::devices::heiman
