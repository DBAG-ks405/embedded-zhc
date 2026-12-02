// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: KnockautX WTFHA025, wall thermostat for underfloor heating, TS0601
// _TZE200_kafooqvr (z2m v26.139.0).
// tuyaBase({dp, timeStart 1970}): DP109 local_temperature_calibration /10,
// DP110 deadzone_temperature /10, DP123 auto_heating_setpoint /10 (the auto /
// schedule target), DP126 current_heating_setpoint /10, DP127
// local_temperature /10, DP128 system_mode enum {heat 0, auto 1}.
// Flat exposes (no climate composite). Configure = magic packet.
// z2m-source: knockautx.ts #WTFHA025.
#include "definitions/tuya/_shared.hpp"
#include "definitions/tuya/dp.hpp"
#include "definitions/tuya/extend.hpp"
#include "definitions/tuya/factories.hpp"

namespace zhc::devices::knockautx {
namespace {
constexpr ::zhc::tuya::TuyaEnumEntry kSystemMode[] = { {0, "heat"}, {1, "auto"} };
struct cfg {
    static constexpr ::zhc::tuya::TuyaDpMapEntry e[] = {
        ::zhc::tuya::dp::numeric(109, "local_temperature_calibration", 10),
        ::zhc::tuya::dp::numeric(110, "deadzone_temperature", 10),
        ::zhc::tuya::dp::numeric(123, "auto_heating_setpoint", 10),
        ::zhc::tuya::dp::numeric(126, "current_heating_setpoint", 10),
        ::zhc::tuya::dp::numeric(127, "local_temperature", 10),
        ::zhc::tuya::dp::enum_lookup(128, "system_mode", kSystemMode, 2),
    };
    static constexpr ::zhc::tuya::TuyaDatapointMap dp_map{ e, sizeof(e) / sizeof(e[0]) };
};
using FX = ::zhc::tuya::factory::TuyaRw<cfg>;

constexpr const char* kModeOpts[] = { "heat", "auto" };
constexpr Expose kExposes[] = {
    {"current_heating_setpoint", ExposeType::Numeric, Access::StateSet, "°C", nullptr, nullptr, 0,
     ExposeCategory::State, 5, 35, 0},
    {"local_temperature", ExposeType::Numeric, Access::State, "°C", nullptr, nullptr, 0},
    {"system_mode", ExposeType::Enum, Access::StateSet, nullptr, nullptr, kModeOpts, 2},
    {"local_temperature_calibration", ExposeType::Numeric, Access::StateSet, "°C", nullptr, nullptr, 0,
     ExposeCategory::Config, -9, 9, 1},
    // 0.5 to 2.5 °C in 0.5 steps; integer expose bounds cannot carry that.
    {"deadzone_temperature", ExposeType::Numeric, Access::StateSet, "°C", "Hysteresis (0.5 to 2.5 °C)", nullptr, 0,
     ExposeCategory::Config},
    {"auto_heating_setpoint", ExposeType::Numeric, Access::StateSet, "°C",
     "Target temperature for auto / schedule mode", nullptr, 0, ExposeCategory::State, 5, 35, 0},
};
constexpr const char* kModels[] = { "TS0601" };
constexpr const char* kManus[]  = { "_TZE200_kafooqvr" };
}  // namespace

extern const PreparedDefinition kDef_WTFHA025{
    .zigbee_models=kModels, .zigbee_models_count=sizeof(kModels)/sizeof(kModels[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kManus, .manufacturer_names_count=sizeof(kManus)/sizeof(kManus[0]),
    .model="WTFHA025", .vendor="KnockautX",
    .meta=nullptr, .exposes=kExposes, .exposes_count=sizeof(kExposes)/sizeof(kExposes[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=FX::fz_list, .from_zigbee_count=FX::fz_count,
    .to_zigbee=FX::tz_list, .to_zigbee_count=FX::tz_count,
    .configure=::zhc::tuya::extend::tuya_base_configure(), .on_event=nullptr,
    .config_steps=::zhc::tuya::kConfigStepsTuyaMagicPacket,
    .config_steps_count=::zhc::tuya::kConfigStepsTuyaMagicPacketCount,
    .tuya_time_start=1,
};

}  // namespace zhc::devices::knockautx
