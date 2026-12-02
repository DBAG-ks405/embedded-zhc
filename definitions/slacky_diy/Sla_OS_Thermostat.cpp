// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: Slacky-DIY open-source thermostats on Tuya hardware (z2m v26.139.0): OS_Thermostat_r01
// (also zigbeeModel _r02 / _r03 / _r05, white labels), OS_Thermostat_rK1 (external relay) and
// OS_Thermostat_r0b. Before this port all of them fell to Schneider CCTFR6400 by substring
// ("Thermostat").
// z2m osThermostat: deviceEndpoints {1, 2}; m.thermostat (setpoint 5..45, off / heat, running
// state idle / heat, calibration -9..9, setpoint limits 5..15 / 20..45, programming operation
// modes setpoint / schedule / eco / schedule_with_eco on r01 + rK1, setpoint / schedule on r0b);
// outdoor_temperature (0x0001, / 100), keypad_lockout (hvacUserInterfaceCfg, unlock /
// lock_ex_on_off / lock_full), sensor_used (0xF000 in / out / all), dead_band (0x0019 int8 / 10),
// external_temperature_calibration (0xF00C int8 / 10), and the display brightness 0..8 per endpoint
// (genLevelCtrl currentLevel, brightness_1 / brightness_2). r01 + rK1 add alarm_count (genAlarms
// alarmCount); rK1 adds the external relay on/off on endpoints 1 and 2 (state_1 / state_2).
// Every thermostat key stays bare through the skip list (z2m multiEndpointSkip, and the modern
// numeric / enumLookup keys declared without endpointNames). House key current_heating_setpoint
// stands for z2m's occupied_heating_setpoint (both are accepted on write).
// Not ported: weekly_schedule, OTA.
// z2m-source: slacky_diy.ts #OS_Thermostat_r01, #OS_Thermostat_rK1, #OS_Thermostat_r0b.
#include "definitions/_generic/_shared.hpp"

namespace zhc::devices::slacky_diy {
namespace {

using ::zhc::generic::ZclAttrMap;
using ::zhc::generic::ZclAttrRow;
using ::zhc::generic::ZclWriteLookup;
using ::zhc::generic::ZclWriteSpec;
using ::zhc::generic::zcl_attr_fz;
using ::zhc::generic::zcl_write_tz;

constexpr ZclWriteLookup kRunning[] = { {"idle", 0}, {"heat", 1} };
constexpr ZclWriteLookup kSensor[] = { {"in", 0}, {"out", 1}, {"all", 2} };
constexpr ZclWriteLookup kKeypad[] = { {"unlock", 0}, {"lock_ex_on_off", 1}, {"lock_full", 2} };
constexpr ZclWriteLookup kModes4[] = { {"setpoint", 0}, {"schedule", 1}, {"eco", 4}, {"schedule_with_eco", 5} };
constexpr ZclWriteLookup kModes2[] = { {"setpoint", 0}, {"schedule", 1} };
constexpr const char* kRunningLabels[] = { "idle", "heat" };
constexpr const char* kSensorLabels[] = { "in", "out", "all" };
constexpr const char* kKeypadLabels[] = { "unlock", "lock_ex_on_off", "lock_full" };
constexpr const char* kModes4Labels[] = { "setpoint", "schedule", "eco", "schedule_with_eco" };
constexpr const char* kModes2Labels[] = { "setpoint", "schedule" };
constexpr const char* kSystemModes[] = { "off", "heat" };

#define OS_THERM_ROWS(MODES)                                                                    \
    { 0x0001, "outdoor_temperature", 100 },                                                     \
    { 0x0010, "local_temperature_calibration", 10 },                                            \
    { 0x0015, "min_heat_setpoint_limit", 100 },                                                 \
    { 0x0016, "max_heat_setpoint_limit", 100 },                                                 \
    { 0x0019, "dead_band", 10 },                                                                \
    { 0x0025, "programming_operation_mode", 1, MODES, sizeof(MODES) / sizeof(MODES[0]) },       \
    { 0x0029, "running_state", 1, kRunning, sizeof(kRunning) / sizeof(kRunning[0]) },           \
    { 0xF000, "sensor_used", 1, kSensor, sizeof(kSensor) / sizeof(kSensor[0]) },                \
    { 0xF00C, "external_temperature_calibration", 10 }
constexpr ZclAttrRow kThermRows4[] = { OS_THERM_ROWS(kModes4) };
constexpr ZclAttrRow kThermRows2[] = { OS_THERM_ROWS(kModes2) };
#undef OS_THERM_ROWS
constexpr ZclAttrMap kThermMap4{ kThermRows4, sizeof(kThermRows4) / sizeof(kThermRows4[0]) };
constexpr ZclAttrMap kThermMap2{ kThermRows2, sizeof(kThermRows2) / sizeof(kThermRows2[0]) };
constexpr FzConverter kFzTherm4 = zcl_attr_fz("hvacThermostat", &kThermMap4);
constexpr FzConverter kFzTherm2 = zcl_attr_fz("hvacThermostat", &kThermMap2);
constexpr ZclAttrRow kUiRows[] = { { 0x0001, "keypad_lockout", 1, kKeypad, sizeof(kKeypad) / sizeof(kKeypad[0]) } };
constexpr ZclAttrMap kUiMap{ kUiRows, sizeof(kUiRows) / sizeof(kUiRows[0]) };
constexpr FzConverter kFzUi = zcl_attr_fz("hvacUserInterfaceCfg", &kUiMap);
constexpr ZclAttrRow kAlarmRows[] = { { 0x0000, "alarm_count" } };
constexpr ZclAttrMap kAlarmMap{ kAlarmRows, sizeof(kAlarmRows) / sizeof(kAlarmRows[0]) };
constexpr FzConverter kFzAlarmCount = zcl_attr_fz("genAlarms", &kAlarmMap);

constexpr ZclWriteSpec kCalibrationSpec{ "local_temperature_calibration", 0x0010, 0x28, 0, nullptr, 0, 0, 10, -90, 90 };
constexpr ZclWriteSpec kMinLimitSpec{ "min_heat_setpoint_limit", 0x0015, 0x29, 0, nullptr, 0, 0, 100, 500, 1500 };
constexpr ZclWriteSpec kMaxLimitSpec{ "max_heat_setpoint_limit", 0x0016, 0x29, 0, nullptr, 0, 0, 100, 2000, 4500 };
constexpr ZclWriteSpec kDeadBandSpec{ "dead_band", 0x0019, 0x28, 0, nullptr, 0, 0, 10, 5, 25 };
constexpr ZclWriteSpec kExtCalibrationSpec{ "external_temperature_calibration", 0xF00C, 0x28, 0, nullptr, 0, 0, 10,
                                            -90, 90 };
constexpr ZclWriteSpec kSensorSpec{ "sensor_used", 0xF000, 0x30, 0, kSensor, sizeof(kSensor) / sizeof(kSensor[0]) };
constexpr ZclWriteSpec kModes4Spec{ "programming_operation_mode", 0x0025, 0x18, 0, kModes4,
                                    sizeof(kModes4) / sizeof(kModes4[0]) };
constexpr ZclWriteSpec kModes2Spec{ "programming_operation_mode", 0x0025, 0x18, 0, kModes2,
                                    sizeof(kModes2) / sizeof(kModes2[0]) };
constexpr ZclWriteSpec kKeypadSpec{ "keypad_lockout", 0x0001, 0x30, 0, kKeypad, sizeof(kKeypad) / sizeof(kKeypad[0]) };
constexpr TzConverter kTzCalibration = zcl_write_tz("hvacThermostat", 0x0201, &kCalibrationSpec);
constexpr TzConverter kTzMinLimit = zcl_write_tz("hvacThermostat", 0x0201, &kMinLimitSpec);
constexpr TzConverter kTzMaxLimit = zcl_write_tz("hvacThermostat", 0x0201, &kMaxLimitSpec);
constexpr TzConverter kTzDeadBand = zcl_write_tz("hvacThermostat", 0x0201, &kDeadBandSpec);
constexpr TzConverter kTzExtCalibration = zcl_write_tz("hvacThermostat", 0x0201, &kExtCalibrationSpec);
constexpr TzConverter kTzSensor = zcl_write_tz("hvacThermostat", 0x0201, &kSensorSpec);
constexpr TzConverter kTzModes4 = zcl_write_tz("hvacThermostat", 0x0201, &kModes4Spec);
constexpr TzConverter kTzModes2 = zcl_write_tz("hvacThermostat", 0x0201, &kModes2Spec);
constexpr TzConverter kTzKeypad = zcl_write_tz("hvacUserInterfaceCfg", 0x0204, &kKeypadSpec);

const FzConverter* const kFzR01[] = {
    &::zhc::generic::kFzThermostat, &kFzTherm4, &kFzUi, &::zhc::generic::kFzBrightness, &kFzAlarmCount,
};
const FzConverter* const kFzRK1[] = {
    &::zhc::generic::kFzThermostat, &kFzTherm4, &kFzUi, &::zhc::generic::kFzBrightness, &kFzAlarmCount,
    &::zhc::generic::kFzOnOff,
};
const FzConverter* const kFzR0b[] = {
    &::zhc::generic::kFzThermostat, &kFzTherm2, &kFzUi, &::zhc::generic::kFzBrightness,
};
const TzConverter* const kTzR01[] = {
    &kTzModes4, &kTzCalibration, &kTzMinLimit, &kTzMaxLimit, &kTzDeadBand, &kTzExtCalibration, &kTzSensor,
    &kTzKeypad, &::zhc::generic::kTzBrightness, &::zhc::generic::kTzThermostat,
};
const TzConverter* const kTzRK1[] = {
    &kTzModes4, &kTzCalibration, &kTzMinLimit, &kTzMaxLimit, &kTzDeadBand, &kTzExtCalibration, &kTzSensor,
    &kTzKeypad, &::zhc::generic::kTzBrightness, &::zhc::generic::kTzOnOff, &::zhc::generic::kTzThermostat,
};
const TzConverter* const kTzR0b[] = {
    &kTzModes2, &kTzCalibration, &kTzMinLimit, &kTzMaxLimit, &kTzDeadBand, &kTzExtCalibration, &kTzSensor,
    &kTzKeypad, &::zhc::generic::kTzBrightness, &::zhc::generic::kTzThermostat,
};

constexpr auto kCfg = ExposeCategory::Config;
#define OS_THERM_EXPOSES(MODE_LABELS)                                                                           \
    {"local_temperature", ExposeType::Numeric, Access::State, "°C", nullptr, nullptr, 0},                      \
    {"current_heating_setpoint", ExposeType::Numeric, Access::StateSet, "°C", nullptr, nullptr, 0,             \
     ExposeCategory::State, 5, 45, 0},                                                                          \
    {"system_mode", ExposeType::Enum, Access::StateSet, nullptr, nullptr, kSystemModes,                        \
     sizeof(kSystemModes) / sizeof(kSystemModes[0])},                                                           \
    {"running_state", ExposeType::Enum, Access::State, nullptr, nullptr, kRunningLabels,                       \
     sizeof(kRunningLabels) / sizeof(kRunningLabels[0])},                                                       \
    {"programming_operation_mode", ExposeType::Enum, Access::StateSet, nullptr, "Programming operation mode",  \
     MODE_LABELS, sizeof(MODE_LABELS) / sizeof(MODE_LABELS[0])},                                                \
    {"local_temperature_calibration", ExposeType::Numeric, Access::StateSet, "°C", nullptr, nullptr, 0, kCfg,  \
     -9, 9, 0},                                                                                                 \
    {"min_heat_setpoint_limit", ExposeType::Numeric, Access::StateSet, "°C", nullptr, nullptr, 0, kCfg, 5, 15, \
     0},                                                                                                        \
    {"max_heat_setpoint_limit", ExposeType::Numeric, Access::StateSet, "°C", nullptr, nullptr, 0, kCfg, 20,    \
     45, 0},                                                                                                    \
    {"outdoor_temperature", ExposeType::Numeric, Access::State, "°C", "Outdoor temperature", nullptr, 0},       \
    {"keypad_lockout", ExposeType::Enum, Access::StateSet, nullptr, "Keypad lockout", kKeypadLabels,           \
     sizeof(kKeypadLabels) / sizeof(kKeypadLabels[0]), kCfg},                                                   \
    {"sensor_used", ExposeType::Enum, Access::StateSet, nullptr, "Temperature sensor used", kSensorLabels,     \
     sizeof(kSensorLabels) / sizeof(kSensorLabels[0]), kCfg},                                                   \
    {"dead_band", ExposeType::Numeric, Access::StateSet, "°C", "Hysteresis (0.5..2.5)", nullptr, 0, kCfg},     \
    {"external_temperature_calibration", ExposeType::Numeric, Access::StateSet, "°C",                          \
     "External sensor calibration", nullptr, 0, kCfg, -9, 9, 0},                                               \
    {"brightness_1", ExposeType::Numeric, Access::StateSet, nullptr, "Display brightness", nullptr, 0, kCfg,   \
     0, 8, 0},                                                                                                  \
    {"brightness_2", ExposeType::Numeric, Access::StateSet, nullptr, "Display brightness (standby)", nullptr,  \
     0, kCfg, 0, 8, 0}
#define OS_ALARM_COUNT_EXPOSE                                                                                   \
    {"alarm_count", ExposeType::Numeric, Access::State, nullptr, "Alarm count", nullptr, 0,                    \
     ExposeCategory::Diagnostic}

constexpr Expose kExpR01[] = { OS_THERM_EXPOSES(kModes4Labels), OS_ALARM_COUNT_EXPOSE };
constexpr Expose kExpRK1[] = {
    OS_THERM_EXPOSES(kModes4Labels), OS_ALARM_COUNT_EXPOSE,
    {"state_1", ExposeType::Binary, Access::StateSet, nullptr, "External relay control", nullptr, 0},
    {"state_2", ExposeType::Binary, Access::StateSet, nullptr, "External relay configuration", nullptr, 0},
};
constexpr Expose kExpR0b[] = { OS_THERM_EXPOSES(kModes2Labels) };
#undef OS_ALARM_COUNT_EXPOSE
#undef OS_THERM_EXPOSES

constexpr ::zhc::EndpointLabel kEndpoints[] = { {"1", 1}, {"2", 2} };
// z2m multiEndpointSkip plus the modern keys declared without endpointNames: bare from either
// endpoint. Only brightness (and the rK1 relay state) carry the endpoint suffix.
constexpr const char* kSkip[] = {
    "local_temperature", "current_heating_setpoint", "occupied_heating_setpoint", "system_mode", "running_state",
    "programming_operation_mode", "local_temperature_calibration", "min_heat_setpoint_limit",
    "max_heat_setpoint_limit", "outdoor_temperature", "keypad_lockout", "sensor_used", "dead_band",
    "external_temperature_calibration", "alarm_count",
};
constexpr BindingSpec kBind[] = { {1, 0x0201}, {1, 0x0008}, {2, 0x0008} };
constexpr BindingSpec kBindRK1[] = { {1, 0x0201}, {1, 0x0008}, {2, 0x0008}, {1, 0x0006}, {2, 0x0006} };
constexpr ReportingSpec kRep[] = {
    {1, 0x0201, 0x0000, 0x29, 0, 3600, 10, 0},   // localTemperature
    {1, 0x0201, 0x0012, 0x29, 0, 3600, 10, 0},   // occupiedHeatingSetpoint
    {1, 0x0201, 0x001C, 0x30, 0, 3600, 0, 0},    // systemMode
    {1, 0x0201, 0x0029, 0x19, 0, 3600, 0, 0},    // runningState
    {1, 0x0201, 0x0025, 0x18, 0, 3600, 0, 0},    // programingOperMode
    {1, 0x0201, 0x0001, 0x29, 0, 3600, 10, 0},   // outdoorTemp
    {1, 0x0201, 0xF000, 0x30, 0, 3600, 1, 0},    // sensorUsed
    {1, 0x0008, 0x0000, 0x20, 5, 3600, 1, 0},    // currentLevel (brightness_1)
    {2, 0x0008, 0x0000, 0x20, 5, 3600, 1, 0},    // currentLevel (brightness_2)
};
constexpr ReportingSpec kRepRK1[] = {
    {1, 0x0201, 0x0000, 0x29, 0, 3600, 10, 0},
    {1, 0x0201, 0x0012, 0x29, 0, 3600, 10, 0},
    {1, 0x0201, 0x001C, 0x30, 0, 3600, 0, 0},
    {1, 0x0201, 0x0029, 0x19, 0, 3600, 0, 0},
    {1, 0x0201, 0x0025, 0x18, 0, 3600, 0, 0},
    {1, 0x0201, 0x0001, 0x29, 0, 3600, 10, 0},
    {1, 0x0201, 0xF000, 0x30, 0, 3600, 1, 0},
    {1, 0x0008, 0x0000, 0x20, 5, 3600, 1, 0},
    {2, 0x0008, 0x0000, 0x20, 5, 3600, 1, 0},
    {1, 0x0006, 0x0000, 0x10, 0, 3600, 0, 0},    // onOff (external relay)
    {2, 0x0006, 0x0000, 0x10, 0, 3600, 0, 0},
};
constexpr const char* kModelsR01[] = { "OS_Thermostat_r01", "OS_Thermostat_r02", "OS_Thermostat_r03",
                                       "OS_Thermostat_r05" };
constexpr WhiteLabel kWlR01[] = {
    {"SlackyDiy", "OS_Thermostat_r02"}, {"SlackyDiy", "OS_Thermostat_r03"}, {"SlackyDiy", "OS_Thermostat_r05"},
};
constexpr const char* kModelsRK1[] = { "OS_Thermostat_rK1" };
constexpr const char* kModelsR0b[] = { "OS_Thermostat_r0b" };

}  // namespace

extern const PreparedDefinition kDef_OS_Thermostat_r01{
    .zigbee_models=kModelsR01, .zigbee_models_count=sizeof(kModelsR01)/sizeof(kModelsR01[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="OS_Thermostat_r01", .vendor="SlackyDiy",
    .meta=nullptr, .exposes=kExpR01, .exposes_count=sizeof(kExpR01)/sizeof(kExpR01[0]),
    .white_labels=kWlR01, .white_labels_count=sizeof(kWlR01)/sizeof(kWlR01[0]),
    .from_zigbee=kFzR01, .from_zigbee_count=sizeof(kFzR01)/sizeof(kFzR01[0]),
    .to_zigbee=kTzR01, .to_zigbee_count=sizeof(kTzR01)/sizeof(kTzR01[0]),
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBind, .bindings_count=sizeof(kBind)/sizeof(kBind[0]),
    .reports=kRep, .reports_count=sizeof(kRep)/sizeof(kRep[0]),
    .endpoint_map=kEndpoints, .endpoint_map_count=sizeof(kEndpoints)/sizeof(kEndpoints[0]),
    .endpoint_skip_keys=kSkip, .endpoint_skip_keys_count=sizeof(kSkip)/sizeof(kSkip[0]),
};

extern const PreparedDefinition kDef_OS_Thermostat_rK1{
    .zigbee_models=kModelsRK1, .zigbee_models_count=sizeof(kModelsRK1)/sizeof(kModelsRK1[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="OS_Thermostat_rK1", .vendor="SlackyDiy",
    .meta=nullptr, .exposes=kExpRK1, .exposes_count=sizeof(kExpRK1)/sizeof(kExpRK1[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFzRK1, .from_zigbee_count=sizeof(kFzRK1)/sizeof(kFzRK1[0]),
    .to_zigbee=kTzRK1, .to_zigbee_count=sizeof(kTzRK1)/sizeof(kTzRK1[0]),
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBindRK1, .bindings_count=sizeof(kBindRK1)/sizeof(kBindRK1[0]),
    .reports=kRepRK1, .reports_count=sizeof(kRepRK1)/sizeof(kRepRK1[0]),
    .endpoint_map=kEndpoints, .endpoint_map_count=sizeof(kEndpoints)/sizeof(kEndpoints[0]),
    .endpoint_skip_keys=kSkip, .endpoint_skip_keys_count=sizeof(kSkip)/sizeof(kSkip[0]),
};

extern const PreparedDefinition kDef_OS_Thermostat_r0b{
    .zigbee_models=kModelsR0b, .zigbee_models_count=sizeof(kModelsR0b)/sizeof(kModelsR0b[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="OS_Thermostat_r0b", .vendor="SlackyDiy",
    .meta=nullptr, .exposes=kExpR0b, .exposes_count=sizeof(kExpR0b)/sizeof(kExpR0b[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFzR0b, .from_zigbee_count=sizeof(kFzR0b)/sizeof(kFzR0b[0]),
    .to_zigbee=kTzR0b, .to_zigbee_count=sizeof(kTzR0b)/sizeof(kTzR0b[0]),
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBind, .bindings_count=sizeof(kBind)/sizeof(kBind[0]),
    .reports=kRep, .reports_count=sizeof(kRep)/sizeof(kRep[0]),
    .endpoint_map=kEndpoints, .endpoint_map_count=sizeof(kEndpoints)/sizeof(kEndpoints[0]),
    .endpoint_skip_keys=kSkip, .endpoint_skip_keys_count=sizeof(kSkip)/sizeof(kSkip[0]),
};

}  // namespace zhc::devices::slacky_diy
