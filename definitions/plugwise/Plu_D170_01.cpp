// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 2: Plugwise 170-01 — uses shared plugwise converters.
// Emma Wired Pro / Emma Wireless OpenTherm gateway thermostat.
// z2m-source: plugwise.ts #170-01.
//
// Note: 170-01 ships with no battery (Emma Wired Pro is mains-powered;
// Wireless variant uses USB-C). The original auto-port wired
// kFzBattery, which is harmless but never fires — we drop it here.
//
// Decoder coverage:
//   - kFzTemperature           -> local_temperature (msTemperatureMeasurement)
//   - kFzHumidity              -> humidity (msRelativeHumidity)
//   - kFzThermostat            -> (generic) local_temperature,
//                                 current_heating_setpoint, system_mode
//                                 (only 0x0000 / 0x0012 / 0x001C).
//   - kFzPlugwiseThermostat    -> occupied_cooling_setpoint (0x0011),
//                                 running_state (0x0029),
//                                 local_temperature_calibration (0x0010),
//                                 outdoor_temperature (0x0001),
//                                 boiler_water_temperature, dhw_temperature,
//                                 return_water_temperature, application_fault_code,
//                                 oem_fault_code, max_dhw_setpoint,
//                                 max_boiler_setpoint, external_heat_demand,
//                                 external_heat_demand_timeout.
//                                 NOTE: the four standard attrs above were
//                                 DEAD exposes — generic kFzThermostat skips
//                                 them — until kFzPlugwiseThermostat was
//                                 extended to decode them.
//   - fz_d170_boiler_setpoint  -> boiler_setpoint (0x0008 pIHeatingDemand).
//                                 z2m names this attr "boiler_setpoint" (°C,
//                                 intended boiler water temp) on Emma, not
//                                 the TRV's "pi_heating_demand".
//
// Writer coverage:
//   - kTzThermostat                  -> occupied_heating_setpoint, current_heating_setpoint, system_mode
//   - kTzPlugwiseMaxDhwSetpoint      -> max_dhw_setpoint
//   - kTzPlugwiseMaxBoilerSetpoint   -> max_boiler_setpoint
//   - kTzPlugwiseExternalHeatDemand  -> external_heat_demand
//   - kTzPlugwiseExternalHeatDemandTo-> external_heat_demand_timeout
//
// z2m v26.139.0 parity (local below): outdoor_temperature folds the OpenTherm
// f8.8 read as unsigned (raw > 12700 → raw − 25600, shared table); the home
// screen override_outdoor_temperature (0x0050) + weather_icon (0x0048); the
// active preset (0x0051) and its ten heating / cooling setpoints (0x0052..
// 0x0059, 0x0060 / 0x0061). All mfg 0x1172, decoded with or without it.
//
// Not yet ported: occupied_cooling_setpoint and local_temperature_calibration
// WRITES — the generic kTzThermostat only handles 0x0012/0x001C, so a richer
// "tz_thermostat_full" or dedicated ZclWriteSpec instances would be needed.
// These are manuSpec-free standard writes w/o an existing converter = INFRA,
// deferred. Reads of both attrs now decode (above).
#include "definitions/_generic/_shared.hpp"
#include "definitions/plugwise/_shared.hpp"

namespace zhc::devices::plugwise {
namespace {

// Emma overloads the standard pIHeatingDemand attribute (0x0008) as the
// "intended boiler water temperature" setpoint. z2m surfaces it via
// `m.numeric({name: "boiler_setpoint", attribute: "pIHeatingDemand", ...})`
// — a different expose key than the TRV's "pi_heating_demand". Decode it
// here as a raw u8 so the renamed expose is populated.
bool fz_d170_boiler_setpoint(const DecodedMessage& msg,
                             const FzConverter&,
                             const PreparedDefinition&,
                             RuntimeContext&,
                             FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const Value* v = msg.payload.find("8");  // 8 == 0x0008 PIHeatingDemand
    if (!v) return false;
    Value o{};
    if (v->type == ValueType::Uint) { o.type = ValueType::Uint; o.u = v->u; }
    else if (v->type == ValueType::Int && v->i >= 0) {
        o.type = ValueType::Uint; o.u = static_cast<std::uint64_t>(v->i);
    } else {
        return false;
    }
    return out.put("boiler_setpoint", o);
}

const FzConverter kFzD170BoilerSetpoint{
    .family            = FrameFamily::Zcl,
    .cluster           = "hvacThermostat",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = ::zhc::WILDCARD_CMD_ID,
    .attr_id           = ::zhc::WILDCARD_ATTR_ID,
    .endpoint          = ::zhc::WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = &fz_d170_boiler_setpoint },
    .user_config       = nullptr,
};

constexpr std::uint16_t kEmmaMfg = 0x1172;
constexpr ::zhc::generic::ZclWriteLookup kWeatherIcons[] = {
    {"clear_day", 0x00}, {"clear_night", 0x01}, {"broken_clouds", 0x02}, {"cloudy_night", 0x03},
    {"rain_night", 0x04}, {"mist", 0x05}, {"thunderstorm", 0x06}, {"scattered_clouds", 0x07},
    {"cloudy_day", 0x08}, {"rain_day", 0x09}, {"shower_rain", 0x10}, {"snow", 0x11},
};
constexpr ::zhc::generic::ZclWriteLookup kPresets[] = {
    {"home", 0}, {"asleep", 1}, {"away", 2}, {"vacation", 3}, {"no_frost", 4},
};
constexpr std::uint8_t kWeatherIconsCount = sizeof(kWeatherIcons) / sizeof(kWeatherIcons[0]);
constexpr std::uint8_t kPresetsCount = sizeof(kPresets) / sizeof(kPresets[0]);
constexpr ::zhc::generic::ZclAttrRow kEmmaRows[] = {
    { 0x0048, "weather_icon", 1, kWeatherIcons, kWeatherIconsCount },
    { 0x0050, "override_outdoor_temperature", 100 },
    { 0x0051, "preset", 1, kPresets, kPresetsCount },
    { 0x0052, "home_heating_setpoint", 100 },
    { 0x0053, "home_cooling_setpoint", 100 },
    { 0x0054, "asleep_heating_setpoint", 100 },
    { 0x0055, "asleep_cooling_setpoint", 100 },
    { 0x0056, "away_heating_setpoint", 100 },
    { 0x0057, "away_cooling_setpoint", 100 },
    { 0x0058, "vacation_heating_setpoint", 100 },
    { 0x0059, "vacation_cooling_setpoint", 100 },
    { 0x0060, "no_frost_heating_setpoint", 100 },
    { 0x0061, "no_frost_cooling_setpoint", 100 },
};
constexpr ::zhc::generic::ZclAttrMap kEmmaMap{ kEmmaRows, sizeof(kEmmaRows) / sizeof(kEmmaRows[0]) };
constexpr FzConverter kFzEmma = ::zhc::generic::zcl_attr_fz("hvacThermostat", &kEmmaMap);

// The override is -50..50 °C, the preset setpoints 5..30 °C, both sent x100.
constexpr ::zhc::generic::ZclWriteSpec setpoint_spec(const char* key, std::uint16_t attr) {
    return ::zhc::generic::ZclWriteSpec{key, attr, 0x29, kEmmaMfg, nullptr, 0, 0, 100, 500, 3000};
}
constexpr ::zhc::generic::ZclWriteSpec kEmmaSpecs[] = {
    {"override_outdoor_temperature", 0x0050, 0x29, kEmmaMfg, nullptr, 0, 0, 100, -5000, 5000},
    {"weather_icon", 0x0048, 0x30, kEmmaMfg, kWeatherIcons, kWeatherIconsCount},
    {"preset", 0x0051, 0x30, kEmmaMfg, kPresets, kPresetsCount},
    setpoint_spec("home_heating_setpoint", 0x0052),
    setpoint_spec("home_cooling_setpoint", 0x0053),
    setpoint_spec("asleep_heating_setpoint", 0x0054),
    setpoint_spec("asleep_cooling_setpoint", 0x0055),
    setpoint_spec("away_heating_setpoint", 0x0056),
    setpoint_spec("away_cooling_setpoint", 0x0057),
    setpoint_spec("vacation_heating_setpoint", 0x0058),
    setpoint_spec("vacation_cooling_setpoint", 0x0059),
    setpoint_spec("no_frost_heating_setpoint", 0x0060),
    setpoint_spec("no_frost_cooling_setpoint", 0x0061),
};
#define ZHC_EMMA_TZ(i) ::zhc::generic::zcl_write_tz("hvacThermostat", 0x0201, &kEmmaSpecs[i])
constexpr TzConverter kTzEmma[] = {
    ZHC_EMMA_TZ(0), ZHC_EMMA_TZ(1), ZHC_EMMA_TZ(2), ZHC_EMMA_TZ(3), ZHC_EMMA_TZ(4), ZHC_EMMA_TZ(5), ZHC_EMMA_TZ(6),
    ZHC_EMMA_TZ(7), ZHC_EMMA_TZ(8), ZHC_EMMA_TZ(9), ZHC_EMMA_TZ(10), ZHC_EMMA_TZ(11), ZHC_EMMA_TZ(12),
};
#undef ZHC_EMMA_TZ
static_assert(sizeof(kTzEmma) / sizeof(kTzEmma[0]) == sizeof(kEmmaSpecs) / sizeof(kEmmaSpecs[0]));

const FzConverter* const kFz_D170_01[] = {
    &::zhc::generic::kFzTemperature,
    &::zhc::generic::kFzHumidity,
    &::zhc::generic::kFzThermostat,
    &kFzPlugwiseThermostat,
    &kFzD170BoilerSetpoint,
    &kFzEmma,
};
const TzConverter* const kTz_D170_01[] = {
    &::zhc::generic::kTzThermostat,
    &kTzPlugwiseMaxDhwSetpoint,
    &kTzPlugwiseMaxBoilerSetpoint,
    &kTzPlugwiseExternalHeatDemand,
    &kTzPlugwiseExternalHeatDemandTo,
    &kTzEmma[0], &kTzEmma[1], &kTzEmma[2], &kTzEmma[3], &kTzEmma[4], &kTzEmma[5], &kTzEmma[6],
    &kTzEmma[7], &kTzEmma[8], &kTzEmma[9], &kTzEmma[10], &kTzEmma[11], &kTzEmma[12],
};

constexpr const char* kModels_D170_01[] = { "170-01" };

}  // namespace


// --- exposes ---
constexpr const char* kWeatherIconOpts[] = {
    "clear_day", "clear_night", "broken_clouds", "cloudy_night", "rain_night", "mist", "thunderstorm",
    "scattered_clouds", "cloudy_day", "rain_day", "shower_rain", "snow",
};
constexpr const char* kPresetOpts[] = { "home", "asleep", "away", "vacation", "no_frost" };
// z2m presetSetpoint(): 5..30 °C step 0.5 (whole-degree bounds, int32 step unset).
#define ZHC_EMMA_SETPOINT(preset, mode, Mode)                                                                   \
    Expose{preset "_" mode "_setpoint", ExposeType::Numeric, Access::StateSet, "°C",                            \
           Mode " setpoint of the " preset " preset. A change takes effect the next time this preset is selected.", \
           nullptr, 0, ExposeCategory::Config, 5, 30}
constexpr Expose kAutoExposes[] = {
    {"local_temperature",          ExposeType::Numeric, Access::State,    "°C", nullptr, nullptr, 0},
    {"humidity",                   ExposeType::Numeric, Access::State,    "%",  nullptr, nullptr, 0},
    {"outdoor_temperature",        ExposeType::Numeric, Access::State,    "°C",
     "Outside temperature reported by OpenTherm heat source.", nullptr, 0},
    {"override_outdoor_temperature", ExposeType::Numeric, Access::StateSet, "°C",
     "Outdoor temperature to display on Home Screen. It expires 60 minutes after the last write, so re-send it at least hourly.",
     nullptr, 0, ExposeCategory::State, -50, 50},
    {"weather_icon",               ExposeType::Enum,    Access::StateSet, nullptr,
     "Weather icon to display on Home Screen. Only shown while override_outdoor_temperature is valid, so re-send both at least hourly.",
     kWeatherIconOpts, sizeof(kWeatherIconOpts) / sizeof(kWeatherIconOpts[0])},
    {"preset",                     ExposeType::Enum,    Access::StateSet, nullptr,
     "Active preset. Selecting a preset applies its setpoints for the current system mode.",
     kPresetOpts, sizeof(kPresetOpts) / sizeof(kPresetOpts[0])},
    ZHC_EMMA_SETPOINT("home", "heating", "Heating"),
    ZHC_EMMA_SETPOINT("home", "cooling", "Cooling"),
    ZHC_EMMA_SETPOINT("asleep", "heating", "Heating"),
    ZHC_EMMA_SETPOINT("asleep", "cooling", "Cooling"),
    ZHC_EMMA_SETPOINT("away", "heating", "Heating"),
    ZHC_EMMA_SETPOINT("away", "cooling", "Cooling"),
    ZHC_EMMA_SETPOINT("vacation", "heating", "Heating"),
    ZHC_EMMA_SETPOINT("vacation", "cooling", "Cooling"),
    ZHC_EMMA_SETPOINT("no_frost", "heating", "Heating"),
    ZHC_EMMA_SETPOINT("no_frost", "cooling", "Cooling"),
    {"occupied_heating_setpoint",  ExposeType::Numeric, Access::StateSet, "°C", nullptr, nullptr, 0},
    {"occupied_cooling_setpoint",  ExposeType::Numeric, Access::State,    "°C", nullptr, nullptr, 0},
    {"local_temperature_calibration", ExposeType::Numeric, Access::State, "°C", nullptr, nullptr, 0},
    {"system_mode",                ExposeType::Enum,    Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"running_state",              ExposeType::Enum,    Access::State,    nullptr, nullptr, nullptr, 0},
    {"boiler_setpoint",            ExposeType::Numeric, Access::State,    "°C", nullptr, nullptr, 0},
    {"boiler_water_temperature",   ExposeType::Numeric, Access::State,    "°C", nullptr, nullptr, 0},
    {"dhw_temperature",            ExposeType::Numeric, Access::State,    "°C", nullptr, nullptr, 0},
    {"return_water_temperature",   ExposeType::Numeric, Access::State,    "°C", nullptr, nullptr, 0},
    {"max_dhw_setpoint",           ExposeType::Numeric, Access::StateSet, "°C", nullptr, nullptr, 0},
    {"max_boiler_setpoint",        ExposeType::Numeric, Access::StateSet, "°C", nullptr, nullptr, 0},
    {"external_heat_demand",       ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"external_heat_demand_timeout", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"application_fault_code",     ExposeType::Numeric, Access::State,    nullptr, nullptr, nullptr, 0},
    {"oem_fault_code",             ExposeType::Numeric, Access::State,    nullptr, nullptr, nullptr, 0},
};
#undef ZHC_EMMA_SETPOINT

constexpr BindingSpec kAutoBindings[] = {
    {1, 0x0201},   // hvacThermostat
    {1, 0x0402},   // msTemperatureMeasurement
    {1, 0x0405},   // msRelativeHumidity
};
// --- end ---

extern const PreparedDefinition kDef_D170_01{
    .zigbee_models=kModels_D170_01, .zigbee_models_count=sizeof(kModels_D170_01)/sizeof(kModels_D170_01[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="170-01", .vendor="Plugwise",
    .meta=nullptr, .exposes=kAutoExposes, .exposes_count=sizeof(kAutoExposes)/sizeof(kAutoExposes[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz_D170_01, .from_zigbee_count=sizeof(kFz_D170_01)/sizeof(kFz_D170_01[0]),
    .to_zigbee=kTz_D170_01, .to_zigbee_count=sizeof(kTz_D170_01)/sizeof(kTz_D170_01[0]),
    .configure=nullptr, .on_event=nullptr,
.bindings=kAutoBindings,.bindings_count=sizeof(kAutoBindings)/sizeof(kAutoBindings[0]),
};

}  // namespace zhc::devices::plugwise
