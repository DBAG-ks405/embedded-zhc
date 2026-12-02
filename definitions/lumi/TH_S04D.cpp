// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 2: Aqara TH-S04D Climate Sensor W100 — hand-ported (z2m v26.139.0).
// • m.temperature / m.humidity, reporting 1 s .. 1 h, change 1: "The W100
//   reports based on its own settings (e.g. temp_threshold), don't filter these".
// • configure binds manuSpecificLumi: "0x0174 and 0x00F7 are only reported when
//   bound" (R11 L6 ruling: the only Lumi def that binds 0xFCC0).
// • lumiAction: genMultistateInput presentValue {hold 0, single 1, double 2,
//   release 255} from plus EP1 / center EP2 / minus EP3 -> `single_plus`, …
//   Decoded here; the shared kFzLumiActionMultistate (owner QBKG11LM) is untouched.
// • manuSpecificLumi settings 0x0162-0x0173, manufacturer code 0x115F.
// Not ported: thermostat mode, PMTSD / climate and the external sensor (R11 L4),
// identify, OTA, and z2m's configure reads of the settings (non-fatal there; a
// ZHAC read step would abort configure).
// z2m-source: lumi.ts #TH-S04D.
#include "definitions/_generic/_shared.hpp"
#include "definitions/lumi/_shared.hpp"

#include <iterator>

namespace zhc::devices::lumi {
namespace {
constexpr std::uint16_t kLumiManu = 0x115F;

// lumiAction({actionLookup: {hold: 0, single: 1, double: 2, release: 255},
// endpointNames: ["plus", "center", "minus"]}).
constexpr std::uint64_t kActionRaw[] = { 0, 1, 2, 255 };
constexpr const char* kActions[] = {   // z2m order: each action x plus / center / minus
    "hold_plus",    "hold_center",    "hold_minus",
    "single_plus",  "single_center",  "single_minus",
    "double_plus",  "double_center",  "double_minus",
    "release_plus", "release_center", "release_minus",
};
static_assert(std::size(kActions) == 3 * std::size(kActionRaw));
bool fz_action(const DecodedMessage& msg, const FzConverter&, const PreparedDefinition&, RuntimeContext&,
               FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const Value* v = msg.payload.find("85");   // presentValue
    if (!v || v->type != ValueType::Uint || msg.src_endpoint < 1 || msg.src_endpoint > 3) return false;
    for (std::size_t i = 0; i < std::size(kActionRaw); ++i) {
        if (v->u != kActionRaw[i]) continue;
        Value a{}; a.type = ValueType::StringRef; a.str = kActions[i * 3 + (msg.src_endpoint - 1)];
        return out.put("action", a);
    }
    return false;   // z2m's lookup throws on other values: nothing is published
}
constexpr FzConverter kFzAction{
    .family            = FrameFamily::Zcl,
    .cluster           = "genMultistateInput",
    .type_mask         = type_bit(MessageType::AttributeReport) | type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_action },
    .user_config       = nullptr,
};

constexpr ::zhc::generic::ZclWriteLookup kSampling[] = { {"low", 1}, {"standard", 2}, {"high", 3}, {"custom", 4} };
constexpr ::zhc::generic::ZclWriteLookup kReportModes[] = {
    {"no", 0}, {"threshold", 1}, {"period", 2}, {"threshold_period", 3} };
constexpr ::zhc::generic::ZclAttrRow kSettingRows[] = {
    { 0x0173, "auto_hide_middle_line", 1, nullptr, 0,
      ::zhc::generic::kZclAttrFlagBool | ::zhc::generic::kZclAttrFlagInvert },   // valueOn [true, 0]
    { 0x0167, "high_temperature", 100 },
    { 0x0166, "low_temperature", 100 },
    { 0x016E, "high_humidity", 100 },
    { 0x016D, "low_humidity", 100 },
    { 0x0170, "sampling", 1, kSampling, std::size(kSampling) },
    { 0x0162, "period", 1000 },
    { 0x0165, "temp_report_mode", 1, kReportModes, std::size(kReportModes) },
    { 0x0163, "temp_period", 1000 },
    { 0x0164, "temp_threshold", 100 },
    { 0x016C, "humi_report_mode", 1, kReportModes, std::size(kReportModes) },
    { 0x016A, "humi_period", 1000 },
    { 0x016B, "humi_threshold", 100 },
};
constexpr ::zhc::generic::ZclAttrMap kSettingMap{ kSettingRows, std::size(kSettingRows), kLumiManu };
constexpr FzConverter kFzSettings = ::zhc::generic::zcl_attr_fz("manuSpecificLumi", &kSettingMap);

// m.numeric scale N writes value x N; a wire value outside z2m's valueMin..valueMax x N is refused.
constexpr ::zhc::generic::ZclWriteSpec scaled(const char* key, std::uint16_t attr, std::uint8_t type,
                                              std::int32_t scale, std::int32_t lo, std::int32_t hi) {
    return ::zhc::generic::ZclWriteSpec{key, attr, type, kLumiManu, nullptr, 0, 0, scale, lo, hi};
}
constexpr ::zhc::generic::ZclWriteSpec kSettingSpecs[] = {
    {"auto_hide_middle_line", 0x0173, 0x10, kLumiManu, nullptr, 0, ::zhc::generic::kZclWriteFlagInvertBool},
    scaled("high_temperature", 0x0167, 0x29, 100, 2600, 6000),
    scaled("low_temperature", 0x0166, 0x29, 100, -2000, 2000),
    scaled("high_humidity", 0x016E, 0x29, 100, 6500, 10000),
    scaled("low_humidity", 0x016D, 0x29, 100, 0, 3000),
    {"sampling", 0x0170, 0x20, kLumiManu, kSampling, std::size(kSampling)},
    scaled("period", 0x0162, 0x23, 1000, 500, 600000),
    {"temp_report_mode", 0x0165, 0x20, kLumiManu, kReportModes, std::size(kReportModes)},
    scaled("temp_period", 0x0163, 0x23, 1000, 1000, 600000),
    scaled("temp_threshold", 0x0164, 0x21, 100, 20, 300),
    {"humi_report_mode", 0x016C, 0x20, kLumiManu, kReportModes, std::size(kReportModes)},
    scaled("humi_period", 0x016A, 0x23, 1000, 1000, 600000),
    scaled("humi_threshold", 0x016B, 0x21, 100, 200, 1000),
};
#define ZHC_W100_TZ(i) ::zhc::generic::zcl_write_tz("manuSpecificLumi", 0xFCC0, &kSettingSpecs[i])
constexpr TzConverter kTzSettings[] = {
    ZHC_W100_TZ(0), ZHC_W100_TZ(1), ZHC_W100_TZ(2), ZHC_W100_TZ(3), ZHC_W100_TZ(4), ZHC_W100_TZ(5), ZHC_W100_TZ(6),
    ZHC_W100_TZ(7), ZHC_W100_TZ(8), ZHC_W100_TZ(9), ZHC_W100_TZ(10), ZHC_W100_TZ(11), ZHC_W100_TZ(12),
};
#undef ZHC_W100_TZ
static_assert(std::size(kTzSettings) == std::size(kSettingSpecs));

const FzConverter* const kFz[] = {
    &::zhc::lumi::kFzLumiBasic,
    &::zhc::lumi::kFzLumiHeartbeat,
    &::zhc::generic::kFzTemperature,
    &::zhc::generic::kFzHumidity,
    &kFzAction,
    &kFzSettings,
};
const TzConverter* const kTz[] = {
    &kTzSettings[0], &kTzSettings[1], &kTzSettings[2], &kTzSettings[3], &kTzSettings[4], &kTzSettings[5],
    &kTzSettings[6], &kTzSettings[7], &kTzSettings[8], &kTzSettings[9], &kTzSettings[10], &kTzSettings[11],
    &kTzSettings[12],
};
static_assert(std::size(kTz) == std::size(kTzSettings));
constexpr const char* kModels[] = { "lumi.sensor_ht.agl001" };

constexpr const char* kSamplingOpts[] = { "low", "standard", "high", "custom" };
constexpr const char* kReportModeOpts[] = { "no", "threshold", "period", "threshold_period" };
// Bounds are int32 (house rule): z2m's 0.5 / 0.1 steps have no step here, fractional minimums round up.
constexpr Expose kExposes[] = {
    {"temperature", ExposeType::Numeric, Access::State, "°C", nullptr, nullptr, 0},
    {"humidity", ExposeType::Numeric, Access::State, "%", nullptr, nullptr, 0},
    {"action", ExposeType::Enum, Access::State, nullptr, nullptr, kActions, std::size(kActions)},
    {"auto_hide_middle_line", ExposeType::Binary, Access::StateSet, nullptr,
     "Applies only when thermostat mode is enabled. True: Hides the middle line after 30 seconds of inactivity. "
     "False: Always displays the middle line.", nullptr, 0, ExposeCategory::Config},
    {"high_temperature", ExposeType::Numeric, Access::StateSet, "°C", "High temperature alert", nullptr, 0,
     ExposeCategory::Config, 26, 60},
    {"low_temperature", ExposeType::Numeric, Access::StateSet, "°C", "Low temperature alert", nullptr, 0,
     ExposeCategory::Config, -20, 20},
    {"high_humidity", ExposeType::Numeric, Access::StateSet, "%", "High humidity alert", nullptr, 0,
     ExposeCategory::Config, 65, 100, 1},
    {"low_humidity", ExposeType::Numeric, Access::StateSet, "%", "Low humidity alert", nullptr, 0,
     ExposeCategory::Config, 0, 30, 1},
    {"sampling", ExposeType::Enum, Access::StateSet, nullptr, "Temperature and Humidity sampling settings",
     kSamplingOpts, std::size(kSamplingOpts), ExposeCategory::Config},
    {"period", ExposeType::Numeric, Access::StateSet, "s", "Sampling period", nullptr, 0,
     ExposeCategory::Config, 1, 600},
    {"temp_report_mode", ExposeType::Enum, Access::StateSet, nullptr, "Temperature reporting mode",
     kReportModeOpts, std::size(kReportModeOpts), ExposeCategory::Config},
    {"temp_period", ExposeType::Numeric, Access::StateSet, "s", "Temperature reporting period", nullptr, 0,
     ExposeCategory::Config, 1, 600, 1},
    {"temp_threshold", ExposeType::Numeric, Access::StateSet, "°C", "Temperature reporting threshold", nullptr, 0,
     ExposeCategory::Config, 1, 3},
    {"humi_report_mode", ExposeType::Enum, Access::StateSet, nullptr, "Humidity reporting mode",
     kReportModeOpts, std::size(kReportModeOpts), ExposeCategory::Config},
    {"humi_period", ExposeType::Numeric, Access::StateSet, "s", "Humidity reporting period", nullptr, 0,
     ExposeCategory::Config, 1, 600, 1},
    {"humi_threshold", ExposeType::Numeric, Access::StateSet, "%", "Humidity reporting threshold", nullptr, 0,
     ExposeCategory::Config, 2, 10},
    {"battery", ExposeType::Numeric, Access::State, "%", nullptr, nullptr, 0},
    {"voltage", ExposeType::Numeric, Access::State, "mV", nullptr, nullptr, 0},
    {"device_temperature", ExposeType::Numeric, Access::State, "°C", nullptr, nullptr, 0},
    {"power_outage_count", ExposeType::Numeric, Access::State, nullptr, nullptr, nullptr, 0},
};

// z2m runs the definition's configure (the 0xFCC0 bind) before the extends' binds.
constexpr BindingSpec kBindings[] = {
    {1, 0xFCC0},
    {1, 0x0402},
    {1, 0x0405},
};
constexpr ReportingSpec kReports[] = {
    {1, 0x0402, 0x0000, 0x29, 1, 3600, 1, 0},   // temperature
    {1, 0x0405, 0x0000, 0x21, 1, 3600, 1, 0},   // humidity
};
}  // namespace

extern const PreparedDefinition kDefTH_S04D{
    .zigbee_models=kModels,.zigbee_models_count=sizeof(kModels)/sizeof(kModels[0]),
    .manufacturer_name_prefix=nullptr,.manufacturer_names=nullptr,.manufacturer_names_count=0,
    .model="TH-S04D",.vendor="Xiaomi",
    .meta=nullptr,.exposes=kExposes,.exposes_count=sizeof(kExposes)/sizeof(kExposes[0]),
    .white_labels=nullptr,.white_labels_count=0,
    .from_zigbee=kFz,.from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz,.to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr,.on_event=nullptr,
    .bindings=kBindings,.bindings_count=sizeof(kBindings)/sizeof(kBindings[0]),
    .reports=kReports,.reports_count=sizeof(kReports)/sizeof(kReports[0]),
};
}  // namespace zhc::devices::lumi
