// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 2: Efekta EFEKTA_iAQ_S_II — generated, hand-ported (z2m v26.139.0, efekta.ts #EFEKTA_iAQ_S_II).
// Hand-fixed (z2m v26.139.0, efekta.ts #EFEKTA_iAQ_S_II): m.co2 decode through the
// generic converters (co2 was exposed but never decoded).
// Hand-fixed (z2m v26.139.0, wave 4): z2m declares temperature / humidity per endpoint
// (endpointNames ["1"] / ["2"]) and co2 / illuminance / pressure without endpointNames, so the
// endpoint skip list keeps those bare and the exposes list temperature_1/_2, humidity_1/_2.
// Hand-fixed (z2m v26.139.0, final review): pressure in kPa, m.pressure({unit: "kPa", scale: 10}).
// CO2 and atmospheric pressure мonitor with TFT Display, outdoor temperature and humidity
// z2m-source: efekta.ts #EFEKTA_iAQ_S_II.
#include "definitions/_generic/_shared.hpp"

namespace zhc::devices::efekta {
namespace {
constexpr ::zhc::generic::ZclWriteSpec kWriteSpec_EFEKTA_iAQ_S_II_night_on_backlight{ "night_on_backlight", 0x0402, 0x20, 0, nullptr, 0 };
constexpr TzConverter kTzWrite_EFEKTA_iAQ_S_II_night_on_backlight{
    .key="night_on_backlight", .cluster="msCO2",
    .cluster_id=0x040D, .command_id=0x02,
    .fn=::zhc::generic::tz_zcl_write_attr,
    .user_config=&kWriteSpec_EFEKTA_iAQ_S_II_night_on_backlight };
constexpr ::zhc::generic::ZclWriteSpec kWriteSpec_EFEKTA_iAQ_S_II_night_off_backlight{ "night_off_backlight", 0x0403, 0x20, 0, nullptr, 0 };
constexpr TzConverter kTzWrite_EFEKTA_iAQ_S_II_night_off_backlight{
    .key="night_off_backlight", .cluster="msCO2",
    .cluster_id=0x040D, .command_id=0x02,
    .fn=::zhc::generic::tz_zcl_write_attr,
    .user_config=&kWriteSpec_EFEKTA_iAQ_S_II_night_off_backlight };
constexpr ::zhc::generic::ZclWriteSpec kWriteSpec_EFEKTA_iAQ_S_II_temperature_offset{ "temperature_offset", 0x0210, 0x29, 0, nullptr, 0 };
constexpr TzConverter kTzWrite_EFEKTA_iAQ_S_II_temperature_offset{
    .key="temperature_offset", .cluster="msTemperatureMeasurement",
    .cluster_id=0x0402, .command_id=0x02,
    .fn=::zhc::generic::tz_zcl_write_attr,
    .user_config=&kWriteSpec_EFEKTA_iAQ_S_II_temperature_offset };
constexpr ::zhc::generic::ZclWriteSpec kWriteSpec_EFEKTA_iAQ_S_II_humidity_offset{ "humidity_offset", 0x0210, 0x29, 0, nullptr, 0 };
constexpr TzConverter kTzWrite_EFEKTA_iAQ_S_II_humidity_offset{
    .key="humidity_offset", .cluster="msRelativeHumidity",
    .cluster_id=0x0405, .command_id=0x02,
    .fn=::zhc::generic::tz_zcl_write_attr,
    .user_config=&kWriteSpec_EFEKTA_iAQ_S_II_humidity_offset };
constexpr ::zhc::generic::ZclWriteSpec kWriteSpec_EFEKTA_iAQ_S_II_manual_forced_recalibration{ "manual_forced_recalibration", 0x0207, 0x21, 0, nullptr, 0 };
constexpr TzConverter kTzWrite_EFEKTA_iAQ_S_II_manual_forced_recalibration{
    .key="manual_forced_recalibration", .cluster="msCO2",
    .cluster_id=0x040D, .command_id=0x02,
    .fn=::zhc::generic::tz_zcl_write_attr,
    .user_config=&kWriteSpec_EFEKTA_iAQ_S_II_manual_forced_recalibration };
constexpr ::zhc::generic::ZclWriteSpec kWriteSpec_EFEKTA_iAQ_S_II_high_gas{ "high_gas", 0x0221, 0x21, 0, nullptr, 0 };
constexpr TzConverter kTzWrite_EFEKTA_iAQ_S_II_high_gas{
    .key="high_gas", .cluster="msCO2",
    .cluster_id=0x040D, .command_id=0x02,
    .fn=::zhc::generic::tz_zcl_write_attr,
    .user_config=&kWriteSpec_EFEKTA_iAQ_S_II_high_gas };
constexpr ::zhc::generic::ZclWriteSpec kWriteSpec_EFEKTA_iAQ_S_II_low_gas{ "low_gas", 0x0222, 0x21, 0, nullptr, 0 };
constexpr TzConverter kTzWrite_EFEKTA_iAQ_S_II_low_gas{
    .key="low_gas", .cluster="msCO2",
    .cluster_id=0x040D, .command_id=0x02,
    .fn=::zhc::generic::tz_zcl_write_attr,
    .user_config=&kWriteSpec_EFEKTA_iAQ_S_II_low_gas };

const TzConverter* const kTz_EFEKTA_iAQ_S_II[] = {
    &kTzWrite_EFEKTA_iAQ_S_II_night_on_backlight,
    &kTzWrite_EFEKTA_iAQ_S_II_night_off_backlight,
    &kTzWrite_EFEKTA_iAQ_S_II_temperature_offset,
    &kTzWrite_EFEKTA_iAQ_S_II_humidity_offset,
    &kTzWrite_EFEKTA_iAQ_S_II_manual_forced_recalibration,
    &kTzWrite_EFEKTA_iAQ_S_II_high_gas,
    &kTzWrite_EFEKTA_iAQ_S_II_low_gas,
};
constexpr const char* kModels_EFEKTA_iAQ_S_II[] = { "EFEKTA_iAQ_S_II" };

constexpr ::zhc::EndpointLabel kEndpoints_EFEKTA_iAQ_S_II[] = { {"1", 1}, {"2", 2} };
// z2m keys without endpointNames: bare from either endpoint.
constexpr const char* kSkip_EFEKTA_iAQ_S_II[] = { "co2", "illuminance", "pressure" };

}  // namespace


namespace {
// measuredValue (hPa) / 10 -> kPa.
constexpr ::zhc::generic::ZclAttrRow kPressRows_EFEKTA_iAQ_S_II[] = { { 0x0000, "pressure", 10 } };
constexpr ::zhc::generic::ZclAttrMap kPressMap_EFEKTA_iAQ_S_II{
    kPressRows_EFEKTA_iAQ_S_II, sizeof(kPressRows_EFEKTA_iAQ_S_II) / sizeof(kPressRows_EFEKTA_iAQ_S_II[0]) };
constexpr FzConverter kFzPressureKpa_EFEKTA_iAQ_S_II =
    ::zhc::generic::zcl_attr_fz("msPressureMeasurement", &kPressMap_EFEKTA_iAQ_S_II);
const FzConverter* const kFz_min_EFEKTA_iAQ_S_II[] = {
    &::zhc::generic::kFzBattery,
    &::zhc::generic::kFzOnOff,
    &::zhc::generic::kFzHumidity,
    &::zhc::generic::kFzIlluminance,
    &kFzPressureKpa_EFEKTA_iAQ_S_II,
    &::zhc::generic::kFzTemperature,
    &::zhc::generic::kFzCO2,
};
constexpr Expose kExp_min_EFEKTA_iAQ_S_II[] = {
    { "state",   ExposeType::Binary,  ::zhc::Access::StateSet, nullptr, nullptr, nullptr, 0 },
    { "battery", ExposeType::Numeric, ::zhc::Access::State,    "%",  nullptr, nullptr, 0 },
    { "voltage", ExposeType::Numeric, ::zhc::Access::State,    "mV", nullptr, nullptr, 0 },
    {"co2", ExposeType::Numeric, Access::State, "ppm", nullptr, nullptr, 0},
    {"humidity_1", ExposeType::Numeric, Access::State, "%", nullptr, nullptr, 0},
    {"humidity_2", ExposeType::Numeric, Access::State, "%", nullptr, nullptr, 0},
    {"illuminance", ExposeType::Numeric, Access::State, "lx", nullptr, nullptr, 0},
    {"pressure", ExposeType::Numeric, Access::State, "kPa", nullptr, nullptr, 0},
    {"temperature_1", ExposeType::Numeric, Access::State, "°C", nullptr, nullptr, 0},
    {"temperature_2", ExposeType::Numeric, Access::State, "°C", nullptr, nullptr, 0},
};
constexpr BindingSpec kBind_min_EFEKTA_iAQ_S_II[] = {
    { 1, 0x0001 },
    { 1, 0x0006 },
    { 1, 0x0400 },
    { 1, 0x0402 },
    { 1, 0x0403 },
    { 1, 0x0405 },
    { 1, 0x040D },
};
}
extern const PreparedDefinition kDef_EFEKTA_iAQ_S_II{
    .zigbee_models=kModels_EFEKTA_iAQ_S_II, .zigbee_models_count=sizeof(kModels_EFEKTA_iAQ_S_II)/sizeof(kModels_EFEKTA_iAQ_S_II[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="EFEKTA_iAQ_S_II", .vendor="Efekta",
    .meta=nullptr, .exposes=kExp_min_EFEKTA_iAQ_S_II, .exposes_count=sizeof(kExp_min_EFEKTA_iAQ_S_II)/sizeof(kExp_min_EFEKTA_iAQ_S_II[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz_min_EFEKTA_iAQ_S_II, .from_zigbee_count=sizeof(kFz_min_EFEKTA_iAQ_S_II)/sizeof(kFz_min_EFEKTA_iAQ_S_II[0]),
    .to_zigbee=kTz_EFEKTA_iAQ_S_II, .to_zigbee_count=sizeof(kTz_EFEKTA_iAQ_S_II)/sizeof(kTz_EFEKTA_iAQ_S_II[0]),
    .configure=nullptr, .on_event=nullptr,
    .bindings                 = kBind_min_EFEKTA_iAQ_S_II,
    .bindings_count           = sizeof(kBind_min_EFEKTA_iAQ_S_II)/sizeof(kBind_min_EFEKTA_iAQ_S_II[0]),
    .endpoint_map       = kEndpoints_EFEKTA_iAQ_S_II,
    .endpoint_map_count = sizeof(kEndpoints_EFEKTA_iAQ_S_II)/sizeof(kEndpoints_EFEKTA_iAQ_S_II[0]),
    .endpoint_skip_keys       = kSkip_EFEKTA_iAQ_S_II,
    .endpoint_skip_keys_count = sizeof(kSkip_EFEKTA_iAQ_S_II)/sizeof(kSkip_EFEKTA_iAQ_S_II[0]),
};

}  // namespace zhc::devices::efekta
