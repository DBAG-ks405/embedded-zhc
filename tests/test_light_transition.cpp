// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// z2m `transition` in the shared light encoders (brightness, color_temp, the
// colour moves), the on/off fade through genLevelCtrl (z2m
// light_onoff_brightness) and the enhanced-hue colour variant.
//
// Frames are checked byte for byte: header 0x11 0x00 <cmd>, then the payload.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "definitions/_generic/_shared.hpp"
#include "zhc/runtime/definition.hpp"
#include "zhc/runtime/dispatch.hpp"
#include "zhc/runtime/store.hpp"
#include "zhc/types.hpp"

using namespace zhc;
using zhc::generic::kTzBrightness;
using zhc::generic::kTzColor;
using zhc::generic::kTzColorEnhancedHue;
using zhc::generic::kTzColorTemp;
using zhc::generic::kTzOnOff;

namespace {

int g_fail = 0;
#define CHECK(c)                                                                   \
    do {                                                                           \
        if (!(c)) { std::printf("    FAIL line %d: %s\n", __LINE__, #c); ++g_fail; } \
    } while (0)

// What the hub's `state_text` would answer for this light's shadow; nullptr = unknown.
const char* g_state = nullptr;
const char* g_bri   = nullptr;
bool shadow_text(std::uint16_t, const char* key, char* out, std::size_t cap) {
    const char* s = std::strcmp(key, "state") == 0        ? g_state
                    : std::strcmp(key, "brightness") == 0 ? g_bri
                                                          : nullptr;
    if (!s || std::strlen(s) + 1 > cap) return false;
    std::strcpy(out, s);
    return true;
}
void shadow(const char* state, const char* bri) { g_state = state; g_bri = bri; }

Value str(const char* s) { Value v{}; v.type = ValueType::StringRef; v.str = s; return v; }
Value uns(std::uint64_t u) { Value v{}; v.type = ValueType::Uint; v.u = u; return v; }
Value boolean(bool b) { Value v{}; v.type = ValueType::Bool; v.b = b; return v; }

// One device with a runtime store, the shadow hook and a frame buffer.
struct Rig {
    RuntimeStore<1> store{};
    RuntimeContext  ctx{};
    std::uint8_t    buf[16]{};
    explicit Rig(bool with_shadow = true, bool with_store = true) {
        if (with_store) { ctx.store = &store; ctx.store_get = &RuntimeStore<1>::get; }
        if (with_shadow) ctx.state_text = &shadow_text;
        shadow(nullptr, nullptr);
    }
    TzDispatchResult send(const PreparedDefinition& def, const char* key, const Value& v) {
        std::memset(buf, 0xEE, sizeof buf);
        return dispatch_to_zigbee(def, key, v, ctx, buf);
    }
    // LevelMem: scratch[20] level, [21] flags, [22] tag 0xB1.
    std::uint8_t level() const { return store.devices[0].scratch[20]; }
    std::uint8_t flags() const { return store.devices[0].scratch[21]; }
    std::uint8_t tag()   const { return store.devices[0].scratch[22]; }
};

bool frame_is(const TzDispatchResult& r, const std::uint8_t* buf, std::uint16_t cluster,
              std::uint8_t cmd, std::initializer_list<std::uint8_t> payload) {
    if (!r.ok || r.cluster_id != cluster || r.frame_size != 3 + payload.size()) return false;
    if (buf[0] != 0x11 || buf[1] != 0x00 || buf[2] != cmd) return false;
    std::size_t i = 3;
    for (std::uint8_t b : payload)
        if (buf[i++] != b) return false;
    return true;
}

constexpr std::uint16_t kOnOff = 0x0006, kLevel = 0x0008, kColorCtrl = 0x0300;

const TzConverter* const kLightTz[]  = { &kTzOnOff, &kTzBrightness };
const TzConverter* const kSwitchTz[] = { &kTzOnOff };
const TzConverter* const kBriTz[]    = { &kTzBrightness };
const TzConverter* const kTempTz[]   = { &kTzColorTemp };
const TzConverter* const kColorTz[]  = { &kTzColor };
const TzConverter* const kEnhTz[]    = { &kTzColorEnhancedHue };
const EndpointLabel      kEps[]      = { {"l1", 1}, {"l2", 2} };

template <std::size_t N>
PreparedDefinition def_of(const TzConverter* const (&tz)[N]) {
    PreparedDefinition d{};
    d.to_zigbee       = tz;
    d.to_zigbee_count = static_cast<std::uint8_t>(N);
    return d;
}

// ── transition in the existing encoders ──────────────────────────────

void brightness_with_transition() {
    Rig g; auto def = def_of(kBriTz);
    g.ctx.transition_ds = 25;
    auto r = g.send(def, "brightness", uns(128));
    CHECK(frame_is(r, g.buf, kLevel, 0x04, {0x80, 0x19, 0x00}));
}

void brightness_without_transition_unchanged() {
    Rig g; auto def = def_of(kBriTz);
    auto r = g.send(def, "brightness", uns(128));
    CHECK(frame_is(r, g.buf, kLevel, 0x04, {0x80, 0x00, 0x00}));
}

void color_temp_with_transition() {
    Rig g; auto def = def_of(kTempTz);
    g.ctx.transition_ds = 25;
    auto r = g.send(def, "color_temp", uns(300));
    CHECK(frame_is(r, g.buf, kColorCtrl, 0x0A, {0x2C, 0x01, 0x19, 0x00}));
}

void color_temp_without_transition_unchanged() {
    Rig g; auto def = def_of(kTempTz);
    auto r = g.send(def, "color_temp", uns(300));
    CHECK(frame_is(r, g.buf, kColorCtrl, 0x0A, {0x2C, 0x01, 0x00, 0x00}));
}

void color_xy_with_transition() {
    Rig g; auto def = def_of(kColorTz);
    g.ctx.transition_ds = 25;
    auto r = g.send(def, "color_xy", str("0.5,0.5"));       // 0.5 -> 0x8000
    CHECK(frame_is(r, g.buf, kColorCtrl, 0x07, {0x00, 0x80, 0x00, 0x80, 0x19, 0x00}));
}

void color_hs_with_transition() {
    Rig g; auto def = def_of(kColorTz);
    g.ctx.transition_ds = 25;
    auto r = g.send(def, "color_hs", str("180,100"));       // hue 127, sat 254
    CHECK(frame_is(r, g.buf, kColorCtrl, 0x06, {0x7F, 0xFE, 0x19, 0x00}));
}

void color_hue_and_saturation_with_transition() {
    Rig g; auto def = def_of(kColorTz);
    g.ctx.transition_ds = 25;
    auto h = g.send(def, "hue", uns(100));                  // moveToHue: hue, direction, transtime
    CHECK(frame_is(h, g.buf, kColorCtrl, 0x00, {100, 0x00, 0x19, 0x00}));
    auto s = g.send(def, "saturation", uns(200));           // moveToSaturation: sat, transtime
    CHECK(frame_is(s, g.buf, kColorCtrl, 0x03, {200, 0x19, 0x00}));
}

void color_without_transition_unchanged() {
    Rig g; auto def = def_of(kColorTz);
    CHECK(frame_is(g.send(def, "color_xy", str("0.5,0.5")), g.buf, kColorCtrl, 0x07,
                   {0x00, 0x80, 0x00, 0x80, 0x00, 0x00}));
    CHECK(frame_is(g.send(def, "color_hs", str("180,100")), g.buf, kColorCtrl, 0x06,
                   {0x7F, 0xFE, 0x00, 0x00}));
    CHECK(frame_is(g.send(def, "hue", uns(100)), g.buf, kColorCtrl, 0x00, {100, 0x00, 0x00, 0x00}));
    CHECK(frame_is(g.send(def, "saturation", uns(200)), g.buf, kColorCtrl, 0x03, {200, 0x00, 0x00}));
}

// ── enhanced hue ─────────────────────────────────────────────────────

void enhanced_hue_hs() {
    Rig g; auto def = def_of(kEnhTz);
    g.ctx.transition_ds = 25;
    // enhancedHue = round(180 * 65535 / 360) = 32768, saturation 100 % = 254.
    auto r = g.send(def, "color_hs", str("180,100"));
    CHECK(frame_is(r, g.buf, kColorCtrl, 0x43, {0x00, 0x80, 0xFE, 0x19, 0x00}));
    // The colour memory keeps the u8 hue and the hs mode for mirroring.
    const auto st = generic::color_state(g.ctx);
    CHECK(st.mode && std::strcmp(st.mode, "hs") == 0);
    CHECK(g.store.devices[0].scratch[24 + 4] == 127);       // ColorMem.hue
    CHECK(g.store.devices[0].scratch[24 + 5] == 254);       // ColorMem.sat
    // The ends of the hue range.
    CHECK(frame_is(g.send(def, "color_hs", str("360,0")), g.buf, kColorCtrl, 0x43,
                   {0xFF, 0xFF, 0x00, 0x19, 0x00}));
    CHECK(frame_is(g.send(def, "color_hs", str("0,50")), g.buf, kColorCtrl, 0x43,
                   {0x00, 0x00, 0x7F, 0x19, 0x00}));
}

void enhanced_hue_other_keys_as_kTzColor() {
    Rig g; auto def = def_of(kEnhTz);
    CHECK(frame_is(g.send(def, "color_xy", str("0.5,0.5")), g.buf, kColorCtrl, 0x07,
                   {0x00, 0x80, 0x00, 0x80, 0x00, 0x00}));
    CHECK(frame_is(g.send(def, "hue", uns(100)), g.buf, kColorCtrl, 0x00, {100, 0x00, 0x00, 0x00}));
    CHECK(frame_is(g.send(def, "saturation", uns(200)), g.buf, kColorCtrl, 0x03, {200, 0x00, 0x00}));
    CHECK(!g.send(def, "color_hs", str("400,50")).ok);      // out of range, still refused
    CHECK(!g.send(def, "brightness", uns(100)).ok);
}

void enhanced_hue_counts_as_color_write() {
    CHECK(generic::color_hex_support(def_of(kEnhTz)).write);
    CHECK(generic::color_hex_support(def_of(kColorTz)).write);
    CHECK(!generic::color_hex_support(def_of(kBriTz)).write);
}

// ── on/off with transition ───────────────────────────────────────────

void onoff_fade_off() {
    Rig g; auto def = def_of(kLightTz);
    shadow("1", "200");
    g.ctx.transition_ds = 25;
    auto r = g.send(def, "state", str("OFF"));
    CHECK(frame_is(r, g.buf, kLevel, 0x04, {0x00, 0x19, 0x00}));
    CHECK(g.level() == 200);
    CHECK(g.flags() != 0);
    CHECK(g.tag() == 0xB1);
    CHECK(g.store.devices[0].scratch[23] == 0);             // 20..23 is the whole LevelMem slot
}

void onoff_fade_on_restores() {
    Rig g; auto def = def_of(kLightTz);
    shadow("1", "200");
    g.ctx.transition_ds = 25;
    g.send(def, "state", str("OFF"));
    shadow("0", "0");                                       // the light is off now
    g.ctx.transition_ds = kTransitionUnset;
    auto r = g.send(def, "state", str("ON"));
    CHECK(frame_is(r, g.buf, kLevel, 0x04, {0xC8, 0x00, 0x00}));
    CHECK(g.flags() == 0);
}

void onoff_on_plain_after_restore() {
    Rig g; auto def = def_of(kLightTz);
    shadow("1", "200");
    g.ctx.transition_ds = 25;
    g.send(def, "state", str("OFF"));
    shadow("0", "0");
    g.ctx.transition_ds = kTransitionUnset;
    g.send(def, "state", str("ON"));
    auto r = g.send(def, "state", str("ON"));
    CHECK(frame_is(r, g.buf, kOnOff, 0x01, {}));
}

// R16: a restore uses the saved level and the fact up; a later ON with a
// transition then falls back to the shadow brightness (here after a plain OFF
// and a new brightness), not to the stale saved level.
void onoff_restore_clears_saved_level() {
    Rig g; auto def = def_of(kLightTz);
    shadow("1", "200");
    g.ctx.transition_ds = 25;
    g.send(def, "state", str("OFF"));
    CHECK(g.level() == 200);
    shadow("0", "0");
    g.ctx.transition_ds = kTransitionUnset;
    CHECK(frame_is(g.send(def, "state", str("ON")), g.buf, kLevel, 0x04, {0xC8, 0x00, 0x00}));
    CHECK(g.level() == 0);
    CHECK(g.flags() == 0);
    shadow("0", "100");                                     // a plain OFF happened, at brightness 100
    g.ctx.transition_ds = 25;
    CHECK(frame_is(g.send(def, "state", str("ON")), g.buf, kLevel, 0x04, {0x64, 0x19, 0x00}));
    shadow("0", nullptr);                                   // nothing known: 254
    CHECK(frame_is(g.send(def, "state", str("ON")), g.buf, kLevel, 0x04, {0xFE, 0x19, 0x00}));
}

// z2m clears "turned off with transition" on a brightness write (toZigbee.ts
// 1383) and on a plain OFF while the state is ON (1320-1329): the light is
// no longer where the fade left it, so the next ON must not jump back to the
// saved level. Both also drop the saved level (as R16).
void brightness_write_clears_fade_memory() {
    Rig g; auto def = def_of(kLightTz);
    shadow("1", "200");
    g.ctx.transition_ds = 25;
    g.send(def, "state", str("OFF"));                       // fade off at 200
    CHECK(g.level() == 200 && g.flags() != 0);
    shadow("1", "100");                                     // the light is on again
    g.ctx.transition_ds = kTransitionUnset;
    CHECK(frame_is(g.send(def, "brightness", uns(100)), g.buf, kLevel, 0x04, {100, 0x00, 0x00}));
    CHECK(g.level() == 0);
    CHECK(g.flags() == 0);
    CHECK(frame_is(g.send(def, "state", str("ON")), g.buf, kOnOff, 0x01, {}));
    // With a transition the next ON falls back to the shadow brightness.
    g.ctx.transition_ds = 25;
    CHECK(frame_is(g.send(def, "state", str("ON")), g.buf, kLevel, 0x04, {100, 0x19, 0x00}));
}

// Brightness 0 is an off, not a new level: the fade memory stays.
void brightness_zero_write_keeps_fade_memory() {
    Rig g; auto def = def_of(kLightTz);
    shadow("1", "200");
    g.ctx.transition_ds = 25;
    g.send(def, "state", str("OFF"));
    g.ctx.transition_ds = kTransitionUnset;
    g.send(def, "brightness", uns(0));
    CHECK(g.level() == 200);
    CHECK(g.flags() != 0);
}

void plain_off_while_on_clears_fade_memory() {
    Rig g; auto def = def_of(kLightTz);
    shadow("1", "200");
    g.ctx.transition_ds = 25;
    g.send(def, "state", str("OFF"));                       // fade off at 200
    CHECK(g.level() == 200 && g.flags() != 0);
    shadow("1", "100");                                     // turned on elsewhere, at 100
    g.ctx.transition_ds = kTransitionUnset;
    CHECK(frame_is(g.send(def, "state", str("OFF")), g.buf, kOnOff, 0x00, {}));
    CHECK(g.level() == 0);
    CHECK(g.flags() == 0);
    shadow("0", "0");
    CHECK(frame_is(g.send(def, "state", str("ON")), g.buf, kOnOff, 0x01, {}));
    // A TOGGLE that turns an ON light off, with no transition, forgets it too.
    Rig h; auto def2 = def_of(kLightTz);
    shadow("1", "200");
    h.ctx.transition_ds = 25;
    h.send(def2, "state", str("OFF"));
    shadow("1", "100");
    h.ctx.transition_ds = kTransitionUnset;
    CHECK(frame_is(h.send(def2, "state", str("TOGGLE")), h.buf, kOnOff, 0x02, {}));
    CHECK(h.level() == 0);
    CHECK(h.flags() == 0);
}

// A plain OFF while the shadow says OFF (or nothing) is no news: the memory stays.
void plain_off_while_off_keeps_fade_memory() {
    Rig g; auto def = def_of(kLightTz);
    shadow("1", "200");
    g.ctx.transition_ds = 25;
    g.send(def, "state", str("OFF"));
    g.ctx.transition_ds = kTransitionUnset;
    shadow("0", "0");
    CHECK(frame_is(g.send(def, "state", str("OFF")), g.buf, kOnOff, 0x00, {}));
    shadow(nullptr, nullptr);
    CHECK(frame_is(g.send(def, "state", str("OFF")), g.buf, kOnOff, 0x00, {}));
    CHECK(g.level() == 200);
    CHECK(g.flags() != 0);
    shadow("0", "0");
    CHECK(frame_is(g.send(def, "state", str("ON")), g.buf, kLevel, 0x04, {0xC8, 0x00, 0x00}));
}

void onoff_plain_without_transition_unchanged() {
    Rig g; auto def = def_of(kLightTz);
    shadow("1", "200");
    CHECK(frame_is(g.send(def, "state", str("OFF")), g.buf, kOnOff, 0x00, {}));
    CHECK(frame_is(g.send(def, "state", str("ON")), g.buf, kOnOff, 0x01, {}));
    CHECK(frame_is(g.send(def, "state", str("TOGGLE")), g.buf, kOnOff, 0x02, {}));
    CHECK(g.flags() == 0);
}

void transition_zero_is_specified() {
    Rig g; auto def = def_of(kLightTz);
    shadow("1", "200");
    g.ctx.transition_ds = 0;
    auto r = g.send(def, "state", str("OFF"));
    CHECK(frame_is(r, g.buf, kLevel, 0x04, {0x00, 0x00, 0x00}));
}

void onoff_transition_non_light_stays_genonoff() {
    Rig g; auto def = def_of(kSwitchTz);
    shadow("1", "200");
    g.ctx.transition_ds = 25;
    CHECK(frame_is(g.send(def, "state", str("OFF")), g.buf, kOnOff, 0x00, {}));
    CHECK(frame_is(g.send(def, "state", str("ON")), g.buf, kOnOff, 0x01, {}));
}

// R9: a multi-endpoint light keeps plain genOnOff for `state`, even with a transition.
void onoff_transition_multi_endpoint_stays_genonoff() {
    Rig g; auto def = def_of(kLightTz);
    def.endpoint_map = kEps; def.endpoint_map_count = 2;
    shadow("1", "200");
    g.ctx.transition_ds = 25;
    CHECK(frame_is(g.send(def, "state", str("OFF")), g.buf, kOnOff, 0x00, {}));
    CHECK(frame_is(g.send(def, "state", str("ON")), g.buf, kOnOff, 0x01, {}));
    CHECK(g.flags() == 0);
    // Its brightness still takes the transition.
    CHECK(frame_is(g.send(def, "brightness", uns(128)), g.buf, kLevel, 0x04, {0x80, 0x19, 0x00}));
}

void toggle_transition_unknown_state_plain_toggle() {
    Rig g(/*with_shadow=*/false); auto def = def_of(kLightTz);   // state_text == nullptr
    g.ctx.transition_ds = 25;
    CHECK(frame_is(g.send(def, "state", str("TOGGLE")), g.buf, kOnOff, 0x02, {}));
    Rig h; auto def2 = def_of(kLightTz);                         // hook set, nothing known
    h.ctx.transition_ds = 25;
    CHECK(frame_is(h.send(def2, "state", str("TOGGLE")), h.buf, kOnOff, 0x02, {}));
}

void toggle_transition_resolves_from_shadow() {
    Rig g; auto def = def_of(kLightTz);
    shadow("1", "90");
    g.ctx.transition_ds = 25;
    CHECK(frame_is(g.send(def, "state", str("TOGGLE")), g.buf, kLevel, 0x04, {0x00, 0x19, 0x00}));
    CHECK(g.level() == 90);
    shadow("0", "0");
    CHECK(frame_is(g.send(def, "state", str("TOGGLE")), g.buf, kLevel, 0x04, {90, 0x19, 0x00}));
    // After that on, with no transition a toggle of an off light stays a plain toggle.
    g.ctx.transition_ds = kTransitionUnset;
    CHECK(frame_is(g.send(def, "state", str("TOGGLE")), g.buf, kOnOff, 0x02, {}));
}

void fade_on_without_saved_uses_254() {
    Rig g; auto def = def_of(kLightTz);
    shadow("0", nullptr);
    g.ctx.transition_ds = 25;
    auto r = g.send(def, "state", str("ON"));
    CHECK(frame_is(r, g.buf, kLevel, 0x04, {0xFE, 0x19, 0x00}));
}

void fade_on_without_saved_uses_shadow_brightness() {
    Rig g; auto def = def_of(kLightTz);
    shadow("0", "100");
    g.ctx.transition_ds = 25;
    auto r = g.send(def, "state", str("ON"));
    CHECK(frame_is(r, g.buf, kLevel, 0x04, {100, 0x19, 0x00}));
}

void fade_off_keeps_saved_level_unless_state_on() {
    Rig g; auto def = def_of(kLightTz);
    shadow("1", "200");
    g.ctx.transition_ds = 25;
    g.send(def, "state", str("OFF"));
    CHECK(g.level() == 200);
    shadow("0", "0");                                       // off now: nothing to save
    g.send(def, "state", str("OFF"));
    CHECK(g.level() == 200);
    shadow(nullptr, "50");                                  // state unknown: keep it too
    g.send(def, "state", str("OFF"));
    CHECK(g.level() == 200);
    shadow("1", nullptr);                                   // on, brightness unknown: keep it
    g.send(def, "state", str("OFF"));
    CHECK(g.level() == 200);
    shadow("1", "60");                                      // on and known: replace it
    g.send(def, "state", str("OFF"));
    CHECK(g.level() == 60);
}

void fade_reads_text_state() {
    Rig g; auto def = def_of(kLightTz);
    shadow("ON", "77");
    g.ctx.transition_ds = 25;
    g.send(def, "state", str("OFF"));
    CHECK(g.level() == 77);
    shadow("OFF", "0");
    CHECK(frame_is(g.send(def, "state", str("TOGGLE")), g.buf, kLevel, 0x04, {77, 0x19, 0x00}));
    shadow("garbage", "not-a-number");                      // anything else is unknown
    CHECK(frame_is(g.send(def, "state", str("TOGGLE")), g.buf, kOnOff, 0x02, {}));
}

void fade_value_types() {
    Rig g; auto def = def_of(kLightTz);
    shadow("1", "200");
    g.ctx.transition_ds = 25;
    CHECK(frame_is(g.send(def, "state", boolean(false)), g.buf, kLevel, 0x04, {0x00, 0x19, 0x00}));
    CHECK(frame_is(g.send(def, "state", uns(1)), g.buf, kLevel, 0x04, {200, 0x19, 0x00}));
    CHECK(frame_is(g.send(def, "state", uns(2)), g.buf, kLevel, 0x04, {0x00, 0x19, 0x00}));
}

void fade_without_store_still_sends() {
    Rig g(/*with_shadow=*/true, /*with_store=*/false); auto def = def_of(kLightTz);
    shadow("1", "200");
    g.ctx.transition_ds = 25;
    CHECK(frame_is(g.send(def, "state", str("OFF")), g.buf, kLevel, 0x04, {0x00, 0x19, 0x00}));
    // No memory: the restore falls back to the shadow brightness, else 254.
    shadow("0", "120");
    CHECK(frame_is(g.send(def, "state", str("ON")), g.buf, kLevel, 0x04, {120, 0x19, 0x00}));
}

// The fade does not disturb the other scratch users (below byte 20, ColorMem at 24).
void fade_leaves_neighbour_scratch_alone() {
    Rig g; auto def = def_of(kLightTz);
    auto& sc = g.store.devices[0].scratch;
    for (std::size_t i = 0; i < sc.size(); ++i) if (i < 20 || i > 22) sc[i] = static_cast<std::uint8_t>(i + 1);
    shadow("1", "200");
    g.ctx.transition_ds = 25;
    g.send(def, "state", str("OFF"));
    for (std::size_t i = 0; i < sc.size(); ++i) if (i < 20 || i > 22) CHECK(sc[i] == static_cast<std::uint8_t>(i + 1));
}

struct Case { const char* name; void (*fn)(); };
#define CASE(f) { #f, f }

}  // namespace

int main() {
    const Case cases[] = {
        CASE(brightness_with_transition),
        CASE(brightness_without_transition_unchanged),
        CASE(color_temp_with_transition),
        CASE(color_temp_without_transition_unchanged),
        CASE(color_xy_with_transition),
        CASE(color_hs_with_transition),
        CASE(color_hue_and_saturation_with_transition),
        CASE(color_without_transition_unchanged),
        CASE(enhanced_hue_hs),
        CASE(enhanced_hue_other_keys_as_kTzColor),
        CASE(enhanced_hue_counts_as_color_write),
        CASE(onoff_fade_off),
        CASE(onoff_fade_on_restores),
        CASE(onoff_on_plain_after_restore),
        CASE(onoff_restore_clears_saved_level),
        CASE(brightness_write_clears_fade_memory),
        CASE(brightness_zero_write_keeps_fade_memory),
        CASE(plain_off_while_on_clears_fade_memory),
        CASE(plain_off_while_off_keeps_fade_memory),
        CASE(onoff_plain_without_transition_unchanged),
        CASE(transition_zero_is_specified),
        CASE(onoff_transition_non_light_stays_genonoff),
        CASE(onoff_transition_multi_endpoint_stays_genonoff),
        CASE(toggle_transition_unknown_state_plain_toggle),
        CASE(toggle_transition_resolves_from_shadow),
        CASE(fade_on_without_saved_uses_254),
        CASE(fade_on_without_saved_uses_shadow_brightness),
        CASE(fade_off_keeps_saved_level_unless_state_on),
        CASE(fade_reads_text_state),
        CASE(fade_value_types),
        CASE(fade_without_store_still_sends),
        CASE(fade_leaves_neighbour_scratch_alone),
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
