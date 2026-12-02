// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: HOBEIAN ZG-205Z/A 5.8/24 GHz human-presence radar (z2m v26.139.0).
// Fingerprints as upstream: TS0225 x {_TZE200_2aaelwxk, _TZE200_crq3r3la,
// _TZD200_sjq0qok6, _TZD200_1a9lu9iy}, CK-BL702-MWS-01(7016) x {HOBEIAN,
// _TZE200_crq3r3la}, and zigbeeModel ZG-205Z/A / HS205Z/A / HS205Z (any
// manufacturer: the HYSYIOT HS205Z/A white label). Up to v26.139 the hub
// claimed TS0601 _TZE200_crq3r3la instead, which upstream never listed.
// tuyaBase({dp}): DP1 presence, DP2/105/109 large/medium/small sensitivity,
// DP4/104/108 large/medium/small detection distance /100, DP101 motion_state
// {none 0, large 1, medium 2, small 3, far 4, near 5}, DP102 fading_time,
// DP106 illuminance, DP107 indicator, DP122 target_distance /100, DP123
// minimum_range /100. Configure = magic packet. The 0.01 m distance steps do
// not fit the integer expose step; bounds kept, step unset.
// z2m-source: hobeian.ts #ZG-205Z/A.
#include "definitions/tuya/_shared.hpp"
#include "definitions/tuya/dp.hpp"
#include "definitions/tuya/extend.hpp"
#include "definitions/tuya/factories.hpp"
namespace zhc::devices::tuya {
namespace {
constexpr ::zhc::tuya::TuyaEnumEntry kMotionState[] = {
    {0, "none"}, {1, "large"}, {2, "medium"}, {3, "small"}, {4, "far"}, {5, "near"} };
struct cfg {
    static constexpr ::zhc::tuya::TuyaDpMapEntry e[] = {
        ::zhc::tuya::dp::binary(1, "presence"),
        ::zhc::tuya::dp::numeric(2, "large_motion_detection_sensitivity", 1),
        ::zhc::tuya::dp::numeric(4, "large_motion_detection_distance", 100),
        ::zhc::tuya::dp::enum_lookup(101, "motion_state", kMotionState, 6),
        ::zhc::tuya::dp::numeric(102, "fading_time", 1),
        ::zhc::tuya::dp::numeric(104, "medium_motion_detection_distance", 100),
        ::zhc::tuya::dp::numeric(105, "medium_motion_detection_sensitivity", 1),
        ::zhc::tuya::dp::numeric(106, "illuminance", 1),
        ::zhc::tuya::dp::binary(107, "indicator"),
        ::zhc::tuya::dp::numeric(108, "small_detection_distance", 100),
        ::zhc::tuya::dp::numeric(109, "small_detection_sensitivity", 1),
        ::zhc::tuya::dp::numeric(122, "target_distance", 100),
        ::zhc::tuya::dp::numeric(123, "minimum_range", 100),
    };
    static constexpr ::zhc::tuya::TuyaDatapointMap dp_map{ e, sizeof(e) / sizeof(e[0]) };
};
using FX = ::zhc::tuya::factory::TuyaRw<cfg>;

constexpr const char* kMotionOpts[] = { "none", "small", "medium", "large", "far", "near" };
constexpr Expose kExp[] = {
    {"presence", ExposeType::Binary, Access::State, nullptr, nullptr, nullptr, 0},
    {"motion_state", ExposeType::Enum, Access::State, nullptr, "State of the motion", kMotionOpts, 6},
    {"target_distance", ExposeType::Numeric, Access::State, "m", "Distance to target", nullptr, 0},
    {"illuminance", ExposeType::Numeric, Access::State, "lx", nullptr, nullptr, 0},
    {"large_motion_detection_sensitivity", ExposeType::Numeric, Access::StateSet, nullptr,
     "Motion detection sensitivity", nullptr, 0, ExposeCategory::State, 0, 10, 1},
    {"large_motion_detection_distance", ExposeType::Numeric, Access::StateSet, "m",
     "Motion detection distance", nullptr, 0, ExposeCategory::State, 0, 10, 0},
    {"fading_time", ExposeType::Numeric, Access::StateSet, "s",
     "For how much time presence should stay true after detecting it", nullptr, 0,
     ExposeCategory::State, 0, 28800, 1},
    {"medium_motion_detection_distance", ExposeType::Numeric, Access::StateSet, "m",
     "Medium motion detection distance", nullptr, 0, ExposeCategory::State, 0, 6, 0},
    {"medium_motion_detection_sensitivity", ExposeType::Numeric, Access::StateSet, nullptr,
     "Medium motion detection sensitivity", nullptr, 0, ExposeCategory::State, 0, 10, 1},
    {"indicator", ExposeType::Binary, Access::StateSet, nullptr, "LED indicator", nullptr, 0},
    {"small_detection_distance", ExposeType::Numeric, Access::StateSet, "m",
     "Small detection distance", nullptr, 0, ExposeCategory::State, 0, 6, 0},
    {"small_detection_sensitivity", ExposeType::Numeric, Access::StateSet, nullptr,
     "Small detection sensitivity", nullptr, 0, ExposeCategory::State, 0, 10, 1},
    {"minimum_range", ExposeType::Numeric, Access::StateSet, "m", "Minimum range", nullptr, 0,
     ExposeCategory::State, 0, 6, 0},
};
constexpr WhiteLabel kWL[] = { {"HYSYIOT", "HS205Z/A"} };
constexpr const char* kMTs0225[] = { "TS0225" };
constexpr const char* kNTs0225[] = { "_TZE200_2aaelwxk", "_TZE200_crq3r3la", "_TZD200_sjq0qok6", "_TZD200_1a9lu9iy" };
constexpr const char* kMCk[]     = { "CK-BL702-MWS-01(7016)" };
constexpr const char* kNCk[]     = { "HOBEIAN", "_TZE200_crq3r3la" };
constexpr const char* kMZm[]     = { "ZG-205Z/A", "HS205Z/A", "HS205Z" };
}  // namespace

// Shared by the three defs below: the gated twins (TS0225 / CK-BL702 under their manufacturer gate) and the
// ungated zigbeeModel def all answer to the HYSYIOT white-label pairs; Pass 0 picks the first in registry order.
constexpr FingerprintPair kFp_ZG_205Z_A[] = { {"HS205Z/A", "HYSYIOT"}, {"HS205Z", "HYSYIOT"} };

extern const PreparedDefinition kDef_ZG_205Z_A_TS0225{
    .zigbee_models=kMTs0225,.zigbee_models_count=sizeof(kMTs0225)/sizeof(kMTs0225[0]),.manufacturer_name_prefix=nullptr,
    .manufacturer_names=kNTs0225,.manufacturer_names_count=sizeof(kNTs0225)/sizeof(kNTs0225[0]),
    .model="ZG-205Z/A",.vendor="HOBEIAN",.meta=nullptr,
    .exposes=kExp,.exposes_count=sizeof(kExp)/sizeof(kExp[0]),
    .white_labels=kWL,.white_labels_count=sizeof(kWL)/sizeof(kWL[0]),
    .from_zigbee=FX::fz_list,.from_zigbee_count=FX::fz_count,
    .to_zigbee=FX::tz_list,.to_zigbee_count=FX::tz_count,
    .configure=::zhc::tuya::extend::tuya_base_configure(),.on_event=nullptr,
    .config_steps=::zhc::tuya::kConfigStepsTuyaMagicPacket,
    .config_steps_count=::zhc::tuya::kConfigStepsTuyaMagicPacketCount,
    .fingerprints=kFp_ZG_205Z_A, .fingerprints_count=sizeof(kFp_ZG_205Z_A)/sizeof(kFp_ZG_205Z_A[0]),
};

extern const PreparedDefinition kDef_ZG_205Z_A_CK{
    .zigbee_models=kMCk,.zigbee_models_count=sizeof(kMCk)/sizeof(kMCk[0]),.manufacturer_name_prefix=nullptr,
    .manufacturer_names=kNCk,.manufacturer_names_count=sizeof(kNCk)/sizeof(kNCk[0]),
    .model="ZG-205Z/A",.vendor="HOBEIAN",.meta=nullptr,
    .exposes=kExp,.exposes_count=sizeof(kExp)/sizeof(kExp[0]),
    .white_labels=kWL,.white_labels_count=sizeof(kWL)/sizeof(kWL[0]),
    .from_zigbee=FX::fz_list,.from_zigbee_count=FX::fz_count,
    .to_zigbee=FX::tz_list,.to_zigbee_count=FX::tz_count,
    .configure=::zhc::tuya::extend::tuya_base_configure(),.on_event=nullptr,
    .config_steps=::zhc::tuya::kConfigStepsTuyaMagicPacket,
    .config_steps_count=::zhc::tuya::kConfigStepsTuyaMagicPacketCount,
    .fingerprints=kFp_ZG_205Z_A, .fingerprints_count=sizeof(kFp_ZG_205Z_A)/sizeof(kFp_ZG_205Z_A[0]),
};

extern const PreparedDefinition kDef_ZG_205Z_A_zm{
    .zigbee_models=kMZm,.zigbee_models_count=sizeof(kMZm)/sizeof(kMZm[0]),.manufacturer_name_prefix=nullptr,
    .manufacturer_names=nullptr,.manufacturer_names_count=0,
    .model="ZG-205Z/A",.vendor="HOBEIAN",.meta=nullptr,
    .exposes=kExp,.exposes_count=sizeof(kExp)/sizeof(kExp[0]),
    .white_labels=kWL,.white_labels_count=sizeof(kWL)/sizeof(kWL[0]),
    .from_zigbee=FX::fz_list,.from_zigbee_count=FX::fz_count,
    .to_zigbee=FX::tz_list,.to_zigbee_count=FX::tz_count,
    .configure=::zhc::tuya::extend::tuya_base_configure(),.on_event=nullptr,
    .config_steps=::zhc::tuya::kConfigStepsTuyaMagicPacket,
    .config_steps_count=::zhc::tuya::kConfigStepsTuyaMagicPacketCount,
    .fingerprints=kFp_ZG_205Z_A, .fingerprints_count=sizeof(kFp_ZG_205Z_A)/sizeof(kFp_ZG_205Z_A[0]),
};

}  // namespace zhc::devices::tuya
