// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: easyiot ZB-SW01..04 and Lerlink ZB-SW01..04 1-4 channel relays (new in z2m v26.139.0,
// fingerprints ZB-SW0n + easyiot / Lerlink). Until this port they fell to the eWeLink ZB-SW0n
// defs, which keep their own fingerprints (manufacturer-gated matches win here).
// Endpoints l1..ln: per channel state, power_on_behavior (genOnOff 0x4003), child_safety_lock
// (genOnOff 0x8010) and switch_mode (genOnOff 0x8011; ON decouples the button from the relay).
// z2m sets configureReporting: false and binds nothing; neither does this port.
// Not ported: OTA.
// z2m-source: easyiot.ts #ZB-SW01_easyiot..#ZB-SW04_easyiot, #ZB-SW01_Lerlink..#ZB-SW04_Lerlink.
#include "definitions/_generic/_shared.hpp"

namespace zhc::devices::easyiot {
namespace {
constexpr ::zhc::generic::ZclAttrRow kRelayRows[] = {
    { 0x8010, "child_safety_lock", 1, nullptr, 0, ::zhc::generic::kZclAttrFlagBool },
    { 0x8011, "switch_mode", 1, nullptr, 0, ::zhc::generic::kZclAttrFlagBool },
};
constexpr ::zhc::generic::ZclAttrMap kRelayMap{ kRelayRows, sizeof(kRelayRows) / sizeof(kRelayRows[0]) };
constexpr FzConverter kFzRelay = ::zhc::generic::zcl_attr_fz("genOnOff", &kRelayMap);
constexpr ::zhc::generic::ZclWriteLookup kOnOffWords[] = { {"ON", 1}, {"OFF", 0} };
constexpr ::zhc::generic::ZclWriteSpec kLockSpec{ "child_safety_lock", 0x8010, 0x10, 0, kOnOffWords,
                                                  sizeof(kOnOffWords) / sizeof(kOnOffWords[0]) };
constexpr ::zhc::generic::ZclWriteSpec kModeSpec{ "switch_mode", 0x8011, 0x10, 0, kOnOffWords,
                                                  sizeof(kOnOffWords) / sizeof(kOnOffWords[0]) };
constexpr TzConverter kTzLock = ::zhc::generic::zcl_write_tz("genOnOff", 0x0006, &kLockSpec);
constexpr TzConverter kTzMode = ::zhc::generic::zcl_write_tz("genOnOff", 0x0006, &kModeSpec);

const FzConverter* const kFz[] = { &::zhc::generic::kFzOnOff, &::zhc::generic::kFzPowerOnBehavior1, &kFzRelay };
const TzConverter* const kTz[] = {
    &::zhc::generic::kTzOnOff, &::zhc::generic::kTzPowerOnBehavior1, &kTzLock, &kTzMode,
};
constexpr const char* kPob[] = { "off", "on", "toggle", "previous" };

#define SW_CHANNEL(N)                                                                                       \
    {"state_l" #N, ExposeType::Binary, Access::StateSet, nullptr, nullptr, nullptr, 0},                     \
    {"power_on_behavior_l" #N, ExposeType::Enum, Access::StateSet, nullptr, nullptr, kPob,                  \
     sizeof(kPob) / sizeof(kPob[0]), ExposeCategory::Config},                                               \
    {"child_safety_lock_l" #N, ExposeType::Binary, Access::StateSet, nullptr,                              \
     "Enables/disables physical input on the device", nullptr, 0, ExposeCategory::Config},                \
    {"switch_mode_l" #N, ExposeType::Binary, Access::StateSet, nullptr,                                    \
     "When ON, the button is decoupled from the relay and acts as a wireless switch", nullptr, 0,          \
     ExposeCategory::Config}
constexpr Expose kExp1[] = { SW_CHANNEL(1) };
constexpr Expose kExp2[] = { SW_CHANNEL(1), SW_CHANNEL(2) };
constexpr Expose kExp3[] = { SW_CHANNEL(1), SW_CHANNEL(2), SW_CHANNEL(3) };
constexpr Expose kExp4[] = { SW_CHANNEL(1), SW_CHANNEL(2), SW_CHANNEL(3), SW_CHANNEL(4) };
#undef SW_CHANNEL
constexpr ::zhc::EndpointLabel kEp1[] = { {"l1", 1} };
constexpr ::zhc::EndpointLabel kEp2[] = { {"l1", 1}, {"l2", 2} };
constexpr ::zhc::EndpointLabel kEp3[] = { {"l1", 1}, {"l2", 2}, {"l3", 3} };
constexpr ::zhc::EndpointLabel kEp4[] = { {"l1", 1}, {"l2", 2}, {"l3", 3}, {"l4", 4} };
constexpr const char* kModels1[] = { "ZB-SW01" };
constexpr const char* kModels2[] = { "ZB-SW02" };
constexpr const char* kModels3[] = { "ZB-SW03" };
constexpr const char* kModels4[] = { "ZB-SW04" };
constexpr const char* kManusEasyiot[] = { "easyiot" };
constexpr const char* kManusLerlink[] = { "Lerlink" };
}  // namespace

extern const PreparedDefinition kDef_ZB_SW01_easyiot{
    .zigbee_models=kModels1, .zigbee_models_count=sizeof(kModels1)/sizeof(kModels1[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kManusEasyiot, .manufacturer_names_count=sizeof(kManusEasyiot)/sizeof(kManusEasyiot[0]),
    .model="ZB-SW01_easyiot", .vendor="Easyiot",
    .meta=nullptr, .exposes=kExp1, .exposes_count=sizeof(kExp1)/sizeof(kExp1[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr, .on_event=nullptr,
    .endpoint_map=kEp1, .endpoint_map_count=sizeof(kEp1)/sizeof(kEp1[0]),
};

extern const PreparedDefinition kDef_ZB_SW02_easyiot{
    .zigbee_models=kModels2, .zigbee_models_count=sizeof(kModels2)/sizeof(kModels2[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kManusEasyiot, .manufacturer_names_count=sizeof(kManusEasyiot)/sizeof(kManusEasyiot[0]),
    .model="ZB-SW02_easyiot", .vendor="Easyiot",
    .meta=nullptr, .exposes=kExp2, .exposes_count=sizeof(kExp2)/sizeof(kExp2[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr, .on_event=nullptr,
    .endpoint_map=kEp2, .endpoint_map_count=sizeof(kEp2)/sizeof(kEp2[0]),
};

extern const PreparedDefinition kDef_ZB_SW03_easyiot{
    .zigbee_models=kModels3, .zigbee_models_count=sizeof(kModels3)/sizeof(kModels3[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kManusEasyiot, .manufacturer_names_count=sizeof(kManusEasyiot)/sizeof(kManusEasyiot[0]),
    .model="ZB-SW03_easyiot", .vendor="Easyiot",
    .meta=nullptr, .exposes=kExp3, .exposes_count=sizeof(kExp3)/sizeof(kExp3[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr, .on_event=nullptr,
    .endpoint_map=kEp3, .endpoint_map_count=sizeof(kEp3)/sizeof(kEp3[0]),
};

extern const PreparedDefinition kDef_ZB_SW04_easyiot{
    .zigbee_models=kModels4, .zigbee_models_count=sizeof(kModels4)/sizeof(kModels4[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kManusEasyiot, .manufacturer_names_count=sizeof(kManusEasyiot)/sizeof(kManusEasyiot[0]),
    .model="ZB-SW04_easyiot", .vendor="Easyiot",
    .meta=nullptr, .exposes=kExp4, .exposes_count=sizeof(kExp4)/sizeof(kExp4[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr, .on_event=nullptr,
    .endpoint_map=kEp4, .endpoint_map_count=sizeof(kEp4)/sizeof(kEp4[0]),
};

extern const PreparedDefinition kDef_ZB_SW01_Lerlink{
    .zigbee_models=kModels1, .zigbee_models_count=sizeof(kModels1)/sizeof(kModels1[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kManusLerlink, .manufacturer_names_count=sizeof(kManusLerlink)/sizeof(kManusLerlink[0]),
    .model="ZB-SW01_Lerlink", .vendor="Lerlink",
    .meta=nullptr, .exposes=kExp1, .exposes_count=sizeof(kExp1)/sizeof(kExp1[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr, .on_event=nullptr,
    .endpoint_map=kEp1, .endpoint_map_count=sizeof(kEp1)/sizeof(kEp1[0]),
};

extern const PreparedDefinition kDef_ZB_SW02_Lerlink{
    .zigbee_models=kModels2, .zigbee_models_count=sizeof(kModels2)/sizeof(kModels2[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kManusLerlink, .manufacturer_names_count=sizeof(kManusLerlink)/sizeof(kManusLerlink[0]),
    .model="ZB-SW02_Lerlink", .vendor="Lerlink",
    .meta=nullptr, .exposes=kExp2, .exposes_count=sizeof(kExp2)/sizeof(kExp2[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr, .on_event=nullptr,
    .endpoint_map=kEp2, .endpoint_map_count=sizeof(kEp2)/sizeof(kEp2[0]),
};

extern const PreparedDefinition kDef_ZB_SW03_Lerlink{
    .zigbee_models=kModels3, .zigbee_models_count=sizeof(kModels3)/sizeof(kModels3[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kManusLerlink, .manufacturer_names_count=sizeof(kManusLerlink)/sizeof(kManusLerlink[0]),
    .model="ZB-SW03_Lerlink", .vendor="Lerlink",
    .meta=nullptr, .exposes=kExp3, .exposes_count=sizeof(kExp3)/sizeof(kExp3[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr, .on_event=nullptr,
    .endpoint_map=kEp3, .endpoint_map_count=sizeof(kEp3)/sizeof(kEp3[0]),
};

extern const PreparedDefinition kDef_ZB_SW04_Lerlink{
    .zigbee_models=kModels4, .zigbee_models_count=sizeof(kModels4)/sizeof(kModels4[0]),
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kManusLerlink, .manufacturer_names_count=sizeof(kManusLerlink)/sizeof(kManusLerlink[0]),
    .model="ZB-SW04_Lerlink", .vendor="Lerlink",
    .meta=nullptr, .exposes=kExp4, .exposes_count=sizeof(kExp4)/sizeof(kExp4[0]),
    .white_labels=nullptr, .white_labels_count=0,
    .from_zigbee=kFz, .from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz, .to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr, .on_event=nullptr,
    .endpoint_map=kEp4, .endpoint_map_count=sizeof(kEp4)/sizeof(kEp4[0]),
};

}  // namespace zhc::devices::easyiot
