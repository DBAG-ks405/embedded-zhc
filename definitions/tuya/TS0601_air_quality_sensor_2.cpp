// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: Tuya TS0601_air_quality_sensor_2 (z2m v26.109.0, #13168).
// z2m-source: tuya.ts #TS0601_air_quality_sensor_2.
#include "definitions/tuya/_shared.hpp"
#include "definitions/tuya/dp.hpp"
#include "definitions/tuya/extend.hpp"
#include "definitions/tuya/factories.hpp"

namespace zhc::devices::tuya {
namespace {
struct cfg {
    static constexpr ::zhc::tuya::TuyaDpMapEntry e[] = {
        ::zhc::tuya::dp::numeric(2, "co2", 1),
        ::zhc::tuya::dp::numeric(18, "temperature", 10),
        ::zhc::tuya::dp::numeric(19, "humidity", 10),
        ::zhc::tuya::dp::numeric(21, "voc", 1),
        ::zhc::tuya::dp::numeric(22, "formaldehyd", 1),
    };
    static constexpr ::zhc::tuya::TuyaDatapointMap dp_map{ e, sizeof(e)/sizeof(e[0]) };
};
using FX = ::zhc::tuya::factory::TuyaRw<cfg>;
constexpr Expose kExp[] = {
    {"temperature", ExposeType::Numeric, Access::State, "°C", nullptr, nullptr, 0},
    {"humidity", ExposeType::Numeric, Access::State, "%", nullptr, nullptr, 0},
    {"co2", ExposeType::Numeric, Access::State, "ppm", nullptr, nullptr, 0},
    {"voc", ExposeType::Numeric, Access::State, "ppb", nullptr, nullptr, 0},
    {"formaldehyd", ExposeType::Numeric, Access::State, "µg/m³", nullptr, nullptr, 0},
};
constexpr const char* kM[] = { "TS0601" };
constexpr const char* kN[] = { "_TZE204_dak2k10o" };
}  // namespace

extern const PreparedDefinition kDef_TS0601_air_quality_sensor_2{
    .zigbee_models=kM,.zigbee_models_count=sizeof(kM)/sizeof(kM[0]),.manufacturer_name_prefix=nullptr,
    .manufacturer_names=kN,.manufacturer_names_count=sizeof(kN)/sizeof(kN[0]),
    .model="TS0601_air_quality_sensor_2",.vendor="Tuya",.meta=nullptr,
    .exposes=kExp,.exposes_count=sizeof(kExp)/sizeof(kExp[0]),
    .white_labels=nullptr,.white_labels_count=0,
    .from_zigbee=FX::fz_list,.from_zigbee_count=FX::fz_count,
    .to_zigbee=FX::tz_list,.to_zigbee_count=FX::tz_count,
    .configure=::zhc::tuya::extend::tuya_base_configure(),.on_event=nullptr };

}  // namespace zhc::devices::tuya

// TS0601_air_quality_sensor_3, 5-in-1 air quality sensor, TS0601
// _TZE204_vw5ufrvc (z2m v26.139.0): the sensor_2 datapoints with humidity
// raw. tuyaBase({dp, queryOnConfigure, queryOnDeviceAnnounce}); the hub has no
// Tuya dataQuery, and upstream notes CO2 / VOC / HCHO are only reported after
// one (temperature and humidity report on their own). Configure = magic packet.
// z2m-source: tuya.ts #TS0601_air_quality_sensor_3.
namespace zhc::devices::tuya {
namespace {
struct cfg3 {
    static constexpr ::zhc::tuya::TuyaDpMapEntry e[] = {
        ::zhc::tuya::dp::numeric(2, "co2", 1),
        ::zhc::tuya::dp::numeric(18, "temperature", 10),
        ::zhc::tuya::dp::numeric(19, "humidity", 1),
        ::zhc::tuya::dp::numeric(21, "voc", 1),
        ::zhc::tuya::dp::numeric(22, "formaldehyd", 1),
    };
    static constexpr ::zhc::tuya::TuyaDatapointMap dp_map{ e, sizeof(e)/sizeof(e[0]) };
};
using FX3 = ::zhc::tuya::factory::TuyaRw<cfg3>;
constexpr const char* kN3[] = { "_TZE204_vw5ufrvc" };
}  // namespace

extern const PreparedDefinition kDef_TS0601_air_quality_sensor_3{
    .zigbee_models=kM,.zigbee_models_count=sizeof(kM)/sizeof(kM[0]),.manufacturer_name_prefix=nullptr,
    .manufacturer_names=kN3,.manufacturer_names_count=sizeof(kN3)/sizeof(kN3[0]),
    .model="TS0601_air_quality_sensor_3",.vendor="Tuya",.meta=nullptr,
    .exposes=kExp,.exposes_count=sizeof(kExp)/sizeof(kExp[0]),
    .white_labels=nullptr,.white_labels_count=0,
    .from_zigbee=FX3::fz_list,.from_zigbee_count=FX3::fz_count,
    .to_zigbee=FX3::tz_list,.to_zigbee_count=FX3::tz_count,
    .configure=::zhc::tuya::extend::tuya_base_configure(),.on_event=nullptr,
    .config_steps=::zhc::tuya::kConfigStepsTuyaMagicPacket,
    .config_steps_count=::zhc::tuya::kConfigStepsTuyaMagicPacketCount };

}  // namespace zhc::devices::tuya
