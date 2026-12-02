// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 2: Tuya TS0505B RGB+CCT light (z2m TS0505B_1, zigbeeModel TS0505B).
// z2m tuyaLight({colorTemp: {range: [153, 500]}, color: true}): light with
// color_temp 153-500 and color_xy, Tuya's 0xF000 brightness reports, effect,
// do_not_disturb and color_power_on_behavior; tuyaLight turns
// power_on_behavior off. color_mode as z2m's fz.color_colortemp publishes it
// (z2m has no expose for it; listed so the hub shows it). For eight
// manufacturers z2m sets moveToLevelWithOnOffDisable ("moveToLevelWithOnOff
// seems to be broken, leading to the light randomly switching off for levels
// lower than some threshold"): their brightness goes out as moveToLevel —
// second definition.
// Not ported: applyRedFix (nudges Home Assistant's exact red 0.701/0.299),
// the TS0505B_1 transition workaround (ZHAC sends no transition), the
// colorCapabilities cache, power source "when unknown".
// z2m-source: tuya.ts #TS0505B_1 (v26.105.0).
//
// Skydance WZ5_dim_2 (TS0505B _TZB210_3zfp8mki, z2m v26.139.0, at the end):
// tuyaLight({colorTemp [153, 500], color {modes [hs]}}) with toZigbee
// [tz.on_off, tzLocal.led_control]. The controller has separate colour and
// white channels and genLevelCtrl only drives the white one, so led_control
// keeps a colour mode: color_temp switches to white (moveToColorTemp),
// a colour to colour (Tuya 0xE1 tuyaMoveToHueAndSaturationBrightness2: hue
// u16 degrees, saturation u16 0..1000, brightness u16 0..1000); brightness
// goes out as moveToLevel in white mode, as 0xE1 with the last colour in
// colour mode. Mode, hue, saturation and brightness are what the hub last
// sent, kept in DeviceRuntimeState::scratch[0..5] (lost on restart: white
// mode, hue 0, saturation 100, brightness 254 then, upstream's defaults).
// Gaps: the 0xF0 tuyaRgbMode switch upstream sends before the first command
// in a new mode (one frame per key here), the device's own reports do not
// move the remembered mode / colour (z2m reads its state), and upstream's
// transtime 0.1 is 0 on the wire as here. color_hs and color_hex take the
// colour path; the other colour keys fall to the generic kTzColor, which also
// gives the hub's colour card its write access.
#include <cstdlib>
#include <cstring>
#include "definitions/_generic/_shared.hpp"
#include "definitions/tuya/_shared.hpp"   // kReportsLightRGBCCT_1ep, tuyaLight extras
#include "zhc/color_hex.hpp"
#include "zhc/runtime/dispatch.hpp"
#include "zhc/runtime/store.hpp"
namespace zhc::devices::tuya {
namespace {
const FzConverter* const kFz[] = {
    &::zhc::generic::kFzOnOff, &::zhc::generic::kFzBrightness,
    &::zhc::tuya::kFzTuyaBrightness,
    &::zhc::generic::kFzColorTemperature, &::zhc::generic::kFzColor };
const TzConverter* const kTz[] = {
    &::zhc::generic::kTzOnOff, &::zhc::generic::kTzBrightness,
    &::zhc::generic::kTzColorTemp, &::zhc::generic::kTzColor,
    &::zhc::generic::kTzEffect, &::zhc::generic::kTzEffectColorLoop,
    &::zhc::tuya::kTzTuyaDoNotDisturb, &::zhc::tuya::kTzTuyaColorPowerOnBehavior };
const TzConverter* const kTzMoveToLevel[] = {
    &::zhc::generic::kTzOnOff, &::zhc::generic::kTzBrightnessMoveToLevel,
    &::zhc::generic::kTzColorTemp, &::zhc::generic::kTzColor,
    &::zhc::generic::kTzEffect, &::zhc::generic::kTzEffectColorLoop,
    &::zhc::tuya::kTzTuyaDoNotDisturb, &::zhc::tuya::kTzTuyaColorPowerOnBehavior };
constexpr const char* kModels[] = { "TS0505B" };
constexpr const char* kManusMoveToLevel[] = {
    "_TZB210_uoiqhjqe", "_TZB210_417ikxay", "_TZB210_qzsxaqqe",
    "_TZB210_u3ri0968", "_TZB210_rs0ufzwg", "_TZ3210_mja6r5ix",
    "_TZB210_yatkpuha",     // MiBoxer E3-ZR (z2m v26.133.0, #13627)
    "_TZB210_wy1pyu1q" };   // MiBoxer E3-ZR (z2m v26.139.0, z2m#33830)

constexpr const char* kEffects[] = {
    "blink", "breathe", "okay", "channel_change", "finish_effect", "stop_effect",
    "colorloop", "stop_colorloop" };
constexpr const char* kColorPowerOn[] = { "initial", "previous", "customized" };
// do_not_disturb / color_power_on_behavior: settings the light never reports.
// StateSet as z2m (its convertSet hands the value back as state), so the hub
// shows what was set last.
constexpr Expose kExposes[] = {
    {"state", ExposeType::Binary, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"brightness", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"color_temp", ExposeType::Numeric, Access::StateSet, "mired", nullptr, nullptr, 0,
     ExposeCategory::State, 153, 500, 1},
    {"color_x", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"color_y", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    // Which of the above the light shows: hs / xy / color_temp (kFzColor).
    {"color_mode", ExposeType::Enum, Access::State, nullptr, nullptr, ::zhc::generic::kColorModes, 3},
    {"effect", ExposeType::Enum, Access::Set, nullptr, "Triggers an effect on the light",
     kEffects, 8},
    {"do_not_disturb", ExposeType::Binary, Access::StateSet, nullptr, nullptr, nullptr, 0,
     ExposeCategory::Config},
    {"color_power_on_behavior", ExposeType::Enum, Access::StateSet, nullptr, "Power on behavior state",
     kColorPowerOn, 3, ExposeCategory::Config},
};

constexpr BindingSpec kBindings[] = {
    {1, 0x0006},
    {1, 0x0008},
    {1, 0x0300},
};

// z2m TS0505B_1 white labels.
constexpr WhiteLabel kWhiteLabels[] = {
    {"Mercator Ikuü", "SMD4106W-RGB-ZB"},
    {"Tuya", "A5C-21F7-01"},
    {"Mercator Ikuü", "S9E27LED9W-RGB-Z"},
    {"Hatsy", "SDL-312Z"},
    {"Aldi", "L122CB63H11A9.0W"},
    {"Lidl", "14153706L"},
    {"Zemismart", "LXZB-ZB-09A"},
    {"Feconn", "FE-GU10-5W"},
    {"Nedis", "ZBLC1E14"},
    {"Emos", "GoSmart ZQZ516R"},
    {"Emos", "GoSmart ZQZ322R"},
    {"Aldi", "L122FF63H11A5.0W"},
    {"Aldi", "L122AA63H11A6.5W"},
    {"Aldi", "C422AC11D41H140.0W"},
    {"Aldi", "C422AC14D41H140.0W"},
    {"Lidl", "14156506L"},
    {"Lidl", "HG08010"},
    {"Lidl", "HG08008"},
    {"Lidl", "14158704L"},
    {"Lidl", "14158804L"},
    {"Lidl", "HG07834A/HG09155A/HG08131A"},
    {"Lidl", "HG07834B/HG09155B/HG08131B"},
    {"Lidl", "HG07834B"},
    {"Lidl", "HG08131C"},
    {"Lidl", "HG07834C/HG09155C/HG08131C"},
    {"Lidl", "HG08383B"},
    {"Lidl", "HG08383A"},
    {"Garza Smart", "Garza-Standard-A60"},
    {"UR Lighting", "TH008L10RGBCCT"},
    {"Lidl", "HG08007"},
    {"Lidl", "399629_2110"},
    {"Nous", "P3Z"},
    {"Nous", "P4Z"},
    {"Nous", "P8Z"},
    {"Moes", "ZLD-RCW_1"},
    {"Moes", "ZB-TD5-RCW-GU10"},
    {"Moes", "ZB-TDA9-RCW-E27-MS"},
    {"Moes", "ZB-TDA14-RCW-E27-MS"},
    {"Moes", "ZB-LZD10-RCW"},
    {"Moes", "ZB-TDC6-RCW-E14"},
    {"Moes", "ZB-TDD6-RCW-4"},
    {"Moes", "ZB-TD6-RCW-GX53-MS"},
    {"MiBoxer", "E3-ZR"},
    {"MiBoxer", "SZ5"},
    {"MiBoxer", "FUT037Z+"},
    {"MiBoxer", "FUT039Z"},
    {"MiBoxer", "FUT066Z"},
    {"MiBoxer", "FUT068ZR"},
    {"MiBoxer", "FUT103ZR"},
    {"MiBoxer", "FUT105ZR"},
    {"MiBoxer", "FUT106ZR"},
    {"Tuya", "TS0505B_1_1"},
    {"MiBoxer", "FUTC11ZR"},
    {"TechToy", "_TZ3210_iw0zkcu8"},
    {"LUUMR", "10010128"},
    {"KOJIMA", "GX53-RGB-WW-CW-7W-ZGB"},
};
}  // namespace

// Reporting: onOff + currentLevel + colorTemperature + currentX + currentY
// (kReportsLightRGBCCT_1ep); every reported cluster is bound on EP1.
extern const PreparedDefinition kDefTS0505B{
    .zigbee_models=kModels,.zigbee_models_count=1,
    .manufacturer_name_prefix=nullptr,.manufacturer_names=nullptr,.manufacturer_names_count=0,
    .model="TS0505B",.vendor="Tuya",
    .meta=nullptr,.exposes=kExposes,.exposes_count=sizeof(kExposes)/sizeof(kExposes[0]),
    .white_labels=kWhiteLabels,.white_labels_count=sizeof(kWhiteLabels)/sizeof(kWhiteLabels[0]),
    .from_zigbee=kFz,.from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTz,.to_zigbee_count=sizeof(kTz)/sizeof(kTz[0]),
    .configure=nullptr,.on_event=nullptr,
    .bindings=kBindings,.bindings_count=sizeof(kBindings)/sizeof(kBindings[0]),
    .reports=::zhc::tuya::kReportsLightRGBCCT_1ep,
    .reports_count=::zhc::tuya::kReportsLightRGBCCT_1ep_count,
};

extern const PreparedDefinition kDefTS0505B_moveToLevel{
    .zigbee_models=kModels,.zigbee_models_count=1,
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kManusMoveToLevel,
    .manufacturer_names_count=sizeof(kManusMoveToLevel)/sizeof(kManusMoveToLevel[0]),
    .model="TS0505B",.vendor="Tuya",
    .meta=nullptr,.exposes=kExposes,.exposes_count=sizeof(kExposes)/sizeof(kExposes[0]),
    .white_labels=nullptr,.white_labels_count=0,
    .from_zigbee=kFz,.from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTzMoveToLevel,.to_zigbee_count=sizeof(kTzMoveToLevel)/sizeof(kTzMoveToLevel[0]),
    .configure=nullptr,.on_event=nullptr,
    .bindings=kBindings,.bindings_count=sizeof(kBindings)/sizeof(kBindings[0]),
    .reports=::zhc::tuya::kReportsLightRGBCCT_1ep,
    .reports_count=::zhc::tuya::kReportsLightRGBCCT_1ep_count,
};

// ── Skydance WZ5_dim_2 ──────────────────────────────────────────────────────
namespace {
constexpr std::uint8_t kWzWhite = 1, kWzColour = 2;
struct WzMem {   // scratch[0..5]
    std::uint8_t  mode = 0;       // 0 unknown (= white), kWzWhite, kWzColour
    std::uint16_t hue = 0;        // degrees
    std::uint8_t  sat = 100;      // percent
    std::uint8_t  bri = 254;
};
WzMem wz_load(RuntimeContext& ctx) {
    WzMem m{};
    if (const auto* st = ctx.device_state()) {
        const auto& b = st->scratch;
        m.mode = b[0];
        if (b[4] & 1) { m.hue = static_cast<std::uint16_t>(b[1] | (b[2] << 8)); m.sat = b[3]; }
        if (b[4] & 2) m.bri = b[5];
    }
    return m;
}
void wz_store(RuntimeContext& ctx, const WzMem& m, bool colour, bool bri) {
    auto* st = ctx.device_state();
    if (!st) return;
    auto& b = st->scratch;
    b[0] = m.mode;
    if (colour) { b[1] = m.hue & 0xFF; b[2] = m.hue >> 8; b[3] = m.sat; b[4] |= 1; }
    if (bri) { b[5] = m.bri; b[4] |= 2; }
}
bool wz_number(const Value& v, double& out) {
    if      (v.type == ValueType::Int)   out = static_cast<double>(v.i);
    else if (v.type == ValueType::Uint)  out = static_cast<double>(v.u);
    else if (v.type == ValueType::Float) out = v.f;
    else return false;
    return out == out;   // not NaN
}
bool wz_header(std::span<std::uint8_t> out, std::uint8_t cmd, std::size_t payload, std::size_t& out_size) {
    if (out.size() < 3 + payload) return false;
    out[0] = 0x01; out[1] = 0x00; out[2] = cmd;   // cluster-specific, client to server; tsn patched by the sender
    out_size = 3 + payload;
    return true;
}
void wz_put16(std::span<std::uint8_t> out, std::size_t at, std::uint16_t v) {
    out[at] = static_cast<std::uint8_t>(v & 0xFF);
    out[at + 1] = static_cast<std::uint8_t>(v >> 8);
}
// 0xE1: hue, saturation 0..1000, brightness 0..1000 (utils.mapNumberRange, rounded).
bool wz_colour_frame(const WzMem& m, std::span<std::uint8_t> out, std::size_t& out_size) {
    if (!wz_header(out, 0xE1, 6, out_size)) return false;
    wz_put16(out, 3, m.hue);
    wz_put16(out, 5, static_cast<std::uint16_t>(m.sat * 10));
    wz_put16(out, 7, static_cast<std::uint16_t>((m.bri * 1000 + 127) / 254));
    return true;
}
// "h,s": hue 0..360, saturation 0..100.
bool wz_parse_hs(const char* s, float& h, float& sat) {
    if (!s) return false;
    char* end = nullptr;
    h = std::strtof(s, &end);
    if (end == s || *end != ',') return false;
    const char* p = end + 1;
    sat = std::strtof(p, &end);
    if (end == p || *end != '\0') return false;
    return h >= 0.0f && h <= 360.0f && sat >= 0.0f && sat <= 100.0f;
}

// White mode: brightness -> genLevelCtrl moveToLevel. Colour mode: not claimed.
bool tz_wz_level(std::string_view, const Value& in, const TzConverter&, const PreparedDefinition&,
                 RuntimeContext& ctx, std::span<std::uint8_t> out, std::size_t& out_size) {
    out_size = 0;
    WzMem m = wz_load(ctx);
    if (m.mode == kWzColour) return false;
    double v = 0;
    if (!wz_number(in, v)) return false;
    m.bri = static_cast<std::uint8_t>(v < 0 ? 0 : v > 254 ? 254 : v + 0.5);
    if (!wz_header(out, 0x00, 5, out_size)) return false;
    out[3] = m.bri;
    out[4] = 0x00; out[5] = 0x00;   // transtime
    out[6] = 0x00; out[7] = 0x00;   // optionsMask, optionsOverride
    m.mode = kWzWhite;
    wz_store(ctx, m, false, true);
    return true;
}

// color_temp (-> white), color_hs / color_hex (-> colour), brightness in colour mode.
bool tz_wz_colour(std::string_view key, const Value& in, const TzConverter&, const PreparedDefinition&,
                  RuntimeContext& ctx, std::span<std::uint8_t> out, std::size_t& out_size) {
    out_size = 0;
    WzMem m = wz_load(ctx);
    if (key == "color_temp") {
        double v = 0;
        if (!wz_number(in, v) || v < 0 || v > 0xFFFF) return false;
        if (!wz_header(out, 0x0A, 6, out_size)) return false;   // moveToColorTemp
        wz_put16(out, 3, static_cast<std::uint16_t>(v + 0.5));
        out[5] = 0x00; out[6] = 0x00; out[7] = 0x00; out[8] = 0x00;
        m.mode = kWzWhite;
        wz_store(ctx, m, false, false);
        return true;
    }
    if (key == "brightness") {
        if (m.mode != kWzColour) return false;
        double v = 0;
        if (!wz_number(in, v)) return false;
        m.bri = static_cast<std::uint8_t>(v < 0 ? 0 : v > 254 ? 254 : v + 0.5);
        if (!wz_colour_frame(m, out, out_size)) return false;
        wz_store(ctx, m, false, true);
        return true;
    }
    float h = 0, sat = 0;
    if (key == "color_hs") {
        if (in.type != ValueType::StringRef || !wz_parse_hs(in.str, h, sat)) return false;
    } else if (key == "color_hex") {
        ::zhc::color::Rgb rgb{};
        if (in.type != ValueType::StringRef || !::zhc::color::parse_hex(in.str, rgb)) return false;
        if (rgb.r == 0 && rgb.g == 0 && rgb.b == 0) return false;   // black has no colour
        ::zhc::color::rgb_to_hs(rgb, h, sat);
        sat *= 100.0f;
    } else {
        return false;
    }
    m.hue = static_cast<std::uint16_t>(h);                  // whole degrees, as the u16 wire field
    m.sat = static_cast<std::uint8_t>(sat + 0.5f);
    m.mode = kWzColour;
    if (!wz_colour_frame(m, out, out_size)) return false;
    wz_store(ctx, m, true, false);
    return true;
}

constexpr TzConverter kTzWzLevel{
    .key = "brightness", .cluster = "genLevelCtrl", .cluster_id = 0x0008,
    .command_id = 0x00, .fn = &tz_wz_level, .user_config = nullptr };
constexpr TzConverter kTzWzColour{
    .key = nullptr, .cluster = "lightingColorCtrl", .cluster_id = 0x0300,
    .command_id = 0xE1, .fn = &tz_wz_colour, .user_config = nullptr };
const TzConverter* const kTzWz[] = {
    &::zhc::generic::kTzOnOff, &kTzWzLevel, &kTzWzColour, &::zhc::generic::kTzColor,
    &::zhc::generic::kTzEffect, &::zhc::generic::kTzEffectColorLoop,
    &::zhc::tuya::kTzTuyaDoNotDisturb, &::zhc::tuya::kTzTuyaColorPowerOnBehavior };
constexpr Expose kExposesWz[] = {
    {"state", ExposeType::Binary, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"brightness", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"color_temp", ExposeType::Numeric, Access::StateSet, "mired", nullptr, nullptr, 0,
     ExposeCategory::State, 153, 500, 1},
    {"color_hs", ExposeType::Numeric, Access::StateSet, nullptr, nullptr, nullptr, 0},
    {"color_mode", ExposeType::Enum, Access::State, nullptr, nullptr, ::zhc::generic::kColorModes, 3},
    {"effect", ExposeType::Enum, Access::Set, nullptr, "Triggers an effect on the light",
     kEffects, 8},
    {"do_not_disturb", ExposeType::Binary, Access::StateSet, nullptr, nullptr, nullptr, 0,
     ExposeCategory::Config},
    {"color_power_on_behavior", ExposeType::Enum, Access::StateSet, nullptr, "Power on behavior state",
     kColorPowerOn, 3, ExposeCategory::Config},
};
constexpr const char* kManusWz[] = { "_TZB210_3zfp8mki" };
}  // namespace

extern const PreparedDefinition kDef_WZ5_dim_2{
    .zigbee_models=kModels,.zigbee_models_count=1,
    .manufacturer_name_prefix=nullptr,
    .manufacturer_names=kManusWz,.manufacturer_names_count=sizeof(kManusWz)/sizeof(kManusWz[0]),
    .model="WZ5_dim_2",.vendor="Skydance",
    .meta=nullptr,.exposes=kExposesWz,.exposes_count=sizeof(kExposesWz)/sizeof(kExposesWz[0]),
    .white_labels=nullptr,.white_labels_count=0,
    .from_zigbee=kFz,.from_zigbee_count=sizeof(kFz)/sizeof(kFz[0]),
    .to_zigbee=kTzWz,.to_zigbee_count=sizeof(kTzWz)/sizeof(kTzWz[0]),
    .configure=nullptr,.on_event=nullptr,
    .bindings=kBindings,.bindings_count=sizeof(kBindings)/sizeof(kBindings[0]),
    .reports=::zhc::tuya::kReportsLightRGBCCT_1ep,
    .reports_count=::zhc::tuya::kReportsLightRGBCCT_1ep_count,
};
}
