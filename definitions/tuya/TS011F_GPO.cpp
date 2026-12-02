// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: EyZEE TS011F-GPO double power outlet, TS011F _TZ3000_6ycqll7a
// (z2m v26.139.0). Before this def the plug fell to the single-endpoint
// metering TS011F in tuya/TS011F.cpp.
//
// z2m tuyaOnOff({endpoints [left, right], powerOutageMemory, indicatorMode,
// childLock}) + fromZigbee tuya.fz.datapoints, endpoint {right: 1, left: 2}:
//   state_left / state_right     genOnOff 0x0000 on EP2 / EP1, and Tuya DP1 /
//                                DP2 (decode only: writes go through genOnOff)
//   power_outage_memory          genOnOff 0x8002 {0 off, 1 on, 2 restore}, EP1
//   indicator_mode               genOnOff 0x8001 off / off/on / on/off / on
//   child_lock                   genOnOff 0x8000 bool
// The DP keys already name their outlet and the settings are device-wide, so
// endpoint_skip_keys keeps all of them bare. Upstream suffixes the settings
// with the reporting endpoint (power_outage_memory_right) although it exposes
// them bare; the hub publishes what the exposes promise.
// Configure = magic packet, as upstream (no bind).
// z2m-source: tuya.ts #TS011F-GPO.
#include "definitions/_generic/_shared.hpp"
#include "definitions/tuya/_shared.hpp"
#include "definitions/tuya/dp.hpp"
#include "definitions/tuya/factories.hpp"

namespace zhc::devices::tuya {
namespace {
using ::zhc::generic::ZclAttrMap;
using ::zhc::generic::ZclAttrRow;
using ::zhc::generic::ZclWriteLookup;
using ::zhc::generic::ZclWriteSpec;

struct cfg_gpo {
    static constexpr ::zhc::tuya::TuyaDpMapEntry e[] = {
        ::zhc::tuya::dp::binary(1, "state_left"),
        ::zhc::tuya::dp::binary(2, "state_right"),
    };
    static constexpr ::zhc::tuya::TuyaDatapointMap dp_map{ e, sizeof(e) / sizeof(e[0]) };
};

constexpr ZclWriteLookup kPomLut[] = { {"off", 0}, {"on", 1}, {"restore", 2} };
constexpr ZclAttrRow kRows[] = {
    { 0x8002, "power_outage_memory", 1, kPomLut, 3 },
    { 0x8000, "child_lock", 1, nullptr, 0, ::zhc::generic::kZclAttrFlagBool },
};
constexpr ZclAttrMap kMap{ kRows, 2 };
constexpr FzConverter kFzExtras = ::zhc::generic::zcl_attr_fz("genOnOff", &kMap);
constexpr ZclWriteSpec kSpecPom{ "power_outage_memory", 0x8002, 0x30, 0, kPomLut, 3 };
constexpr TzConverter kTzPom = ::zhc::generic::zcl_write_tz("genOnOff", 0x0006, &kSpecPom, 1);

const FzConverter* const kFz[] = {
    &::zhc::generic::kFzOnOff,
    &kFzExtras,
    &::zhc::tuya::kFzTuyaIndicatorMode,
    &::zhc::tuya::factory::detail::BoundFz<cfg_gpo>::converter,
};
const TzConverter* const kTz[] = {
    &::zhc::generic::kTzOnOff,
    &kTzPom,
    &::zhc::tuya::kTzTuyaIndicatorMode,
    &::zhc::tuya::kTzTuyaChildLock,
};

constexpr const char* kPomOpts[]       = { "on", "off", "restore" };
constexpr const char* kIndicatorOpts[] = { "off", "off/on", "on/off", "on" };
constexpr Expose kExposes[] = {
    {"state_left", ExposeType::Binary, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"state_right", ExposeType::Binary, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"power_outage_memory", ExposeType::Enum, Access::StateSet, nullptr,
     "Recover state after power outage", kPomOpts, 3, ExposeCategory::Config},
    {"indicator_mode", ExposeType::Enum, Access::StateSet, nullptr, "LED indicator mode", kIndicatorOpts, 4,
     ExposeCategory::Config},
    {"child_lock", ExposeType::Binary, Access::StateSet, nullptr,
     "Enables/disables physical input on the device", nullptr, 0},
};

constexpr const char* kModels[] = { "TS011F" };
constexpr const char* kManus[]  = { "_TZ3000_6ycqll7a" };
constexpr ::zhc::EndpointLabel kEndpoints[] = { {"right", 1}, {"left", 2} };
constexpr const char* kSkip[] = {
    "state_left", "state_right", "power_outage_memory", "indicator_mode", "child_lock",
};
}  // namespace

extern const PreparedDefinition kDef_TS011F_GPO{
    .zigbee_models=kModels, .zigbee_models_count=sizeof(kModels)/sizeof(kModels[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kManus, .manufacturer_names_count=sizeof(kManus)/sizeof(kManus[0]),
    .model="TS011F-GPO", .vendor="EyZEE",
    .meta=nullptr, .exposes=kExposes, .exposes_count=sizeof(kExposes)/sizeof(kExposes[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr, .on_event=nullptr,
    .config_steps=::zhc::tuya::kConfigStepsTuyaMagicPacket,
    .config_steps_count=::zhc::tuya::kConfigStepsTuyaMagicPacketCount,
    .endpoint_map=kEndpoints, .endpoint_map_count=sizeof(kEndpoints)/sizeof(kEndpoints[0]),
    .endpoint_skip_keys=kSkip, .endpoint_skip_keys_count=sizeof(kSkip)/sizeof(kSkip[0]),
};

}  // namespace zhc::devices::tuya
