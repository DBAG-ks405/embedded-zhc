// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 3: Tuya TS0601 mmWave human-presence radar family (legacy
// tuya_smart_human_presense_sensor, "tshps" DPs):
//   DP1 presence, DP2 radar_sensitivity, DP3 minimum_range /100,
//   DP4 maximum_range /100, DP9 target_distance /100, DP101 detection_delay /10,
//   DP102 fading_time /10, DP104 illuminance.
// DP103 cli (z2m "not recognize") is skipped. BEST-EFFORT, not hardware-verified.
// z2m v26.139.0 TS0601_smart_human_presence_sensor_1 (tuya.ts:17146): adds
// `_TZE284_xpq2rzhq` and `_TZE200_ikvncluo` (which was mis-ported as a
// tubular-motor cover) and its ZY-M100-L / ZSS-QY-HP white labels.
// z2m v26.139.0 (wave 5, W1 leftovers): the static exposes, the writable
// config DPs (legacy.tz: DP2 radar_sensitivity, DP3 / DP4 ranges x100, DP101
// detection_delay / DP102 fading_time x10), DP6 self_test (tuyaHPSCheckingResult)
// and `_TZE200_ztc6ggyl`, which the hub had as its own TS0601_radar def with
// another DP map (DP4 illuminance, DP9 sensitivity) upstream never had.
#include "definitions/tuya/_shared.hpp"
#include "definitions/tuya/dp.hpp"
#include "definitions/tuya/extend.hpp"
#include "definitions/tuya/factories.hpp"
namespace zhc::devices::tuya {
namespace {
constexpr ::zhc::tuya::TuyaEnumEntry kSelfTest[] = {
    {0, "checking"}, {1, "check_success"}, {2, "check_failure"}, {3, "others"}, {4, "comm_fault"}, {5, "radar_fault"} };
struct cfg { static constexpr ::zhc::tuya::TuyaDpMapEntry e[]={
    ::zhc::tuya::dp::binary(1,"presence"),                // DP1
    ::zhc::tuya::dp::numeric(2,"radar_sensitivity",1),    // DP2
    ::zhc::tuya::dp::numeric(3,"minimum_range",100),      // DP3 /100 m
    ::zhc::tuya::dp::numeric(4,"maximum_range",100),      // DP4 /100 m
    ::zhc::tuya::dp::numeric(9,"target_distance",100),    // DP9 /100 m
    ::zhc::tuya::dp::numeric(101,"detection_delay",10),   // DP101 /10 s
    ::zhc::tuya::dp::numeric(102,"fading_time",10),       // DP102 /10 s
    ::zhc::tuya::dp::numeric(104,"illuminance",1),        // DP104 lux
    // DP6: legacy looks the number up whatever the DP type (R10 W2 pair).
    {6,"self_test",::zhc::TuyaDpType::Numeric,1,kSelfTest,6,::zhc::tuya::kTuyaDpFlagNumericLookup},
    {6,"self_test",::zhc::TuyaDpType::Enum,1,kSelfTest,6}};
    static constexpr ::zhc::tuya::TuyaDatapointMap dp_map{e,sizeof(e)/sizeof(e[0])}; };
using FX=::zhc::tuya::factory::TuyaRw<cfg>;
constexpr const char* kSelfTestOpts[]={"checking","check_success","check_failure","others","comm_fault","radar_fault"};
// The 0.15 m range steps and the 0.1 s delay step do not fit the integer
// expose step: ranges carry no bounds (max 9.5 m), detection_delay 0..10.
constexpr Expose kExp[]={
    {"illuminance",ExposeType::Numeric,Access::State,"lx",nullptr,nullptr,0},
    {"presence",ExposeType::Binary,Access::State,nullptr,nullptr,nullptr,0},
    {"target_distance",ExposeType::Numeric,Access::State,"m","Distance to target",nullptr,0},
    {"radar_sensitivity",ExposeType::Numeric,Access::StateSet,nullptr,"Sensitivity of the radar",nullptr,0,
     ExposeCategory::State,0,9,1},
    {"minimum_range",ExposeType::Numeric,Access::StateSet,"m","Minimum range (0 to 9.5 m)",nullptr,0},
    {"maximum_range",ExposeType::Numeric,Access::StateSet,"m","Maximum range (0 to 9.5 m)",nullptr,0},
    {"detection_delay",ExposeType::Numeric,Access::StateSet,"s","Detection delay",nullptr,0,ExposeCategory::State,0,10,0},
    {"fading_time",ExposeType::Numeric,Access::StateSet,"s","Fading time",nullptr,0,ExposeCategory::State,0,1500,1},
    {"self_test",ExposeType::Enum,Access::State,nullptr,"Self-test result",kSelfTestOpts,6}};
constexpr const char* kM[]={"TS0601"};
constexpr const char* kN[]={
    "_TZE200_holel4dk","_TZE200_ikvncluo","_TZE200_jva8ink8","_TZE200_lyetpprm",
    "_TZE200_sgpeacqp","_TZE200_wukb7rhc","_TZE200_xpq2rzhq","_TZE200_ztc6ggyl","_TZE204_fwondbzy",
    "_TZE204_xpq2rzhq","_TZE204_xsm7l9xa","_TZE204_ztc6ggyl","_TZE284_fwondbzy",
    "_TZE284_xpq2rzhq"};
constexpr WhiteLabel kWL[]={{"Tuya","ZY-M100-L"},{"Moes","ZSS-QY-HP"}};
}
extern const PreparedDefinition kDefTS0601_tshps_radar{
    .zigbee_models=kM,.zigbee_models_count=1,.manufacturer_name_prefix=nullptr,
    .manufacturer_names=kN,.manufacturer_names_count=sizeof(kN)/sizeof(kN[0]),.model="TS0601_radar_presence",
    .vendor="Tuya",.meta=nullptr,.exposes=kExp,.exposes_count=sizeof(kExp)/sizeof(kExp[0]),
    .white_labels=kWL,.white_labels_count=sizeof(kWL)/sizeof(kWL[0]),
    .from_zigbee=FX::fz_list,.from_zigbee_count=FX::fz_count,
    .to_zigbee=FX::tz_list,.to_zigbee_count=FX::tz_count,
    .configure=::zhc::tuya::extend::tuya_base_configure(),.on_event=nullptr };
}  // namespace zhc::devices::tuya
