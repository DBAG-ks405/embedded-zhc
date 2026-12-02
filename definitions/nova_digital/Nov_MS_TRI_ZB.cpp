// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: Nova Digital MS-TRI-ZB, single-phase 3-channel bidirectional energy
// meter, TS0601 _TZE20C1000000_9segdjw4 (z2m v26.139.0).
// tuyaBase({dp, queryOnConfigure}); configure = magic packet. Every upstream
// datapoint: DP16 state, DP1 / DP2 energy / produced_energy /100, DP9 power
// /10, DP101 voltage /10, DP56-61 energy / produced_energy per channel /100,
// DP102-104 current_l1..l3 /1000, DP105-107 power_l1..l3 /10, DP108-110
// power_factor_l1..l3, DP111-113 power_setting_l1..l3, DP114-116
// power_alarm_l1..l3, DP131 temperature /10. Upstream's l1 / l2 / l3
// endpoints all map to endpoint 1, so the keys carry their suffix themselves.
// Not ported: the dataQuery on configure (no Tuya data query on the hub).
// z2m-source: nova_digital.ts #MS-TRI-ZB.
#include "definitions/tuya/_shared.hpp"
#include "definitions/tuya/dp.hpp"
#include "definitions/tuya/extend.hpp"
#include "definitions/tuya/factories.hpp"

namespace zhc::devices::nova_digital {
namespace {
struct cfg {
    static constexpr ::zhc::tuya::TuyaDpMapEntry e[] = {
        ::zhc::tuya::dp::binary(16, "state"),
        ::zhc::tuya::dp::numeric(1, "energy", 100),
        ::zhc::tuya::dp::numeric(2, "produced_energy", 100),
        ::zhc::tuya::dp::numeric(9, "power", 10),
        ::zhc::tuya::dp::numeric(56, "energy_l1", 100),
        ::zhc::tuya::dp::numeric(57, "produced_energy_l1", 100),
        ::zhc::tuya::dp::numeric(58, "energy_l2", 100),
        ::zhc::tuya::dp::numeric(59, "produced_energy_l2", 100),
        ::zhc::tuya::dp::numeric(60, "energy_l3", 100),
        ::zhc::tuya::dp::numeric(61, "produced_energy_l3", 100),
        ::zhc::tuya::dp::numeric(101, "voltage", 10),
        ::zhc::tuya::dp::numeric(102, "current_l1", 1000),
        ::zhc::tuya::dp::numeric(103, "current_l2", 1000),
        ::zhc::tuya::dp::numeric(104, "current_l3", 1000),
        ::zhc::tuya::dp::numeric(105, "power_l1", 10),
        ::zhc::tuya::dp::numeric(106, "power_l2", 10),
        ::zhc::tuya::dp::numeric(107, "power_l3", 10),
        ::zhc::tuya::dp::numeric(108, "power_factor_l1", 1),
        ::zhc::tuya::dp::numeric(109, "power_factor_l2", 1),
        ::zhc::tuya::dp::numeric(110, "power_factor_l3", 1),
        ::zhc::tuya::dp::numeric(111, "power_setting_l1", 1),
        ::zhc::tuya::dp::numeric(112, "power_setting_l2", 1),
        ::zhc::tuya::dp::numeric(113, "power_setting_l3", 1),
        ::zhc::tuya::dp::binary(114, "power_alarm_l1"),
        ::zhc::tuya::dp::binary(115, "power_alarm_l2"),
        ::zhc::tuya::dp::binary(116, "power_alarm_l3"),
        ::zhc::tuya::dp::numeric(131, "temperature", 10),
    };
    static constexpr ::zhc::tuya::TuyaDatapointMap dp_map{ e, sizeof(e) / sizeof(e[0]) };
};
using FX = ::zhc::tuya::factory::TuyaRw<cfg>;

constexpr Expose channel_power(const char* n) {
    return {n, ExposeType::Numeric, Access::State, "W", "Instantaneous measured power", nullptr, 0};
}
constexpr Expose channel_current(const char* n) {
    return {n, ExposeType::Numeric, Access::State, "A", "Instantaneous measured electrical current", nullptr, 0};
}
constexpr Expose channel_pf(const char* n) {
    return {n, ExposeType::Numeric, Access::State, "%", "Instantaneous measured power factor", nullptr, 0};
}
constexpr Expose channel_energy(const char* n) {
    return {n, ExposeType::Numeric, Access::State, "kWh", "Sum of consumed energy", nullptr, 0};
}
constexpr Expose channel_produced(const char* n) {
    return {n, ExposeType::Numeric, Access::State, "kWh", "Sum of produced energy", nullptr, 0};
}
constexpr Expose channel_setting(const char* n) {
    return {n, ExposeType::Numeric, Access::StateSet, "W", nullptr, nullptr, 0, ExposeCategory::State, 0, 3680, 0};
}
constexpr Expose channel_alarm(const char* n) {
    return {n, ExposeType::Binary, Access::State, nullptr, nullptr, nullptr, 0};
}
constexpr Expose kExposes[] = {
    {"state", ExposeType::Binary, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"voltage", ExposeType::Numeric, Access::State, "V", "Measured electrical potential value", nullptr, 0},
    {"power", ExposeType::Numeric, Access::State, "W", "Instantaneous measured power", nullptr, 0},
    {"energy", ExposeType::Numeric, Access::State, "kWh", "Sum of consumed energy", nullptr, 0},
    {"produced_energy", ExposeType::Numeric, Access::State, "kWh", "Sum of produced energy", nullptr, 0},
    {"temperature", ExposeType::Numeric, Access::State, "°C", "Measured temperature value", nullptr, 0},
    channel_current("current_l1"), channel_power("power_l1"), channel_pf("power_factor_l1"),
    channel_energy("energy_l1"), channel_produced("produced_energy_l1"),
    channel_current("current_l2"), channel_power("power_l2"), channel_pf("power_factor_l2"),
    channel_energy("energy_l2"), channel_produced("produced_energy_l2"),
    channel_current("current_l3"), channel_power("power_l3"), channel_pf("power_factor_l3"),
    channel_energy("energy_l3"), channel_produced("produced_energy_l3"),
    channel_setting("power_setting_l1"), channel_setting("power_setting_l2"), channel_setting("power_setting_l3"),
    channel_alarm("power_alarm_l1"), channel_alarm("power_alarm_l2"), channel_alarm("power_alarm_l3"),
};
constexpr const char* kModels[] = { "TS0601" };
constexpr const char* kManus[]  = { "_TZE20C1000000_9segdjw4" };
}  // namespace

extern const PreparedDefinition kDef_MS_TRI_ZB{
    .zigbee_models=kModels, .zigbee_models_count=sizeof(kModels)/sizeof(kModels[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kManus, .manufacturer_names_count=sizeof(kManus)/sizeof(kManus[0]),
    .model="MS-TRI-ZB", .vendor="Nova Digital",
    .meta=nullptr, .exposes=kExposes, .exposes_count=sizeof(kExposes)/sizeof(kExposes[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=FX::fz_list, .from_zigbee_count=FX::fz_count,
    .to_zigbee=FX::tz_list, .to_zigbee_count=FX::tz_count,
    .configure=::zhc::tuya::extend::tuya_base_configure(), .on_event=nullptr,
    .config_steps=::zhc::tuya::kConfigStepsTuyaMagicPacket,
    .config_steps_count=::zhc::tuya::kConfigStepsTuyaMagicPacketCount,
};

}  // namespace zhc::devices::nova_digital
