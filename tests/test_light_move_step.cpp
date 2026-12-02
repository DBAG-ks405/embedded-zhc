// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// z2m light converters beyond set-a-value: brightness / color_temp / hue /
// saturation move and step, and color_temp_startup (write + report).
//
// Frames are checked byte for byte: header 0x11 0x00 <cmd>, then the payload,
// which for every command ends with optionsMask / optionsOverride 00 00 (z2m
// sends them). Rates, limits and read-backs are z2m toZigbee.ts' (v26.139.0):
//   light_brightness_step 940, light_brightness_move 986, light_colortemp_step
//   1013, light_colortemp_move 1049, light_hue_saturation_step 1187,
//   light_hue_saturation_move 1217, light_colortemp_startup 1429;
// payload layouts are herdsman cluster.ts (genLevelCtrl 728-825,
// lightingColorCtrl 3898-4199).

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <span>

#include "definitions/_generic/_shared.hpp"
#include "zhc/runtime/definition.hpp"
#include "zhc/runtime/dispatch.hpp"
#include "zhc/types.hpp"
#include "zhc/zcl/decoder.hpp"

using namespace zhc;
using zhc::generic::kFzColorTempStartup;
using zhc::generic::kTzBrightness;
using zhc::generic::kTzBrightnessMove;
using zhc::generic::kTzBrightnessStep;
using zhc::generic::kTzColorTempMove;
using zhc::generic::kTzColorTempStartup;
using zhc::generic::kTzColorTempStep;
using zhc::generic::kTzHueSatMove;
using zhc::generic::kTzHueSatStep;
using zhc::generic::kTzOnOff;

namespace {

int g_fail = 0;
#define CHECK(c)                                                                   \
    do {                                                                           \
        if (!(c)) { std::printf("    FAIL line %d: %s\n", __LINE__, #c); ++g_fail; } \
    } while (0)

Value str(const char* s) { Value v{}; v.type = ValueType::StringRef; v.str = s; return v; }
Value uns(std::uint64_t u) { Value v{}; v.type = ValueType::Uint; v.u = u; return v; }
Value sgn(std::int64_t i) { Value v{}; v.type = ValueType::Int; v.i = i; return v; }
Value flt(float f) { Value v{}; v.type = ValueType::Float; v.f = f; return v; }
Value boolean(bool b) { Value v{}; v.type = ValueType::Bool; v.b = b; return v; }

struct Rig {
    RuntimeContext ctx{};
    std::uint8_t   buf[16]{};
    TzDispatchResult send(const PreparedDefinition& def, const char* key, const Value& v) {
        std::memset(buf, 0xEE, sizeof buf);
        return dispatch_to_zigbee(def, key, v, ctx, buf);
    }
};

// A cluster-specific command frame: 11 00 <cmd> <payload>.
bool frame_is(const TzDispatchResult& r, const std::uint8_t* buf, std::uint16_t cluster,
              std::uint8_t cmd, std::initializer_list<std::uint8_t> payload) {
    if (!r.ok || r.cluster_id != cluster || r.frame_size != 3 + payload.size()) return false;
    if (buf[0] != 0x11 || buf[1] != 0x00 || buf[2] != cmd) return false;
    std::size_t i = 3;
    for (std::uint8_t b : payload)
        if (buf[i++] != b) return false;
    return true;
}

// A whole frame, for the attribute write (frame control 0x10).
bool raw_is(const TzDispatchResult& r, const std::uint8_t* buf, std::uint16_t cluster,
            std::initializer_list<std::uint8_t> bytes) {
    if (!r.ok || r.cluster_id != cluster || r.frame_size != bytes.size()) return false;
    std::size_t i = 0;
    for (std::uint8_t b : bytes)
        if (buf[i++] != b) return false;
    return true;
}

// The read-back a result asks for: `n` reads (cluster, attr) after `delay` ms.
struct Rd { std::uint16_t cluster, attr; };
bool reads_are(const TzDispatchResult& r, std::uint16_t delay, std::initializer_list<Rd> want) {
    if (r.read_back.count != want.size() || r.read_back.delay_ms != delay) return false;
    std::size_t i = 0;
    for (const Rd& w : want) {
        if (r.read_back.cluster[i] != w.cluster || r.read_back.attr[i] != w.attr) return false;
        ++i;
    }
    return true;
}
bool no_reads(const TzDispatchResult& r) { return r.read_back.count == 0; }

constexpr std::uint16_t kOnOff = 0x0006, kLevel = 0x0008, kColorCtrl = 0x0300;
// Attributes the read-backs name.
constexpr std::uint16_t kAttrOnOff = 0x0000, kAttrCurrentLevel = 0x0000;
constexpr std::uint16_t kAttrHue = 0x0000, kAttrSat = 0x0001, kAttrColorTemp = 0x0007, kAttrColorMode = 0x0008;

const TzConverter* const kAllTz[] = {
    &kTzBrightnessMove, &kTzBrightnessStep, &kTzColorTempMove, &kTzColorTempStep,
    &kTzHueSatMove,     &kTzHueSatStep,     &kTzColorTempStartup,
};
const TzConverter* const kPlainTz[] = { &kTzOnOff, &kTzBrightness, &kTzBrightnessMove, &kTzHueSatMove };
const FzConverter* const kFz[]      = { &kFzColorTempStartup };

// z2m `color_temp` of 158..495 mired, as a definition declares it.
const Expose kCt158[] = {
    {"color_temp", ExposeType::Numeric, Access::StateSet, "mired", nullptr, nullptr, 0,
     ExposeCategory::State, 158, 495, 1},
};
// A color_temp expose with no bounds (0/0 = unset), and no expose at all.
const Expose kCtUnset[] = {
    {"color_temp", ExposeType::Numeric, Access::StateSet, "mired", nullptr, nullptr, 0},
};

template <std::size_t N>
PreparedDefinition def_of(const TzConverter* const (&tz)[N], const Expose* ex = nullptr, std::uint8_t n = 0) {
    PreparedDefinition d{};
    d.to_zigbee       = tz;
    d.to_zigbee_count = static_cast<std::uint8_t>(N);
    d.exposes         = ex;
    d.exposes_count   = n;
    return d;
}

// ── color_temp_startup ───────────────────────────────────────────────

void startup_number_clamped() {
    Rig g; auto def = def_of(kAllTz, kCt158, 1);
    // Below the range: the minimum. Write attributes: 10 00 02, attr 0x4010 LE, type 0x21 (u16), value LE.
    auto lo = g.send(def, "color_temp_startup", uns(100));
    CHECK(raw_is(lo, g.buf, kColorCtrl, {0x10, 0x00, 0x02, 0x10, 0x40, 0x21, 158, 0x00}));
    CHECK(lo.command_id == 0x02);
    CHECK(no_reads(lo));
    // Inside: as given. Above: the maximum (495 = 0x01EF).
    CHECK(raw_is(g.send(def, "color_temp_startup", uns(300)), g.buf, kColorCtrl,
                 {0x10, 0x00, 0x02, 0x10, 0x40, 0x21, 0x2C, 0x01}));
    CHECK(raw_is(g.send(def, "color_temp_startup", uns(600)), g.buf, kColorCtrl,
                 {0x10, 0x00, 0x02, 0x10, 0x40, 0x21, 0xEF, 0x01}));
    CHECK(raw_is(g.send(def, "color_temp_startup", uns(65000)), g.buf, kColorCtrl,
                 {0x10, 0x00, 0x02, 0x10, 0x40, 0x21, 0xEF, 0x01}));
    // A negative number and a decimal.
    CHECK(raw_is(g.send(def, "color_temp_startup", sgn(-5)), g.buf, kColorCtrl,
                 {0x10, 0x00, 0x02, 0x10, 0x40, 0x21, 158, 0x00}));
    CHECK(raw_is(g.send(def, "color_temp_startup", flt(300.4f)), g.buf, kColorCtrl,
                 {0x10, 0x00, 0x02, 0x10, 0x40, 0x21, 0x2C, 0x01}));
}

void startup_presets() {
    Rig g; auto def = def_of(kAllTz, kCt158, 1);
    // warm 454 = 0x01C6, neutral 370 = 0x0172, cool 250 = 0xFA (toZigbee.ts:1433).
    CHECK(raw_is(g.send(def, "color_temp_startup", str("warm")), g.buf, kColorCtrl,
                 {0x10, 0x00, 0x02, 0x10, 0x40, 0x21, 0xC6, 0x01}));
    CHECK(raw_is(g.send(def, "color_temp_startup", str("neutral")), g.buf, kColorCtrl,
                 {0x10, 0x00, 0x02, 0x10, 0x40, 0x21, 0x72, 0x01}));
    CHECK(raw_is(g.send(def, "color_temp_startup", str("cool")), g.buf, kColorCtrl,
                 {0x10, 0x00, 0x02, 0x10, 0x40, 0x21, 0xFA, 0x00}));
    // warmest / coolest are the def's ends; previous is 0xFFFF, never clamped.
    CHECK(raw_is(g.send(def, "color_temp_startup", str("warmest")), g.buf, kColorCtrl,
                 {0x10, 0x00, 0x02, 0x10, 0x40, 0x21, 0xEF, 0x01}));
    CHECK(raw_is(g.send(def, "color_temp_startup", str("coolest")), g.buf, kColorCtrl,
                 {0x10, 0x00, 0x02, 0x10, 0x40, 0x21, 158, 0x00}));
    CHECK(raw_is(g.send(def, "color_temp_startup", str("previous")), g.buf, kColorCtrl,
                 {0x10, 0x00, 0x02, 0x10, 0x40, 0x21, 0xFF, 0xFF}));
    CHECK(raw_is(g.send(def, "color_temp_startup", uns(65535)), g.buf, kColorCtrl,
                 {0x10, 0x00, 0x02, 0x10, 0x40, 0x21, 0xFF, 0xFF}));
    // A preset is clamped like a number: warm 454 on a light that ends at 370.
    static const Expose k370[] = {
        {"color_temp", ExposeType::Numeric, Access::StateSet, "mired", nullptr, nullptr, 0,
         ExposeCategory::State, 153, 370, 1}};
    auto narrow = def_of(kAllTz, k370, 1);
    CHECK(raw_is(g.send(narrow, "color_temp_startup", str("warm")), g.buf, kColorCtrl,
                 {0x10, 0x00, 0x02, 0x10, 0x40, 0x21, 0x72, 0x01}));
    // An unknown word is refused.
    CHECK(!g.send(def, "color_temp_startup", str("hot")).ok);
}

// No range on the definition: z2m's default for a color_temp expose, 150..500
// (exposes.ts withColorTemp: `range = [150, 500]`).
void startup_default_range() {
    Rig g;
    auto none  = def_of(kAllTz);
    auto unset = def_of(kAllTz, kCtUnset, 1);
    for (const PreparedDefinition* d : {&none, &unset}) {
        CHECK(raw_is(g.send(*d, "color_temp_startup", uns(100)), g.buf, kColorCtrl,
                     {0x10, 0x00, 0x02, 0x10, 0x40, 0x21, 150, 0x00}));
        CHECK(raw_is(g.send(*d, "color_temp_startup", uns(900)), g.buf, kColorCtrl,
                     {0x10, 0x00, 0x02, 0x10, 0x40, 0x21, 0xF4, 0x01}));
        CHECK(raw_is(g.send(*d, "color_temp_startup", str("warmest")), g.buf, kColorCtrl,
                     {0x10, 0x00, 0x02, 0x10, 0x40, 0x21, 0xF4, 0x01}));
        CHECK(raw_is(g.send(*d, "color_temp_startup", str("coolest")), g.buf, kColorCtrl,
                     {0x10, 0x00, 0x02, 0x10, 0x40, 0x21, 150, 0x00}));
    }
}

void fz_startup() {
    PreparedDefinition def{};
    def.from_zigbee       = kFz;
    def.from_zigbee_count = 1;
    // lightingColorCtrl report: attr 0x4010 type 0x21 = 300.
    static const std::uint8_t report[] = {0x18, 0x01, 0x0A, 0x10, 0x40, 0x21, 0x2C, 0x01};
    InboundApsFrame raw{};
    raw.cluster_id = kColorCtrl; raw.src_endpoint = 1; raw.dst_endpoint = 1; raw.linkquality = 0xC8;
    raw.data = std::span<const std::uint8_t>(report, sizeof report);
    DecodedMessage msg{};
    CHECK(decode_frame(raw, {}, msg));
    RuntimeContext ctx{};
    DispatchResult out = dispatch_from_zigbee(msg, {}, def, raw, ctx);
    const Value* v = out.merged.find("color_temp_startup");
    CHECK(out.any_matched && v && v->type == ValueType::Uint && v->u == 300);

    // The answer to a read is the same: readResponse, status 0, type 0x21 = 0xFFFF (previous).
    static const std::uint8_t resp[] = {0x18, 0x02, 0x01, 0x10, 0x40, 0x00, 0x21, 0xFF, 0xFF};
    raw.data = std::span<const std::uint8_t>(resp, sizeof resp);
    DecodedMessage msg2{};
    CHECK(decode_frame(raw, {}, msg2));
    DispatchResult out2 = dispatch_from_zigbee(msg2, {}, def, raw, ctx);
    const Value* v2 = out2.merged.find("color_temp_startup");
    CHECK(v2 && v2->type == ValueType::Uint && v2->u == 0xFFFF);

    // A report of another attribute of the cluster is not ours.
    static const std::uint8_t other[] = {0x18, 0x03, 0x0A, 0x07, 0x00, 0x21, 0xFA, 0x00};
    raw.data = std::span<const std::uint8_t>(other, sizeof other);
    DecodedMessage msg3{};
    CHECK(decode_frame(raw, {}, msg3));
    DispatchResult out3 = dispatch_from_zigbee(msg3, {}, def, raw, ctx);
    CHECK(!out3.merged.find("color_temp_startup"));
}

// ── brightness move / step ───────────────────────────────────────────

void brightness_move_up() {
    Rig g; auto def = def_of(kAllTz);
    // move 0x01: movemode u8 (0 up), rate u8, options 00 00.
    auto r = g.send(def, "brightness_move", uns(50));
    CHECK(frame_is(r, g.buf, kLevel, 0x01, {0x00, 50, 0x00, 0x00}));
    CHECK(no_reads(r));
    CHECK(frame_is(g.send(def, "brightness_move", sgn(-30)), g.buf, kLevel, 0x01, {0x01, 30, 0x00, 0x00}));
    CHECK(frame_is(g.send(def, "brightness_move", uns(255)), g.buf, kLevel, 0x01, {0x00, 255, 0x00, 0x00}));
    // A decimal rounds to the nearest rate.
    CHECK(frame_is(g.send(def, "brightness_move", flt(49.6f)), g.buf, kLevel, 0x01, {0x00, 50, 0x00, 0x00}));
    CHECK(frame_is(g.send(def, "brightness_move", flt(-30.4f)), g.buf, kLevel, 0x01, {0x01, 30, 0x00, 0x00}));
}

void brightness_move_onoff_down() {
    Rig g; auto def = def_of(kAllTz);
    // moveWithOnOff 0x05: same payload.
    CHECK(frame_is(g.send(def, "brightness_move_onoff", sgn(-30)), g.buf, kLevel, 0x05, {0x01, 30, 0x00, 0x00}));
    CHECK(frame_is(g.send(def, "brightness_move_onoff", uns(50)), g.buf, kLevel, 0x05, {0x00, 50, 0x00, 0x00}));
}

void brightness_move_stop() {
    Rig g; auto def = def_of(kAllTz);
    // stop 0x03: options only. Then genOnOff onOff and genLevelCtrl currentLevel are read after 500 ms.
    auto r = g.send(def, "brightness_move", str("stop"));
    CHECK(frame_is(r, g.buf, kLevel, 0x03, {0x00, 0x00}));
    CHECK(reads_are(r, 500, {{kOnOff, kAttrOnOff}, {kLevel, kAttrCurrentLevel}}));
    // The number 0 stops too, and so does it on the on/off key.
    auto z = g.send(def, "brightness_move", uns(0));
    CHECK(frame_is(z, g.buf, kLevel, 0x03, {0x00, 0x00}));
    CHECK(reads_are(z, 500, {{kOnOff, kAttrOnOff}, {kLevel, kAttrCurrentLevel}}));
    auto o = g.send(def, "brightness_move_onoff", str("stop"));
    CHECK(frame_is(o, g.buf, kLevel, 0x03, {0x00, 0x00}));
    CHECK(reads_are(o, 500, {{kOnOff, kAttrOnOff}, {kLevel, kAttrCurrentLevel}}));
    // A move after a stop asks for nothing: no read-back leaks from the stop.
    CHECK(no_reads(g.send(def, "brightness_move", uns(50))));
}

void brightness_step_transition() {
    Rig g; auto def = def_of(kAllTz);
    g.ctx.transition_ds = 10;
    // step 0x02: stepmode u8 (0 up), stepsize u8, transtime u16 LE, options 00 00.
    auto r = g.send(def, "brightness_step", uns(20));
    CHECK(frame_is(r, g.buf, kLevel, 0x02, {0x00, 20, 0x0A, 0x00, 0x00, 0x00}));
    CHECK(no_reads(r));
    // stepWithOnOff 0x06, down.
    CHECK(frame_is(g.send(def, "brightness_step_onoff", sgn(-20)), g.buf, kLevel, 0x06,
                   {0x01, 20, 0x0A, 0x00, 0x00, 0x00}));
    // Without a transition: 0.
    g.ctx.transition_ds = kTransitionUnset;
    CHECK(frame_is(g.send(def, "brightness_step", uns(20)), g.buf, kLevel, 0x02,
                   {0x00, 20, 0x00, 0x00, 0x00, 0x00}));
    // A step of 0 moves nothing (stepmode 1, as z2m's `value > 0 ? 0 : 1`) and reads currentLevel back.
    auto z = g.send(def, "brightness_step", uns(0));
    CHECK(frame_is(z, g.buf, kLevel, 0x02, {0x01, 0, 0x00, 0x00, 0x00, 0x00}));
    CHECK(reads_are(z, 0, {{kLevel, kAttrCurrentLevel}}));
}

void brightness_step_out_of_range() {
    Rig g; auto def = def_of(kAllTz);
    auto r = g.send(def, "brightness_step", uns(300));
    CHECK(!r.ok && r.frame_size == 0 && no_reads(r));
    CHECK(!g.send(def, "brightness_step", sgn(-300)).ok);
    CHECK(!g.send(def, "brightness_step_onoff", uns(256)).ok);
    CHECK(!g.send(def, "brightness_move", uns(256)).ok);
    CHECK(!g.send(def, "brightness_move_onoff", sgn(-256)).ok);
    CHECK(frame_is(g.send(def, "brightness_step", uns(255)), g.buf, kLevel, 0x02,
                   {0x00, 255, 0x00, 0x00, 0x00, 0x00}));
}

// ── color_temp move / step ───────────────────────────────────────────

void color_temp_move_up() {
    Rig g; auto def = def_of(kAllTz);
    // moveColorTemp 0x4B: movemode u8, rate u16, minimum u16, maximum u16, options 00 00.
    // A number: min 0, max 600 (= 0x0258), mode 1 up / 3 down (toZigbee.ts:1056-1057, 1083-1094).
    auto r = g.send(def, "color_temp_move", uns(50));
    CHECK(frame_is(r, g.buf, kColorCtrl, 0x4B, {0x01, 0x32, 0x00, 0x00, 0x00, 0x58, 0x02, 0x00, 0x00}));
    CHECK(no_reads(r));
    CHECK(frame_is(g.send(def, "color_temp_move", sgn(-50)), g.buf, kColorCtrl, 0x4B,
                   {0x03, 0x32, 0x00, 0x00, 0x00, 0x58, 0x02, 0x00, 0x00}));
    // The other key, the same frame.
    CHECK(frame_is(g.send(def, "colortemp_move", uns(50)), g.buf, kColorCtrl, 0x4B,
                   {0x01, 0x32, 0x00, 0x00, 0x00, 0x58, 0x02, 0x00, 0x00}));
    // A rate that does not fit u16 is refused.
    CHECK(!g.send(def, "color_temp_move", uns(70000)).ok);
    // The words: rate 55 (the message's own `rate` is not visible to an encoder), the legacy
    // limits 153..370 (toZigbee.ts:1066-1081); "up" / "1" = mode 1, "down" = mode 3.
    for (const char* w : {"up", "1", "UP"})
        CHECK(frame_is(g.send(def, "color_temp_move", str(w)), g.buf, kColorCtrl, 0x4B,
                       {0x01, 55, 0x00, 153, 0x00, 0x72, 0x01, 0x00, 0x00}));
    CHECK(frame_is(g.send(def, "colortemp_move", str("down")), g.buf, kColorCtrl, 0x4B,
                   {0x03, 55, 0x00, 153, 0x00, 0x72, 0x01, 0x00, 0x00}));
    CHECK(!g.send(def, "color_temp_move", str("sideways")).ok);
}

void color_temp_move_stop() {
    Rig g; auto def = def_of(kAllTz);
    // 0 = stop: movemode 0, rate 1; the number keeps min 0 / max 600.
    // Read-back: colorTemperature and colorMode after 100 ms (toZigbee.ts:1143-1150).
    auto r = g.send(def, "color_temp_move", uns(0));
    CHECK(frame_is(r, g.buf, kColorCtrl, 0x4B, {0x00, 0x01, 0x00, 0x00, 0x00, 0x58, 0x02, 0x00, 0x00}));
    CHECK(reads_are(r, 100, {{kColorCtrl, kAttrColorTemp}, {kColorCtrl, kAttrColorMode}}));
    // The words stop / release / "0": the legacy limits.
    for (const char* w : {"stop", "release", "0", "STOP"}) {
        auto s = g.send(def, "color_temp_move", str(w));
        CHECK(frame_is(s, g.buf, kColorCtrl, 0x4B, {0x00, 0x01, 0x00, 153, 0x00, 0x72, 0x01, 0x00, 0x00}));
        CHECK(reads_are(s, 100, {{kColorCtrl, kAttrColorTemp}, {kColorCtrl, kAttrColorMode}}));
    }
    auto k = g.send(def, "colortemp_move", uns(0));
    CHECK(reads_are(k, 100, {{kColorCtrl, kAttrColorTemp}, {kColorCtrl, kAttrColorMode}}));
    CHECK(no_reads(g.send(def, "color_temp_move", uns(50))));
}

void color_temp_step() {
    Rig g; auto def = def_of(kAllTz);
    g.ctx.transition_ds = 10;
    // stepColorTemp 0x4C: stepmode u8 (1 up, 3 down), stepsize u16, transtime u16,
    // minimum u16 = 0, maximum u16 = 600, options 00 00 (toZigbee.ts:1023-1036).
    auto r = g.send(def, "color_temp_step", uns(50));
    CHECK(frame_is(r, g.buf, kColorCtrl, 0x4C,
                   {0x01, 0x32, 0x00, 0x0A, 0x00, 0x00, 0x00, 0x58, 0x02, 0x00, 0x00}));
    // colorTemperature is read after 100 + 10 * 100 ms (toZigbee.ts:1043-1046).
    CHECK(reads_are(r, 1100, {{kColorCtrl, kAttrColorTemp}}));
    auto d = g.send(def, "color_temp_step", sgn(-50));
    CHECK(frame_is(d, g.buf, kColorCtrl, 0x4C,
                   {0x03, 0x32, 0x00, 0x0A, 0x00, 0x00, 0x00, 0x58, 0x02, 0x00, 0x00}));
    // No transition: 0, and the read waits 100 ms.
    g.ctx.transition_ds = kTransitionUnset;
    auto n = g.send(def, "color_temp_step", uns(50));
    CHECK(frame_is(n, g.buf, kColorCtrl, 0x4C,
                   {0x01, 0x32, 0x00, 0x00, 0x00, 0x00, 0x00, 0x58, 0x02, 0x00, 0x00}));
    CHECK(reads_are(n, 100, {{kColorCtrl, kAttrColorTemp}}));
    // The step is a u16; a long transition does not overflow the delay.
    CHECK(!g.send(def, "color_temp_step", uns(70000)).ok);
    g.ctx.transition_ds = 60000;
    auto l = g.send(def, "color_temp_step", uns(1));
    CHECK(l.ok && l.read_back.delay_ms == 0xFFFF);
}

// ── hue / saturation move / step ─────────────────────────────────────

void hue_move() {
    Rig g; auto def = def_of(kAllTz);
    // moveHue 0x01 / moveSaturation 0x04: movemode u8 (1 up, 3 down, 0 stop), rate u8, options 00 00.
    auto r = g.send(def, "hue_move", uns(30));
    CHECK(frame_is(r, g.buf, kColorCtrl, 0x01, {0x01, 30, 0x00, 0x00}));
    CHECK(no_reads(r));
    CHECK(frame_is(g.send(def, "hue_move", sgn(-30)), g.buf, kColorCtrl, 0x01, {0x03, 30, 0x00, 0x00}));
    CHECK(frame_is(g.send(def, "saturation_move", uns(40)), g.buf, kColorCtrl, 0x04, {0x01, 40, 0x00, 0x00}));
    CHECK(frame_is(g.send(def, "saturation_move", sgn(-40)), g.buf, kColorCtrl, 0x04, {0x03, 40, 0x00, 0x00}));
    CHECK(!g.send(def, "hue_move", uns(256)).ok);
    CHECK(!g.send(def, "saturation_move", sgn(-300)).ok);
    // "stop" and 0: mode 0, rate 1; currentHue and colorMode are read after 100 ms.
    auto s = g.send(def, "hue_move", str("stop"));
    CHECK(frame_is(s, g.buf, kColorCtrl, 0x01, {0x00, 0x01, 0x00, 0x00}));
    CHECK(reads_are(s, 100, {{kColorCtrl, kAttrHue}, {kColorCtrl, kAttrColorMode}}));
}

void saturation_move_stop() {
    Rig g; auto def = def_of(kAllTz);
    // toZigbee.ts:1242-1247: currentSaturation + colorMode after 100 ms.
    auto r = g.send(def, "saturation_move", str("stop"));
    CHECK(frame_is(r, g.buf, kColorCtrl, 0x04, {0x00, 0x01, 0x00, 0x00}));
    CHECK(reads_are(r, 100, {{kColorCtrl, kAttrSat}, {kColorCtrl, kAttrColorMode}}));
    auto z = g.send(def, "saturation_move", uns(0));
    CHECK(frame_is(z, g.buf, kColorCtrl, 0x04, {0x00, 0x01, 0x00, 0x00}));
    CHECK(reads_are(z, 100, {{kColorCtrl, kAttrSat}, {kColorCtrl, kAttrColorMode}}));
}

void hue_step_u8_transtime() {
    Rig g; auto def = def_of(kAllTz);
    // stepHue 0x02 / stepSaturation 0x05: stepmode u8 (1 up, 3 down), stepsize u8,
    // transtime u8 (cluster.ts:3914-3921 / 3963-3970), options 00 00.
    g.ctx.transition_ds = 10;
    auto r = g.send(def, "hue_step", uns(10));
    CHECK(frame_is(r, g.buf, kColorCtrl, 0x02, {0x01, 10, 0x0A, 0x00, 0x00}));
    CHECK(reads_are(r, 1100, {{kColorCtrl, kAttrHue}, {kColorCtrl, kAttrColorMode}}));
    auto s = g.send(def, "saturation_step", sgn(-10));
    CHECK(frame_is(s, g.buf, kColorCtrl, 0x05, {0x03, 10, 0x0A, 0x00, 0x00}));
    CHECK(reads_are(s, 1100, {{kColorCtrl, kAttrSat}, {kColorCtrl, kAttrColorMode}}));
    // 300 does not fit a u8: the transtime is clamped to 0xFF (25.5 s); the read waits for what was sent.
    g.ctx.transition_ds = 300;
    auto c = g.send(def, "hue_step", uns(10));
    CHECK(frame_is(c, g.buf, kColorCtrl, 0x02, {0x01, 10, 0xFF, 0x00, 0x00}));
    CHECK(reads_are(c, 25600, {{kColorCtrl, kAttrHue}, {kColorCtrl, kAttrColorMode}}));
    // No transition: 0, read after 100 ms.
    g.ctx.transition_ds = kTransitionUnset;
    auto n = g.send(def, "saturation_step", uns(10));
    CHECK(frame_is(n, g.buf, kColorCtrl, 0x05, {0x01, 10, 0x00, 0x00, 0x00}));
    CHECK(reads_are(n, 100, {{kColorCtrl, kAttrSat}, {kColorCtrl, kAttrColorMode}}));
    // The step is a u8.
    CHECK(!g.send(def, "hue_step", uns(256)).ok);
    CHECK(!g.send(def, "saturation_step", sgn(-256)).ok);
}

// ── bad values, other keys ───────────────────────────────────────────

void nan_and_wrong_type_refused() {
    Rig g; auto def = def_of(kAllTz, kCt158, 1);
    const char* keys[] = {
        "brightness_move", "brightness_move_onoff", "brightness_step", "brightness_step_onoff",
        "color_temp_move", "colortemp_move", "color_temp_step", "hue_move", "saturation_move",
        "hue_step", "saturation_step", "color_temp_startup",
    };
    const float nan = std::nanf("");
    for (const char* k : keys) {
        const TzDispatchResult a = g.send(def, k, flt(nan));
        CHECK(!a.ok && a.frame_size == 0 && no_reads(a));
        CHECK(!g.send(def, k, flt(HUGE_VALF)).ok);
        CHECK(!g.send(def, k, flt(-HUGE_VALF)).ok);
        CHECK(!g.send(def, k, boolean(true)).ok);
        CHECK(!g.send(def, k, str("bogus")).ok);
        CHECK(!g.send(def, k, Value{}).ok);
        CHECK(!g.send(def, k, uns(~0ull)).ok);
    }
    // A word is not a number, and a numeral text is not a number either.
    CHECK(!g.send(def, "brightness_step", str("stop")).ok);
    CHECK(!g.send(def, "color_temp_step", str("50")).ok);
    CHECK(!g.send(def, "hue_step", str("stop")).ok);
    CHECK(!g.send(def, "brightness_move", str("50")).ok);
}

void abstain_on_other_keys() {
    Rig g; auto def = def_of(kPlainTz);
    // The wildcard move converters do not claim keys that are not theirs: state, brightness
    // and the colour keys reach their own converters, or none.
    CHECK(frame_is(g.send(def, "state", str("ON")), g.buf, kOnOff, 0x01, {}));
    CHECK(frame_is(g.send(def, "brightness", uns(100)), g.buf, kLevel, 0x04, {100, 0x00, 0x00}));
    CHECK(!g.send(def, "color_temp", uns(300)).ok);
    CHECK(!g.send(def, "hue", uns(100)).ok);
    CHECK(!g.send(def, "brightness_step", uns(10)).ok);          // kTzBrightnessStep not in this def
    CHECK(!g.send(def, "color_temp_startup", uns(300)).ok);
    CHECK(frame_is(g.send(def, "hue_move", uns(30)), g.buf, kColorCtrl, 0x01, {0x01, 30, 0x00, 0x00}));
    CHECK(!g.send(def, "hue_step", uns(30)).ok);                 // that is kTzHueSatStep's
    CHECK(!g.send(def, "saturation", uns(30)).ok);
}

// The sender's transition does not leak into the moves: a move has no transition time.
void move_ignores_transition() {
    Rig g; auto def = def_of(kAllTz);
    g.ctx.transition_ds = 50;
    CHECK(frame_is(g.send(def, "brightness_move", uns(50)), g.buf, kLevel, 0x01, {0x00, 50, 0x00, 0x00}));
    CHECK(frame_is(g.send(def, "color_temp_move", uns(50)), g.buf, kColorCtrl, 0x4B,
                   {0x01, 0x32, 0x00, 0x00, 0x00, 0x58, 0x02, 0x00, 0x00}));
    CHECK(frame_is(g.send(def, "hue_move", uns(30)), g.buf, kColorCtrl, 0x01, {0x01, 30, 0x00, 0x00}));
}

struct Case { const char* name; void (*fn)(); };
#define CASE(f) { #f, f }

}  // namespace

int main() {
    const Case cases[] = {
        CASE(startup_number_clamped),
        CASE(startup_presets),
        CASE(startup_default_range),
        CASE(fz_startup),
        CASE(brightness_move_up),
        CASE(brightness_move_onoff_down),
        CASE(brightness_move_stop),
        CASE(brightness_step_transition),
        CASE(brightness_step_out_of_range),
        CASE(color_temp_move_up),
        CASE(color_temp_move_stop),
        CASE(color_temp_step),
        CASE(hue_move),
        CASE(saturation_move_stop),
        CASE(hue_step_u8_transtime),
        CASE(nan_and_wrong_type_refused),
        CASE(abstain_on_other_keys),
        CASE(move_ignores_transition),
    };
    int failed_cases = 0;
    for (const Case& c : cases) {
        const int before = g_fail;
        c.fn();
        const bool ok = g_fail == before;
        std::printf("%s %s\n", ok ? "PASS" : "FAIL", c.name);
        if (!ok) ++failed_cases;
    }
    std::printf("%zu cases, %d failed\n", sizeof cases / sizeof cases[0], failed_cases);
    return failed_cases ? 1 : 0;
}
