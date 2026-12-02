// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: easyiot ZB-MPL01 smart plug with metering (new in z2m v26.139.0, fingerprint
// ZB-MPL01 + easyiot). m.onOff with power_on_behavior, m.electricityMeter (power / voltage /
// current on haElectricalMeasurement, energy on seMetering) and easyiotExtend.childLock:
// child_safety_lock on genOnOff 0x8010 (boolean, no reporting).
// Binds genOnOff / seMetering / haElectricalMeasurement and reports onOff (0 / 3600); the
// metering reports z2m scales by the device's divisors are left to the device defaults.
// Not ported: OTA.
// z2m-source: easyiot.ts #ZB-MPL01.
#include "definitions/_generic/_shared.hpp"

namespace zhc::devices::easyiot {
namespace {
constexpr ::zhc::generic::ZclAttrRow kLockRows[] = {
    { 0x8010, "child_safety_lock", 1, nullptr, 0, ::zhc::generic::kZclAttrFlagBool } };
constexpr ::zhc::generic::ZclAttrMap kLockMap{ kLockRows, sizeof(kLockRows) / sizeof(kLockRows[0]) };
constexpr FzConverter kFzLock = ::zhc::generic::zcl_attr_fz("genOnOff", &kLockMap);
constexpr ::zhc::generic::ZclWriteLookup kOnOffWords[] = { {"ON", 1}, {"OFF", 0} };
constexpr ::zhc::generic::ZclWriteSpec kLockSpec{ "child_safety_lock", 0x8010, 0x10, 0, kOnOffWords,
                                                  sizeof(kOnOffWords) / sizeof(kOnOffWords[0]) };
constexpr TzConverter kTzLock = ::zhc::generic::zcl_write_tz("genOnOff", 0x0006, &kLockSpec);

const FzConverter* const kFz[] = {
    &::zhc::generic::kFzOnOff, &::zhc::generic::kFzPowerOnBehavior1, &kFzLock,
    &::zhc::generic::kFzElectricalMeasurement, &::zhc::generic::kFzMetering,
};
const TzConverter* const kTz[] = { &::zhc::generic::kTzOnOff, &::zhc::generic::kTzPowerOnBehavior1, &kTzLock };
constexpr const char* kPob[] = { "off", "on", "toggle", "previous" };
constexpr Expose kExp[] = {
    {"state", ExposeType::Binary, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"power_on_behavior", ExposeType::Enum, Access::StateSet, nullptr, "Controls the behavior when the device is powered on after power loss", kPob,
     sizeof(kPob) / sizeof(kPob[0]), ExposeCategory::Config},
    {"child_safety_lock", ExposeType::Binary, Access::StateSet, nullptr,
     "Enables/disables physical input on the device", nullptr, 0, ExposeCategory::Config},
    {"power", ExposeType::Numeric, Access::State, "W", nullptr, nullptr, 0},
    {"energy", ExposeType::Numeric, Access::State, "kWh", nullptr, nullptr, 0},
    {"voltage", ExposeType::Numeric, Access::State, "V", nullptr, nullptr, 0},
    {"current", ExposeType::Numeric, Access::State, "A", nullptr, nullptr, 0},
};
constexpr BindingSpec kBind[] = { {1, 0x0006}, {1, 0x0702}, {1, 0x0B04} };
constexpr ReportingSpec kRep[] = { {1, 0x0006, 0x0000, 0x10, 0, 3600, 0, 0} };
constexpr const char* kModels[] = { "ZB-MPL01" };
constexpr const char* kManus[] = { "easyiot" };
}  // namespace

extern const PreparedDefinition kDef_ZB_MPL01{
    .zigbee_models=kModels, .zigbee_models_count=sizeof(kModels)/sizeof(kModels[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kManus, .manufacturer_names_count=sizeof(kManus)/sizeof(kManus[0]),
    .model="ZB-MPL01", .vendor="Easyiot",
    .meta=nullptr, .exposes=kExp, .exposes_count=sizeof(kExp)/sizeof(kExp[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBind, .bindings_count=sizeof(kBind)/sizeof(kBind[0]),
    .reports=kRep, .reports_count=sizeof(kRep)/sizeof(kRep[0]),
};

}  // namespace zhc::devices::easyiot
