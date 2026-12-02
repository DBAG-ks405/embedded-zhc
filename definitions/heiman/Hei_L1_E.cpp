// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: Heiman L1-E smart water leakage sensor (new in z2m v26.139.0). m.battery (reported
// 1 h .. MAX) + m.iasZoneAlarm water_leak (alarm_1, battery_low), and heimanClusterSpecial (0xFC90,
// mfg 0x120B) like the D1-E: alarm_indicator on indicatorLightLevelControlOf1 0x1004 (u8, written
// with default response) and the reported_packages / rejoin_count / reboot_count counters.
// Not ported: identify.
// z2m-source: heiman.ts #L1-E.
#include "definitions/_generic/_shared.hpp"
#include "definitions/heiman/_shared.hpp"

namespace zhc::devices::heiman {
namespace {
using ::zhc::heiman::kHeimanMfgCode;
constexpr ::zhc::generic::ZclAttrRow kSpecialRows[] = {
    { 0x1004, "alarm_indicator", 1, nullptr, 0, ::zhc::generic::kZclAttrFlagBool },
    { 0x001B, "reported_packages" },
    { 0x001A, "rejoin_count" },
    { 0x0019, "reboot_count" },
};
constexpr ::zhc::generic::ZclAttrMap kSpecialMap{ kSpecialRows, sizeof(kSpecialRows) / sizeof(kSpecialRows[0]),
                                                  kHeimanMfgCode };
constexpr FzConverter kFzSpecial = ::zhc::generic::zcl_attr_fz("heimanClusterSpecial", &kSpecialMap);
constexpr ::zhc::generic::ZclWriteSpec kAlarmIndicatorSpec{ "alarm_indicator", 0x1004, 0x20, kHeimanMfgCode, nullptr,
                                                             0, ::zhc::generic::kZclWriteFlagDefaultResponse };
constexpr TzConverter kTzAlarmIndicator = ::zhc::generic::zcl_write_tz("heimanClusterSpecial", 0xFC90,
                                                                       &kAlarmIndicatorSpec);
const FzConverter* const kFz[] = {
    &::zhc::generic::kFzBattery,
    &::zhc::generic::kFzIasWaterLeakAlarm,
    &kFzSpecial,
};
const TzConverter* const kTz[] = { &kTzAlarmIndicator };
constexpr Expose kExp[] = {
    {"battery", ExposeType::Numeric, Access::State, "%", nullptr, nullptr, 0},
    {"water_leak", ExposeType::Binary, Access::State, nullptr, nullptr, nullptr, 0},
    {"battery_low", ExposeType::Binary, Access::State, nullptr, nullptr, nullptr, 0},
    {"alarm_indicator", ExposeType::Binary, Access::StateSet, nullptr, "Enable/disable the indicator on product",
     nullptr, 0},
    {"reported_packages", ExposeType::Numeric, Access::State, nullptr,
     "For diagnostic purpose, how many zigbee packages the product reported in a day", nullptr, 0,
     ExposeCategory::Diagnostic, 0, 60000, 0},
    {"rejoin_count", ExposeType::Numeric, Access::State, nullptr,
     "For diagnostic purpose, how many times the product rejoined the zigbee network", nullptr, 0,
     ExposeCategory::Diagnostic, 0, 60000, 0},
    {"reboot_count", ExposeType::Numeric, Access::State, nullptr,
     "For diagnostic purpose, how many times the product rebooted", nullptr, 0,
     ExposeCategory::Diagnostic, 0, 60000, 0},
};
constexpr BindingSpec kBind[] = { {1, 0x0001}, {1, 0xFC90} };
constexpr ReportingSpec kRep[] = { {1, 0x0001, 0x0021, 0x20, 3600, 65000, 0, 0} };
constexpr const char* kModels[] = { "L1-E" };
}  // namespace

extern const PreparedDefinition kDef_L1_E{
    .zigbee_models=kModels, .zigbee_models_count=sizeof(kModels)/sizeof(kModels[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr, .manufacturer_names_count=0,
    .model="L1-E", .vendor="Heiman",
    .meta=nullptr, .exposes=kExp, .exposes_count=sizeof(kExp)/sizeof(kExp[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr, .on_event=nullptr,
    .bindings=kBind, .bindings_count=sizeof(kBind)/sizeof(kBind[0]),
    .reports=kRep, .reports_count=sizeof(kRep)/sizeof(kRep[0]),
};

}  // namespace zhc::devices::heiman
