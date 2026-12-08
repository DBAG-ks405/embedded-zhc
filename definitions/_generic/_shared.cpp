// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
// Tier 1: generic vendor-neutral converters.
//
// z2m-source: zigbee-herdsman-converters/src/converters/fromZigbee.ts

#include "definitions/_generic/_shared.hpp"

#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "zhc/color_hex.hpp"
#include "zhc/runtime/dispatch.hpp"   // RuntimeContext::alloc_str
#include "zhc/runtime/expose_range.hpp"   // default_numeric_range

namespace zhc::generic {

// ── fz_on_off ───────────────────────────────────────────────────────

bool fz_on_off(const DecodedMessage& msg,
                const FzConverter&,
                const PreparedDefinition&,
                RuntimeContext&,
                FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    // attr 0x0000 (onOff) — decimal-string fallback key when the
    // decoder doesn't have an attr_keys table.
    const Value* v = msg.payload.find("0");
    if (!v) return false;

    bool state;
    if (v->type == ValueType::Bool)      state = v->b;
    else if (v->type == ValueType::Uint) state = v->u != 0;
    else return false;

    Value o{}; o.type = ValueType::Bool; o.b = state;
    out.put("state", o);
    return true;
}

extern const FzConverter kFzOnOff{
    .family            = FrameFamily::Zcl,
    .cluster           = "genOnOff",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_on_off },
    .user_config       = nullptr,
};

// ── fz_battery ──────────────────────────────────────────────────────

bool fz_battery(const DecodedMessage& msg,
                 const FzConverter&,
                 const PreparedDefinition&,
                 RuntimeContext&,
                 FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    bool emitted = false;

    // attr 0x0020 — batteryVoltage (u8 in units of 100 mV → emit in mV).
    // 0xFF on either u8 attribute is ZCL "invalid"; z2m fz.battery and
    // m.battery skip it (`< 255`).
    if (const Value* v = msg.payload.find("32")) {
        if (v->type == ValueType::Uint && v->u < 255) {
            Value volt{}; volt.type = ValueType::Uint; volt.u = v->u * 100;
            out.put("voltage", volt);
            emitted = true;
        }
    }

    // attr 0x0021 — batteryPercentageRemaining. Zigbee spec: u8 in
    // half-percent units, 0x00 = 0 %, 0xC8 = 100 %. Emit whole percent.
    if (const Value* v = msg.payload.find("33")) {
        if (v->type == ValueType::Uint && v->u < 255) {
            Value bat{}; bat.type = ValueType::Uint; bat.u = v->u / 2;
            out.put("battery", bat);
            emitted = true;
        }
    }

    // attr 0x0035 — batteryAlarmState (bitmap32). z2m fz.battery raises
    // `battery_low` when any of the per-cell "low" bits is set across the
    // three battery banks: bank-1 bits 0..3, bank-2 bits 10..13, bank-3
    // bits 20..23. Mirrors converters/fromZigbee.ts `fz.battery`.
    if (const Value* v = msg.payload.find("53")) {
        if (v->type == ValueType::Uint) {
            const std::uint32_t st = static_cast<std::uint32_t>(v->u);
            const bool low = (st & 0x0000000Fu) || (st & 0x00003C00u) ||
                             (st & 0x00F00000u);
            Value bl{}; bl.type = ValueType::Bool; bl.b = low;
            out.put("battery_low", bl);
            emitted = true;
        }
    }

    return emitted;
}

extern const FzConverter kFzBattery{
    .family            = FrameFamily::Zcl,
    .cluster           = "genPowerCfg",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_battery },
    .user_config       = nullptr,
};

// ── fz_battery_no_divide ────────────────────────────────────────────
//
// Same as fz_battery, but does NOT halve batteryPercentageRemaining
// (attr 0x0021). Mirrors z2m `fz.battery` when a device declares
// meta {battery:{dontDividePercentage:true}} — i.e. it already reports
// 0..100 % rather than the ZCL half-percent 0..200 encoding. Voltage
// (0x0020) and alarm-state (0x0035) handling are identical to fz_battery.
//
// z2m-source: converters/fromZigbee.ts `battery` (dontDividePercentage path).
bool fz_battery_no_divide(const DecodedMessage& msg,
                           const FzConverter&,
                           const PreparedDefinition&,
                           RuntimeContext&,
                           FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    bool emitted = false;

    // attr 0x0020 — batteryVoltage (u8 in units of 100 mV → emit in mV).
    // 0xFF on either u8 attribute is ZCL "invalid"; z2m fz.battery and
    // m.battery skip it (`< 255`).
    if (const Value* v = msg.payload.find("32")) {
        if (v->type == ValueType::Uint && v->u < 255) {
            Value volt{}; volt.type = ValueType::Uint; volt.u = v->u * 100;
            out.put("voltage", volt);
            emitted = true;
        }
    }

    // attr 0x0021 — batteryPercentageRemaining, reported as a whole
    // percent already (dontDividePercentage). Emit verbatim, no /2.
    if (const Value* v = msg.payload.find("33")) {
        if (v->type == ValueType::Uint && v->u < 255) {
            Value bat{}; bat.type = ValueType::Uint; bat.u = v->u;
            out.put("battery", bat);
            emitted = true;
        }
    }

    // attr 0x0035 — batteryAlarmState (bitmap32), same bank decode as
    // fz_battery.
    if (const Value* v = msg.payload.find("53")) {
        if (v->type == ValueType::Uint) {
            const std::uint32_t st = static_cast<std::uint32_t>(v->u);
            const bool low = (st & 0x0000000Fu) || (st & 0x00003C00u) ||
                             (st & 0x00F00000u);
            Value bl{}; bl.type = ValueType::Bool; bl.b = low;
            out.put("battery_low", bl);
            emitted = true;
        }
    }

    return emitted;
}

extern const FzConverter kFzBatteryNoDivide{
    .family            = FrameFamily::Zcl,
    .cluster           = "genPowerCfg",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_battery_no_divide },
    .user_config       = nullptr,
};

// ── fz_brightness ───────────────────────────────────────────────────

bool fz_brightness(const DecodedMessage& msg,
                    const FzConverter&,
                    const PreparedDefinition&,
                    RuntimeContext&,
                    FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const Value* v = msg.payload.find("0");   // attr 0x0000 currentLevel
    if (!v || v->type != ValueType::Uint) return false;
    Value o{}; o.type = ValueType::Uint; o.u = v->u;
    out.put("brightness", o);
    return true;
}

extern const FzConverter kFzBrightness{
    .family            = FrameFamily::Zcl,
    .cluster           = "genLevelCtrl",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_brightness },
    .user_config       = nullptr,
};

// ── fz_color_temperature ────────────────────────────────────────────

bool fz_color_temperature(const DecodedMessage& msg,
                            const FzConverter&,
                            const PreparedDefinition&,
                            RuntimeContext&,
                            FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const Value* v = msg.payload.find("7");   // attr 0x0007 colorTemperature
    if (!v || v->type != ValueType::Uint) return false;
    Value o{}; o.type = ValueType::Uint; o.u = v->u;
    out.put("color_temp", o);
    return true;
}

extern const FzConverter kFzColorTemperature{
    .family            = FrameFamily::Zcl,
    .cluster           = "lightingColorCtrl",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_color_temperature },
    .user_config       = nullptr,
};

// ── colour memory ─────────────────────────────────────────────────────
// A colour bulb reports currentX / currentY / hue / saturation one attribute
// at a time and moveToColor needs both axes, so the last known values live in
// the device's runtime scratch (bytes 24..31; the Tuya IR01 uses byte 0),
// together with the light's colour mode (z2m keeps both in its state).
// Without a store (host tests without one) memory is simply absent.
namespace {
struct ColorMem {
    std::uint16_t x{0}, y{0};
    std::uint8_t  hue{0}, sat{0};
    std::uint8_t  have{0};   // kHave* bits; bits 4-5: colour mode + 1, 0 = unknown
    std::uint8_t  tag{0};    // kColorTag once written
};
constexpr std::size_t  kColorMemOff = 24;
constexpr std::uint8_t kColorTag = 0xC1;
constexpr std::uint8_t kHaveX = 1, kHaveY = 2, kHaveHue = 4, kHaveSat = 8;
static_assert(sizeof(ColorMem) == 8, "fits scratch[24..31]");

// ZCL colorMode values, the index into kColorModes.
constexpr std::uint8_t kModeHs = 0, kModeXy = 1, kModeColorTemp = 2;
void set_mode(ColorMem& m, std::uint8_t mode) {
    m.have = static_cast<std::uint8_t>((m.have & 0x0F) | ((mode + 1) << 4));
}
const char* mode_name(const ColorMem& m) {
    const unsigned v = (m.have >> 4) & 0x03;
    return v ? kColorModes[v - 1] : nullptr;
}

bool color_mem_load(RuntimeContext& ctx, ColorMem& m) {
    DeviceRuntimeState* st = ctx.device_state();
    if (!st) return false;
    std::memcpy(&m, st->scratch.data() + kColorMemOff, sizeof(m));
    if (m.tag != kColorTag) { m = ColorMem{}; m.tag = kColorTag; }
    return true;
}
void color_mem_store(RuntimeContext& ctx, const ColorMem& m) {
    if (DeviceRuntimeState* st = ctx.device_state())
        std::memcpy(st->scratch.data() + kColorMemOff, &m, sizeof(m));
}
// "x,y" / "h,s": two decimals separated by a comma, nothing else.
bool parse_pair(const char* s, float& a, float& b) {
    if (!s) return false;
    char* end = nullptr;
    a = std::strtof(s, &end);
    if (end == s || *end != ',') return false;
    const char* second = end + 1;
    b = std::strtof(second, &end);
    if (end == second) return false;
    while (*end == ' ') end++;
    return *end == '\0';
}
// color_hex "#rrggbb": the colour at full brightness, which every UI's colour
// picker shows. From xy unless the light is in hs mode (or only hue/saturation
// are known); a string, so no x100 float rounding. False, `hex` untouched,
// when no whole pair is known or the xy pair is no colour.
bool mem_hex(const ColorMem& mem, char (&hex)[8]) {
    const bool have_xy = (mem.have & kHaveX) && (mem.have & kHaveY);
    const bool have_hs = (mem.have & kHaveHue) && (mem.have & kHaveSat);
    const bool hs_mode = ((mem.have >> 4) & 0x03) == kModeHs + 1;
    zhc::color::Rgb rgb{};
    if (have_xy && !(hs_mode && have_hs)) {
        if (!zhc::color::xy_to_rgb(mem.x / 65535.0f, mem.y / 65535.0f, rgb)) return false;
    } else if (have_hs) {
        rgb = zhc::color::hs_to_rgb(mem.hue * 360.0f / 254.0f, mem.sat / 254.0f);
    } else {
        return false;
    }
    zhc::color::format_hex(rgb, hex);
    return true;
}
}  // namespace

// ── fz_color (xy) ───────────────────────────────────────────────────

bool fz_color(const DecodedMessage& msg,
               const FzConverter&,
               const PreparedDefinition& def,
               RuntimeContext& ctx,
               FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    // lightingColorCtrl unified report decoder. Walks every attr the
    // ColorControl cluster might ship in a single AttributeReport so
    // we don't need a separate fz per axis. Besides the single axes it
    // emits the pairs Home Assistant speaks: `color_xy` "x,y" (CIE 1931,
    // four decimals) and `color_hs` "h,s" (0-360, 0-100), completed from
    // the remembered other axis when a report carries only one, and
    // `color_hex` "#rrggbb" (the colour at full brightness: from xy, or from
    // hue + saturation in hs mode).
    bool emitted = false;
    ColorMem mem{};
    const bool have_mem = color_mem_load(ctx, mem);
    bool xy_changed = false, hs_changed = false, mode_seen = false;
    // Attr 0x0000 currentHue (u8 [0,254]).
    if (const Value* v = msg.payload.find("0")) {
        if (v->type == ValueType::Uint && v->u <= 254) {
            Value o{}; o.type = ValueType::Uint; o.u = v->u;
            out.put("hue", o);
            mem.hue = static_cast<std::uint8_t>(v->u); mem.have |= kHaveHue;
            hs_changed = emitted = true;
        }
    }
    // Attr 0x0001 currentSaturation (u8 [0,254]).
    if (const Value* v = msg.payload.find("1")) {
        if (v->type == ValueType::Uint && v->u <= 254) {
            Value o{}; o.type = ValueType::Uint; o.u = v->u;
            out.put("saturation", o);
            mem.sat = static_cast<std::uint8_t>(v->u); mem.have |= kHaveSat;
            hs_changed = emitted = true;
        }
    }
    // Attr 0x0003 currentX / 0x0004 currentY (u16). z2m encodes CIE 1931
    // x/y as `raw / 65535`; emit float in [0,1].
    if (const Value* v = msg.payload.find("3")) {
        if (v->type == ValueType::Uint && v->u <= 0xFFFF) {
            Value o{}; o.type = ValueType::Float;
            o.f = static_cast<float>(v->u) / 65535.0f;
            out.put("color_x", o);
            mem.x = static_cast<std::uint16_t>(v->u); mem.have |= kHaveX;
            xy_changed = emitted = true;
        }
    }
    if (const Value* v = msg.payload.find("4")) {
        if (v->type == ValueType::Uint && v->u <= 0xFFFF) {
            Value o{}; o.type = ValueType::Float;
            o.f = static_cast<float>(v->u) / 65535.0f;
            out.put("color_y", o);
            mem.y = static_cast<std::uint16_t>(v->u); mem.have |= kHaveY;
            xy_changed = emitted = true;
        }
    }
    // Attr 0x0008 colorMode (enum8): 0 = hs, 1 = xy, 2 = color_temp
    // (z2m colorModeLookup). Emitted with the other attributes below.
    if (const Value* v = msg.payload.find("8")) {
        if (v->type == ValueType::Uint && v->u <= kModeColorTemp) {
            set_mode(mem, static_cast<std::uint8_t>(v->u));
            mode_seen = emitted = true;
        }
    }
    if (have_mem && (xy_changed || hs_changed || mode_seen)) color_mem_store(ctx, mem);
    if (xy_changed && (mem.have & kHaveX) && (mem.have & kHaveY)) {
        char b[24];
        const int n = std::snprintf(b, sizeof(b), "%.4f,%.4f", mem.x / 65535.0f, mem.y / 65535.0f);
        if (const char* str = (n > 0) ? ctx.alloc_str(b, static_cast<std::size_t>(n)) : nullptr) {
            Value o{}; o.type = ValueType::StringRef; o.str = str;
            out.put("color_xy", o);
        }
    }
    if (hs_changed && (mem.have & kHaveHue) && (mem.have & kHaveSat)) {
        char b[24];
        const int n = std::snprintf(b, sizeof(b), "%.1f,%.1f", mem.hue * 360.0f / 254.0f, mem.sat * 100.0f / 254.0f);
        if (const char* str = (n > 0) ? ctx.alloc_str(b, static_cast<std::size_t>(n)) : nullptr) {
            Value o{}; o.type = ValueType::StringRef; o.str = str;
            out.put("color_hs", o);
        }
    }
    // color_hex (mem_hex; color_state gives the hub's mirror the same value).
    // ponytail: per-device memory, as color_xy/color_hs: a multi-endpoint light's pair can mix endpoints.
    if (xy_changed || hs_changed || mode_seen) {
        char hex[8];
        if (mem_hex(mem, hex)) {
            if (const char* str = ctx.alloc_str(hex, 7)) {
                Value o{}; o.type = ValueType::StringRef; o.str = str;
                out.put("color_hex", o);
            }
        }
    }
    // Attr 0x0007 colorTemperature (u16 mireds). Same as fz_color_temp
    // — duplicating here so a device can wire just kFzColor and still
    // round-trip color_temp on bulbs that ship all three axes in one
    // report.
    if (const Value* v = msg.payload.find("7")) {
        if (v->type == ValueType::Uint) {
            Value o{}; o.type = ValueType::Uint; o.u = v->u;
            out.put("color_temp", o);
            emitted = true;
        }
    }
    // Attr 0x4000 enhancedCurrentHue (u16). Optional on legacy bulbs;
    // kept under a separate key so the SPA/rules engine can tell it
    // apart from the 8-bit `hue`.
    if (const Value* v = msg.payload.find("16384")) {
        if (v->type == ValueType::Uint) {
            Value o{}; o.type = ValueType::Uint; o.u = v->u;
            out.put("enhanced_hue", o);
            emitted = true;
        }
    }
    // color_mode, as z2m fz.color_colortemp + syncColorState: the colorMode
    // this frame carries, else the light's last known mode — its last
    // colorMode, or the mode of the last colour command sent (kTzColor /
    // kTzColorTemp; z2m's tz.light_color / light_colortemp return it as
    // state). z2m guesses a mode from the attributes when its state has none;
    // not here: this memory is lost on a hub restart, and a guess would then
    // overwrite the mode the shadow kept.
    // ponytail: one memory per device, so a multi-endpoint light only gets
    // the mode its frame carries; per-endpoint memory if one needs more.
    if (emitted && (mode_seen || def.endpoint_map_count == 0)) {
        if (const char* mode = mode_name(mem)) {
            Value o{}; o.type = ValueType::StringRef; o.str = mode;
            out.put("color_mode", o);
        }
    }
    return emitted;
}

extern const FzConverter kFzColor{
    .family            = FrameFamily::Zcl,
    .cluster           = "lightingColorCtrl",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_color },
    .user_config       = nullptr,
};

// ── fz_power_on_behavior (genOnOff 0x4003) ──────────────────────────

bool fz_power_on_behavior(const DecodedMessage& msg,
                            const FzConverter&,
                            const PreparedDefinition&,
                            RuntimeContext&,
                            FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    // genOnOff attr 0x4003 startUpOnOff (enum8):
    //   0=off, 1=on, 2=toggle, 0xFF=previous.
    const Value* v = msg.payload.find("16387");    // 0x4003 = 16387
    if (!v || v->type != ValueType::Uint) return false;
    const char* label = nullptr;
    switch (v->u) {
        case 0:    label = "off";      break;
        case 1:    label = "on";       break;
        case 2:    label = "toggle";   break;
        case 0xFF: label = "previous"; break;
    }
    if (!label) return false;
    Value o{}; o.type = ValueType::StringRef; o.str = label;
    out.put("power_on_behavior", o);
    return true;
}

extern const FzConverter kFzPowerOnBehavior{
    .family            = FrameFamily::Zcl,
    .cluster           = "genOnOff",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_power_on_behavior },
    .user_config       = nullptr,
};

// ── fz_ignore ───────────────────────────────────────────────────────

bool fz_ignore(const DecodedMessage&,
                const FzConverter&,
                const PreparedDefinition&,
                RuntimeContext&,
                FixedPayload<ZHC_FIXED_PAYLOAD_CAP>&) {
    return true;
}

ZHC_FZ_IGNORE(kFzIgnoreOccupancyReport,    "msOccupancySensing");
ZHC_FZ_IGNORE(kFzIgnoreIlluminanceReport,  "msIlluminanceMeasurement");

// ── Cluster-command action converters ───────────────────────────────
//
// Each handler emits `action = "<literal>"`. The string pointer must
// outlive the dispatch call — enforced here by using a static-storage
// string literal in each trampoline. ZCL cluster-specific commands
// travel Client→Server (device is client), so `direction` pins to
// `ClientToServer` to avoid a stray AttributeReport matching.

namespace {

bool emit_action(const char* label,
                  FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    Value v{};
    v.type = ValueType::StringRef;
    v.str  = label;
    out.put("action", v);
    return true;
}

bool fz_cmd_on(const DecodedMessage&, const FzConverter&,
                const PreparedDefinition&, RuntimeContext&,
                FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    return emit_action("on", out);
}

bool fz_cmd_off(const DecodedMessage&, const FzConverter&,
                 const PreparedDefinition&, RuntimeContext&,
                 FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    return emit_action("off", out);
}

bool fz_cmd_toggle(const DecodedMessage&, const FzConverter&,
                    const PreparedDefinition&, RuntimeContext&,
                    FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    return emit_action("toggle", out);
}

// ZCL header = 3 bytes (FC, TSN, CmdID) or 5 when manu-specific.
// Payload follows at that offset inside `raw_data`.
std::size_t zcl_hdr_len(const DecodedMessage& msg) {
    return msg.manufacturer_specific ? 5u : 3u;
}

bool fz_cmd_move_to_level(const DecodedMessage& msg, const FzConverter&,
                           const PreparedDefinition&, RuntimeContext&,
                           FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    emit_action("brightness_move_to_level", out);
    // Payload: level u8, transition_time u16 LE.
    const std::size_t off = zcl_hdr_len(msg);
    if (msg.raw_data.size() >= off + 1) {
        Value v{}; v.type = ValueType::Uint; v.u = msg.raw_data[off];
        out.put("level", v);
    }
    return true;
}

bool fz_cmd_move_to_color_temp(const DecodedMessage& msg, const FzConverter&,
                                 const PreparedDefinition&, RuntimeContext&,
                                 FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    emit_action("color_temperature_move", out);
    // Payload: color_temp u16 LE (mireds), transition_time u16 LE.
    const std::size_t off = zcl_hdr_len(msg);
    if (msg.raw_data.size() >= off + 2) {
        const std::uint16_t ct = static_cast<std::uint16_t>(msg.raw_data[off]) |
                                  (static_cast<std::uint16_t>(msg.raw_data[off + 1]) << 8);
        Value v{}; v.type = ValueType::Uint; v.u = ct;
        out.put("color_temperature", v);
    }
    return true;
}

bool fz_cmd_move_to_hue_and_sat(const DecodedMessage& msg, const FzConverter&,
                                  const PreparedDefinition&, RuntimeContext&,
                                  FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    emit_action("move_to_hue_and_saturation", out);
    // Payload: hue u8, saturation u8, transition_time u16 LE.
    const std::size_t off = zcl_hdr_len(msg);
    if (msg.raw_data.size() >= off + 2) {
        Value h{}; h.type = ValueType::Uint; h.u = msg.raw_data[off];
        out.put("hue", h);
        Value s{}; s.type = ValueType::Uint; s.u = msg.raw_data[off + 1];
        out.put("saturation", s);
    }
    return true;
}

bool fz_cmd_step(const DecodedMessage& msg, const FzConverter&,
                  const PreparedDefinition&, RuntimeContext&,
                  FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    // Payload: step_mode u8, step_size u8, transition_time u16 LE.
    const std::size_t off = zcl_hdr_len(msg);
    if (msg.raw_data.size() < off + 4) return false;
    const std::uint8_t mode = msg.raw_data[off];
    const std::uint8_t size = msg.raw_data[off + 1];
    const std::uint16_t tt  = static_cast<std::uint16_t>(msg.raw_data[off + 2]) |
                               (static_cast<std::uint16_t>(msg.raw_data[off + 3]) << 8);

    const char* label = (mode == 0) ? "brightness_step_up" :
                         (mode == 1) ? "brightness_step_down" :
                                        nullptr;
    if (!label) return false;   // reserved mode values — drop

    emit_action(label, out);

    Value sz{}; sz.type = ValueType::Uint; sz.u = size;
    out.put("action_step_size", sz);

    Value tf{}; tf.type = ValueType::Float; tf.f = static_cast<float>(tt) / 10.0f;
    out.put("action_transition_time", tf);
    return true;
}

}  // namespace

extern const FzConverter kFzCommandOn{
    .family            = FrameFamily::Zcl,
    .cluster           = "genOnOff",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x01,   // ZCL genOnOff cmd On
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_cmd_on },
    .user_config       = nullptr,
};

extern const FzConverter kFzCommandOff{
    .family            = FrameFamily::Zcl,
    .cluster           = "genOnOff",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x00,   // ZCL genOnOff cmd Off
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_cmd_off },
    .user_config       = nullptr,
};

// genOnOff cmd 0x40 commandOffWithEffect — payload [effect_id u8,
// variant u8] is ignored; we emit the same `action="off"` as plain
// commandOff so downstream consumers don't need special handling.
extern const FzConverter kFzCommandOffWithEffect{
    .family            = FrameFamily::Zcl,
    .cluster           = "genOnOff",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x40,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_cmd_off },
    .user_config       = nullptr,
};

extern const FzConverter kFzCommandToggle{
    .family            = FrameFamily::Zcl,
    .cluster           = "genOnOff",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x02,   // ZCL genOnOff cmd Toggle
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_cmd_toggle },
    .user_config       = nullptr,
};

extern const FzConverter kFzCommandMoveToLevel{
    .family            = FrameFamily::Zcl,
    .cluster           = "genLevelCtrl",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x00,   // genLevelCtrl cmd MoveToLevel
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_cmd_move_to_level },
    .user_config       = nullptr,
};

extern const FzConverter kFzCommandMoveToColorTemp{
    .family            = FrameFamily::Zcl,
    .cluster           = "lightingColorCtrl",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x0A,   // lightingColorCtrl cmd MoveToColorTemp
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_cmd_move_to_color_temp },
    .user_config       = nullptr,
};

extern const FzConverter kFzCommandMoveToHueAndSaturation{
    .family            = FrameFamily::Zcl,
    .cluster           = "lightingColorCtrl",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x06,   // lightingColorCtrl cmd MoveToHueAndSat
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_cmd_move_to_hue_and_sat },
    .user_config       = nullptr,
};

extern const FzConverter kFzCommandStep{
    .family            = FrameFamily::Zcl,
    .cluster           = "genLevelCtrl",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x02,   // genLevelCtrl cmd Step
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_cmd_step },
    .user_config       = nullptr,
};

namespace {

bool fz_cmd_move(const DecodedMessage& msg, const FzConverter&,
                  const PreparedDefinition&, RuntimeContext&,
                  FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    // Payload: move_mode u8 (0=up, 1=down), rate u8.
    const std::size_t off = zcl_hdr_len(msg);
    if (msg.raw_data.size() < off + 2) return false;
    const std::uint8_t mode = msg.raw_data[off];
    const std::uint8_t rate = msg.raw_data[off + 1];
    const char* label = (mode == 0) ? "brightness_move_up" :
                         (mode == 1) ? "brightness_move_down" :
                                        nullptr;
    if (!label) return false;
    emit_action(label, out);
    Value r{}; r.type = ValueType::Uint; r.u = rate;
    out.put("action_rate", r);
    return true;
}

bool fz_cmd_stop(const DecodedMessage&, const FzConverter&,
                  const PreparedDefinition&, RuntimeContext&,
                  FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    return emit_action("brightness_stop", out);
}

// ColorCtrl move-style commands (z2m fz.command_move_hue,
// fz.command_move_color_temperature). Movemode lookup matches
// z2m: 1 = up/move, 3 = down, 0 (and any other) = stop.

bool fz_cmd_move_hue(const DecodedMessage& msg, const FzConverter&,
                      const PreparedDefinition&, RuntimeContext&,
                      FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    // Payload: move_mode u8, rate u8.
    const std::size_t off = zcl_hdr_len(msg);
    if (msg.raw_data.size() < off + 2) return false;
    const std::uint8_t mode = msg.raw_data[off];
    const std::uint8_t rate = msg.raw_data[off + 1];
    const char* sub = (mode == 1) ? "move" : (mode == 3) ? "down" : "stop";
    char buf[16];                                // "hue_<8>"
    std::size_t i = 0;
    const char* p = "hue_";
    while (*p && i + 1 < sizeof(buf)) buf[i++] = *p++;
    p = sub;
    while (*p && i + 1 < sizeof(buf)) buf[i++] = *p++;
    buf[i] = '\0';
    static char ring[3][16];
    static unsigned ring_idx = 0;
    auto& slot = ring[ring_idx++ % 3];
    std::memcpy(slot, buf, i + 1);
    Value a{}; a.type = ValueType::StringRef; a.str = slot;
    out.put("action", a);
    Value r{}; r.type = ValueType::Uint; r.u = rate;
    out.put("action_rate", r);
    return true;
}

bool fz_cmd_move_to_color(const DecodedMessage& msg, const FzConverter&,
                           const PreparedDefinition&, RuntimeContext&,
                           FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    // Payload: colorx u16le, colory u16le, transition_time u16le.
    const std::size_t off = zcl_hdr_len(msg);
    if (msg.raw_data.size() < off + 4) return false;
    emit_action("color_move", out);
    const std::uint16_t cx = static_cast<std::uint16_t>(msg.raw_data[off]) |
                              (static_cast<std::uint16_t>(msg.raw_data[off + 1]) << 8);
    const std::uint16_t cy = static_cast<std::uint16_t>(msg.raw_data[off + 2]) |
                              (static_cast<std::uint16_t>(msg.raw_data[off + 3]) << 8);
    Value vx{}; vx.type = ValueType::Uint; vx.u = cx;
    out.put("action_color_x", vx);
    Value vy{}; vy.type = ValueType::Uint; vy.u = cy;
    out.put("action_color_y", vy);
    if (msg.raw_data.size() >= off + 6) {
        const std::uint16_t tt = static_cast<std::uint16_t>(msg.raw_data[off + 4]) |
                                  (static_cast<std::uint16_t>(msg.raw_data[off + 5]) << 8);
        Value vt{}; vt.type = ValueType::Float; vt.f = static_cast<float>(tt) / 10.0f;
        out.put("action_transition_time", vt);
    }
    return true;
}

bool fz_cmd_move_color_temperature(const DecodedMessage& msg, const FzConverter&,
                                     const PreparedDefinition&, RuntimeContext&,
                                     FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    // Payload: move_mode u8, rate u16le, min u16le, max u16le.
    const std::size_t off = zcl_hdr_len(msg);
    if (msg.raw_data.size() < off + 1) return false;
    const std::uint8_t mode = msg.raw_data[off];
    const char* sub = (mode == 1) ? "up" : (mode == 3) ? "down" : "stop";
    char buf[40];                                // "color_temperature_move_<down>"
    const char* prefix = "color_temperature_move_";
    std::size_t i = 0;
    while (prefix[i] != '\0' && i + 1 < sizeof(buf)) { buf[i] = prefix[i]; ++i; }
    std::size_t k = 0;
    while (sub[k] != '\0' && i + 1 < sizeof(buf)) buf[i++] = sub[k++];
    buf[i] = '\0';
    static char ct_ring[3][40];
    static unsigned ct_ring_idx = 0;
    auto& slot = ct_ring[ct_ring_idx++ % 3];
    std::memcpy(slot, buf, i + 1);
    Value a{}; a.type = ValueType::StringRef; a.str = slot;
    out.put("action", a);
    if (msg.raw_data.size() >= off + 3) {
        const std::uint16_t rate = static_cast<std::uint16_t>(msg.raw_data[off + 1]) |
                                    (static_cast<std::uint16_t>(msg.raw_data[off + 2]) << 8);
        Value r{}; r.type = ValueType::Uint; r.u = rate;
        out.put("action_rate", r);
    }
    if (msg.raw_data.size() >= off + 5) {
        const std::uint16_t min = static_cast<std::uint16_t>(msg.raw_data[off + 3]) |
                                   (static_cast<std::uint16_t>(msg.raw_data[off + 4]) << 8);
        Value m{}; m.type = ValueType::Uint; m.u = min;
        out.put("action_minimum", m);
    }
    if (msg.raw_data.size() >= off + 7) {
        const std::uint16_t max = static_cast<std::uint16_t>(msg.raw_data[off + 5]) |
                                   (static_cast<std::uint16_t>(msg.raw_data[off + 6]) << 8);
        Value m{}; m.type = ValueType::Uint; m.u = max;
        out.put("action_maximum", m);
    }
    return true;
}

}  // namespace

extern const FzConverter kFzCommandMoveHue{
    .family            = FrameFamily::Zcl,
    .cluster           = "lightingColorCtrl",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x01,   // lightingColorCtrl cmd MoveHue
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_cmd_move_hue },
    .user_config       = nullptr,
};

extern const FzConverter kFzCommandMoveToColor{
    .family            = FrameFamily::Zcl,
    .cluster           = "lightingColorCtrl",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x07,   // lightingColorCtrl cmd MoveToColor
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_cmd_move_to_color },
    .user_config       = nullptr,
};

extern const FzConverter kFzCommandMoveColorTemperature{
    .family            = FrameFamily::Zcl,
    .cluster           = "lightingColorCtrl",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x4B,   // lightingColorCtrl cmd MoveColorTemp
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_cmd_move_color_temperature },
    .user_config       = nullptr,
};

extern const FzConverter kFzCommandMove{
    .family            = FrameFamily::Zcl,
    .cluster           = "genLevelCtrl",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x01,   // genLevelCtrl cmd Move
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_cmd_move },
    .user_config       = nullptr,
};

extern const FzConverter kFzCommandStop{
    .family            = FrameFamily::Zcl,
    .cluster           = "genLevelCtrl",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x03,   // genLevelCtrl cmd Stop
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_cmd_stop },
    .user_config       = nullptr,
};

extern const FzConverter kFzCommandStopWithOnOff{
    .family            = FrameFamily::Zcl,
    .cluster           = "genLevelCtrl",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x07,   // genLevelCtrl cmd StopWithOnOff
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_cmd_stop },
    .user_config       = nullptr,
};

namespace {
bool fz_cmd_cover_open(const DecodedMessage&, const FzConverter&,
                        const PreparedDefinition&, RuntimeContext&,
                        FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    return emit_action("open", out);
}
bool fz_cmd_cover_close(const DecodedMessage&, const FzConverter&,
                         const PreparedDefinition&, RuntimeContext&,
                         FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    return emit_action("close", out);
}
bool fz_cmd_cover_stop(const DecodedMessage&, const FzConverter&,
                        const PreparedDefinition&, RuntimeContext&,
                        FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    return emit_action("stop", out);
}
}  // namespace

extern const FzConverter kFzCommandCoverOpen{
    .family            = FrameFamily::Zcl,
    .cluster           = "closuresWindowCovering",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x00,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_cmd_cover_open },
    .user_config       = nullptr,
};
extern const FzConverter kFzCommandCoverClose{
    .family            = FrameFamily::Zcl,
    .cluster           = "closuresWindowCovering",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x01,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_cmd_cover_close },
    .user_config       = nullptr,
};
extern const FzConverter kFzCommandCoverStop{
    .family            = FrameFamily::Zcl,
    .cluster           = "closuresWindowCovering",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x02,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_cmd_cover_stop },
    .user_config       = nullptr,
};

// ── Temperature / humidity / pressure / illuminance ──────────────────

// z2m modernExtend `luxScale`: the ZCL measuredValue is 10000 * log10(lux) + 1,
// and 0 means "too low to be measured", published as 0 lux (v26.107.0, #13124)
// instead of the curve's 0.9998. Not rounded -- `m.illuminance()` sets no
// precision, so z2m publishes the float as computed.
float lux_from_measured_value(std::uint64_t raw) {
    if (raw == 0) return 0.0f;
    return static_cast<float>(std::pow(10.0, (static_cast<double>(raw) - 1.0) / 10000.0));
}

namespace {

bool fz_temperature(const DecodedMessage& msg, const FzConverter&,
                     const PreparedDefinition&, RuntimeContext&,
                     FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const Value* v = msg.payload.find("0");   // attr 0x0000 measuredValue
    if (!v) return false;
    std::int32_t raw = 0;
    if (v->type == ValueType::Int)       raw = static_cast<std::int32_t>(v->i);
    else if (v->type == ValueType::Uint) raw = static_cast<std::int32_t>(v->u);
    else return false;
    Value o{}; o.type = ValueType::Float;
    o.f = static_cast<float>(raw) / 100.0f;
    out.put("temperature", o);
    return true;
}

// genDeviceTempCfg (0x0002) attr 0x0000 currentTemperature (s16, whole °C).
// z2m `fz.device_temperature` returns the raw value unscaled.
bool fz_device_temperature(const DecodedMessage& msg, const FzConverter&,
                           const PreparedDefinition&, RuntimeContext&,
                           FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const Value* v = msg.payload.find("0");   // attr 0x0000 currentTemperature
    if (!v) return false;
    std::int32_t raw = 0;
    if (v->type == ValueType::Int)       raw = static_cast<std::int32_t>(v->i);
    else if (v->type == ValueType::Uint) raw = static_cast<std::int32_t>(v->u);
    else return false;
    Value o{}; o.type = ValueType::Int; o.i = raw;
    out.put("device_temperature", o);
    return true;
}

bool fz_humidity(const DecodedMessage& msg, const FzConverter&,
                   const PreparedDefinition&, RuntimeContext&,
                   FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const Value* v = msg.payload.find("0");
    if (!v || v->type != ValueType::Uint) return false;
    Value o{}; o.type = ValueType::Float;
    o.f = static_cast<float>(v->u) / 100.0f;
    out.put("humidity", o);
    return true;
}

// msSoilMoisture (0x0408) measuredValue (u16, 0.01 %). Mirrors fz_humidity.
bool fz_soil_moisture(const DecodedMessage& msg, const FzConverter&,
                        const PreparedDefinition&, RuntimeContext&,
                        FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const Value* v = msg.payload.find("0");
    if (!v) return false;
    std::int32_t raw = 0;
    if (v->type == ValueType::Uint)     raw = static_cast<std::int32_t>(v->u);
    else if (v->type == ValueType::Int) raw = static_cast<std::int32_t>(v->i);
    else return false;
    Value o{}; o.type = ValueType::Float;
    o.f = static_cast<float>(raw) / 100.0f;
    out.put("soil_moisture", o);
    return true;
}

bool fz_pressure(const DecodedMessage& msg, const FzConverter&,
                  const PreparedDefinition&, RuntimeContext&,
                  FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const Value* v = msg.payload.find("0");
    if (!v) return false;
    std::int32_t raw = 0;
    if (v->type == ValueType::Int)       raw = static_cast<std::int32_t>(v->i);
    else if (v->type == ValueType::Uint) raw = static_cast<std::int32_t>(v->u);
    else return false;
    Value o{}; o.type = ValueType::Int; o.i = raw;
    out.put("pressure", o);
    return true;
}

bool fz_illuminance(const DecodedMessage& msg, const FzConverter&,
                     const PreparedDefinition&, RuntimeContext&,
                     FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const Value* v = msg.payload.find("0");
    if (!v || v->type != ValueType::Uint) return false;
    Value o{}; o.type = ValueType::Float; o.f = lux_from_measured_value(v->u);
    out.put("illuminance", o);
    return true;
}

bool fz_illuminance_raw(const DecodedMessage& msg, const FzConverter&,
                         const PreparedDefinition&, RuntimeContext&,
                         FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const Value* v = msg.payload.find("0");
    if (!v || v->type != ValueType::Uint) return false;
    Value o{}; o.type = ValueType::Uint; o.u = v->u;
    out.put("illuminance", o);
    return true;
}

bool fz_ias_zone_status_change(const DecodedMessage& msg, const FzConverter&,
                                const PreparedDefinition&, RuntimeContext&,
                                FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    // Payload (after ZCL header): zoneStatus:u16 LE, extendedStatus:u8,
    // zoneId:u8, delay:u16.  We only need zoneStatus.
    const std::size_t hdr = msg.manufacturer_specific ? 5 : 3;
    if (msg.raw_data.size() < hdr + 2) return false;
    const std::uint16_t status =
        static_cast<std::uint16_t>(msg.raw_data[hdr]) |
        (static_cast<std::uint16_t>(msg.raw_data[hdr + 1]) << 8);

    Value v{}; v.type = ValueType::Bool;
    v.b = (status & 0x0001) != 0; out.put("alarm_1",     v);
    v.b = (status & 0x0002) != 0; out.put("alarm_2",     v);
    v.b = (status & 0x0004) != 0; out.put("tamper",      v);
    v.b = (status & 0x0008) != 0; out.put("battery_low", v);
    return true;
}

}  // namespace

extern const FzConverter kFzTemperature{
    .family            = FrameFamily::Zcl,
    .cluster           = "msTemperatureMeasurement",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_temperature },
    .user_config       = nullptr,
};

extern const FzConverter kFzDeviceTemperature{
    .family            = FrameFamily::Zcl,
    .cluster           = "genDeviceTempCfg",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_device_temperature },
    .user_config       = nullptr,
};

extern const FzConverter kFzHumidity{
    .family            = FrameFamily::Zcl,
    .cluster           = "msRelativeHumidity",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_humidity },
    .user_config       = nullptr,
};

extern const FzConverter kFzPressure{
    .family            = FrameFamily::Zcl,
    .cluster           = "msPressureMeasurement",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_pressure },
    .user_config       = nullptr,
};

extern const FzConverter kFzIlluminance{
    .family            = FrameFamily::Zcl,
    .cluster           = "msIlluminanceMeasurement",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_illuminance },
    .user_config       = nullptr,
};

extern const FzConverter kFzIlluminanceRaw{
    .family            = FrameFamily::Zcl,
    .cluster           = "msIlluminanceMeasurement",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_illuminance_raw },
    .user_config       = nullptr,
};

extern const FzConverter kFzSoilMoisture{
    .family            = FrameFamily::Zcl,
    .cluster           = "msSoilMoisture",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_soil_moisture },
    .user_config       = nullptr,
};

extern const FzConverter kFzIasZoneStatusChange{
    .family            = FrameFamily::Zcl,
    .cluster           = "ssIasZone",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x00,   // commandStatusChangeNotification
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    // ZoneStatusChangeNotification flows server (device) → client
    // (coord); FC bit 3 = 1 in the inbound frame.
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_ias_zone_status_change },
    .user_config       = nullptr,
};

// ── zone-type-specific IAS converters ────────────────────────────────

namespace {

// user_config points at a static label + bit selector. Most z2m
// `fz.ias_*_alarm` decoders read bit 0 (alarm_1); a few
// (`fz.ias_occupancy_alarm_2` and friends) read bit 1 instead.
// `invert`: z2m publishes `contact = !(zoneStatus bit0)` (closed door =
// magnet present = bit0 clear = contact:true) for every zoneType:"contact"
// device — both fz.ias_contact_alarm_1 and the modernExtend iasZoneAlarm
// (which sets invertAlarmPayload = (zoneType==="contact")). So the contact
// label inverts. A device that additionally sets z2m `invertAlarm:true`
// double-inverts back to raw bit0 → use the non-inverting kLbl_ContactNI.
// `alarm_only`: publish the alarm key alone, for z2m zoneAttributes that leave
// out tamper / battery_low (a device that reports tamper elsewhere would
// otherwise see the zone's always-clear bit overwrite it).
struct IasAlarmLabel { const char* alarm_1; std::uint8_t bit = 0; bool invert = false; bool alarm_only = false; };

bool fz_ias_typed(const DecodedMessage& msg, const FzConverter& self,
                   const PreparedDefinition&, RuntimeContext&,
                   FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const std::size_t hdr = msg.manufacturer_specific ? 5 : 3;
    if (msg.raw_data.size() < hdr + 2) return false;
    const std::uint16_t status =
        static_cast<std::uint16_t>(msg.raw_data[hdr]) |
        (static_cast<std::uint16_t>(msg.raw_data[hdr + 1]) << 8);

    const auto* cfg = reinterpret_cast<const IasAlarmLabel*>(self.user_config);
    if (!cfg || !cfg->alarm_1) return false;

    Value v{}; v.type = ValueType::Bool;
    const bool raw_bit = (status & (1u << cfg->bit)) != 0;
    v.b = cfg->invert ? !raw_bit : raw_bit; out.put(cfg->alarm_1,  v);
    if (cfg->alarm_only) return true;
    v.b = (status & 0x0004) != 0; out.put("tamper",      v);
    v.b = (status & 0x0008) != 0; out.put("battery_low", v);
    return true;
}

constexpr IasAlarmLabel kLbl_Contact     { "contact",         0, true };  // z2m inverts contact: contact = !bit0
constexpr IasAlarmLabel kLbl_ContactNI   { "contact",         0, false }; // invertAlarm:true devices (vsmart HS-SEDR) → raw bit0
// z2m m.iasZoneAlarm({zoneType:"contact", zoneAttributes:["alarm_1","alarm_2",…]})
// `bothAlarms` split: contact_alarm_1 (!bit0) + contact_alarm_2 (!bit1).
// zoneType:"contact" sets invertAlarmPayload, so BOTH alarm keys are inverted.
// EZVIZ CS-T2C.
constexpr IasAlarmLabel kLbl_Contact1    { "contact_alarm_1", 0, true };
constexpr IasAlarmLabel kLbl_Contact2    { "contact_alarm_2", 1, true };
constexpr IasAlarmLabel kLbl_Motion      { "occupancy",       0 };
constexpr IasAlarmLabel kLbl_Motion2     { "occupancy",       1 };  // z2m fz.ias_occupancy_alarm_2
// z2m m.iasZoneAlarm({zoneType:"occupancy", zoneAttributes:["alarm_1","alarm_2",…]})
// `bothAlarms` split: occupancy_alarm_1 (bit 0) + occupancy_alarm_2 (bit 1).
// iLightsIn HSSA18-Z-MID.
constexpr IasAlarmLabel kLbl_OccAlarm1   { "occupancy_alarm_1", 0 };
constexpr IasAlarmLabel kLbl_OccAlarm2   { "occupancy_alarm_2", 1 };
constexpr IasAlarmLabel kLbl_WaterLeak   { "water_leak",      0 };
// z2m m.iasZoneAlarm({zoneType:"water_leak", zoneAttributes:["alarm_1","alarm_2",…]})
// sets `bothAlarms`, splitting the alarm into two keys: `water_leak_alarm_1`
// (zoneStatus bit 0) and `water_leak_alarm_2` (bit 1). Distinct from the
// single-alarm `kFzIasWaterLeakAlarm` above (bare `water_leak`). BlitzWolf
// BW-IS9.
constexpr IasAlarmLabel kLbl_WaterLeak1  { "water_leak_alarm_1", 0 };
constexpr IasAlarmLabel kLbl_WaterLeak2  { "water_leak_alarm_2", 1 };
constexpr IasAlarmLabel kLbl_Smoke       { "smoke",           0 };
constexpr IasAlarmLabel kLbl_Co          { "carbon_monoxide", 0 };
constexpr IasAlarmLabel kLbl_Vibration   { "vibration",       0 };
constexpr IasAlarmLabel kLbl_Vibration2  { "vibration",       1 };  // z2m fz.ias_occupancy_alarm_2 (Bitron AV2010/33)
constexpr IasAlarmLabel kLbl_Rain        { "rain",            0 };  // eWeLink WS01 rainfall
constexpr IasAlarmLabel kLbl_Gas         { "gas",             0 };  // z2m fz.ias_gas_alarm_1
constexpr IasAlarmLabel kLbl_Gas2        { "gas",             1 };  // z2m fz.ias_gas_alarm_2
// z2m m.iasZoneAlarm({zoneType: "alarm"}) publishes the single key `alarm`
// (both alarm_1/alarm_2 collapse onto it). Used by generic sirens (adeo
// LDSENK06). bit 0 → `alarm`.
constexpr IasAlarmLabel kLbl_Alarm       { "alarm",           0 };
// z2m fz.ias_sos_alarm_2: SOS / panic button reports on zoneStatus bit 1,
// published as `sos` (Feibit SEB01ZB SOS button).
constexpr IasAlarmLabel kLbl_Sos2        { "sos",             1 };
// z2m m.iasZoneAlarm({zoneType:"sos", zoneAttributes:["alarm_1", …]}):
// `sos` from bit 0 (Owon PB206).
constexpr IasAlarmLabel kLbl_Sos         { "sos",             0 };
// zoneType "contact", zoneAttributes ["alarm_1"] only (Sonoff SNZT-04P,
// whose tamper is 0xFC11 attribute 0x2000).
constexpr IasAlarmLabel kLbl_ContactOnly { "contact",         0, true, true };
// zoneType "occupancy", zoneAttributes ["alarm_1"] only (HOBEIAN ZG-204Z).
constexpr IasAlarmLabel kLbl_MotionOnly  { "occupancy",       0, false, true };
// zoneType "alarm", zoneAttributes ["alarm_1"] only (AduroSmart 81868).
constexpr IasAlarmLabel kLbl_AlarmOnly   { "alarm",           0, false, true };
// z2m lumi_smoke: `test` = zoneStatus bit 1 (test mode), next to the
// smoke alarm (Xiaomi JTYJ-GD-01LM/BW).
constexpr IasAlarmLabel kLbl_Test        { "test",            1 };

}  // namespace

#define ZHC_IAS_TYPED_CVT(name, cfg_ptr)                                   \
    extern const FzConverter name{                                         \
        .family            = FrameFamily::Zcl,                             \
        .cluster           = "ssIasZone",                                  \
        .type_mask         = type_bit(MessageType::Command),               \
        .command_id        = 0x00,                                         \
        .attr_id           = WILDCARD_ATTR_ID,                             \
        .endpoint          = WILDCARD_ENDPOINT,                            \
        .frame_flags_mask  = 0,                                            \
        .frame_flags_value = 0,                                            \
        .direction         = Direction::ServerToClient,                   \
        .fn                = { .zcl_fn = fz_ias_typed },                   \
        .user_config       = cfg_ptr,                                      \
    }

ZHC_IAS_TYPED_CVT(kFzIasContactAlarm,   &kLbl_Contact);
ZHC_IAS_TYPED_CVT(kFzIasContactAlarmNI, &kLbl_ContactNI);
ZHC_IAS_TYPED_CVT(kFzIasContactAlarm1,  &kLbl_Contact1);
ZHC_IAS_TYPED_CVT(kFzIasContactAlarm2,  &kLbl_Contact2);
ZHC_IAS_TYPED_CVT(kFzIasMotionAlarm,    &kLbl_Motion);
ZHC_IAS_TYPED_CVT(kFzIasMotionAlarm2,   &kLbl_Motion2);
ZHC_IAS_TYPED_CVT(kFzIasOccupancyAlarm1, &kLbl_OccAlarm1);
ZHC_IAS_TYPED_CVT(kFzIasOccupancyAlarm2, &kLbl_OccAlarm2);
ZHC_IAS_TYPED_CVT(kFzIasWaterLeakAlarm, &kLbl_WaterLeak);
ZHC_IAS_TYPED_CVT(kFzIasWaterLeakAlarm1, &kLbl_WaterLeak1);
ZHC_IAS_TYPED_CVT(kFzIasWaterLeakAlarm2, &kLbl_WaterLeak2);
ZHC_IAS_TYPED_CVT(kFzIasSmokeAlarm,     &kLbl_Smoke);
ZHC_IAS_TYPED_CVT(kFzIasCoAlarm,        &kLbl_Co);
ZHC_IAS_TYPED_CVT(kFzIasVibrationAlarm, &kLbl_Vibration);
ZHC_IAS_TYPED_CVT(kFzIasVibrationAlarm2, &kLbl_Vibration2);
ZHC_IAS_TYPED_CVT(kFzIasRainAlarm,      &kLbl_Rain);
ZHC_IAS_TYPED_CVT(kFzIasGasAlarm,       &kLbl_Gas);
ZHC_IAS_TYPED_CVT(kFzIasGasAlarm2,      &kLbl_Gas2);
ZHC_IAS_TYPED_CVT(kFzIasGenericAlarm,   &kLbl_Alarm);
ZHC_IAS_TYPED_CVT(kFzIasSosAlarm2,      &kLbl_Sos2);
ZHC_IAS_TYPED_CVT(kFzIasSosAlarm,       &kLbl_Sos);
ZHC_IAS_TYPED_CVT(kFzIasContactAlarmOnly, &kLbl_ContactOnly);
ZHC_IAS_TYPED_CVT(kFzIasMotionAlarmOnly,  &kLbl_MotionOnly);
ZHC_IAS_TYPED_CVT(kFzIasGenericAlarmOnly, &kLbl_AlarmOnly);
ZHC_IAS_TYPED_CVT(kFzIasTestBit,        &kLbl_Test);

// ── ssIasAce arm / panic command decoders ───────────────────────────
//
// Closes z2m fz.command_arm + fz.command_panic. Used by security
// keypads + key fobs (linkind ZS130000078, ZS130000178).
//
// commandArm   (cmd 0x00): u8 arm_mode, octstr code (u8 len + bytes),
//                          u8 zone_id. Emit `action` (lookup),
//                          `action_code`, `action_zone`.
// commandPanic (cmd 0x04): no body. Emit `action = "panic"`.

namespace {

constexpr const char* kArmModeLut[] = {
    "disarm",          // 0
    "arm_day_zones",   // 1
    "arm_night_zones", // 2
    "arm_all_zones",   // 3
    "exit_delay",      // 4
    "entry_delay",     // 5
    "not_ready",       // 6
    "in_alarm",        // 7
    "arming_stay",     // 8
    "arming_night",    // 9
    "arming_away",     // 10
};

bool fz_ias_ace_arm(const DecodedMessage& msg, const FzConverter&,
                     const PreparedDefinition&, RuntimeContext& ctx,
                     FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    if (msg.raw_body.size() < 2) return false;
    const std::uint8_t arm_mode = msg.raw_body[0];
    const std::uint8_t code_len = msg.raw_body[1];
    if (msg.raw_body.size() < 2u + code_len + 1u) return false;

    Value a{}; a.type = ValueType::StringRef;
    a.str = arm_mode < (sizeof(kArmModeLut) / sizeof(kArmModeLut[0]))
            ? kArmModeLut[arm_mode] : "unknown";
    out.put("action", a);

    // PIN code: copy into the per-dispatch arena so the StringRef
    // remains valid through the merge. Cap at 16 chars to match the
    // longest realistic ZCL ssIasAce code length; failure to allocate
    // (arena full) drops the field rather than dangling. The previous
    // 3-slot static ring could be clobbered by a 4th panel within the
    // same dispatch.
    const std::size_t kCodeCap = 15;   // +1 NUL fits in alloc_str
    const std::size_t n = code_len < kCodeCap ? code_len : kCodeCap;
    if (const char* s =
            ctx.alloc_str(reinterpret_cast<const char*>(msg.raw_body.data() + 2), n)) {
        Value c{}; c.type = ValueType::StringRef; c.str = s;
        out.put("action_code", c);
    }

    Value z{}; z.type = ValueType::Uint;
    z.u = msg.raw_body[2 + code_len];
    out.put("action_zone", z);
    return true;
}

bool fz_ias_ace_panic(const DecodedMessage&, const FzConverter&,
                       const PreparedDefinition&, RuntimeContext&,
                       FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    Value a{}; a.type = ValueType::StringRef; a.str = "panic";
    out.put("action", a);
    return true;
}

// commandArm variant that also surfaces the ZCL transaction sequence
// number. Mirrors z2m fz.command_arm_with_transaction, which wraps
// fz.command_arm and copies msg.meta.zclTransactionSequenceNumber into
// `action_transaction`. Used by Xfinity/Iris-family security keypads
// (UEI XHK1-UE/UEHK2AZ0, centralite, linkind) that expose the field.
bool fz_ias_ace_arm_with_transaction(const DecodedMessage& msg, const FzConverter& cv,
                                     const PreparedDefinition& def, RuntimeContext& ctx,
                                     FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    if (!fz_ias_ace_arm(msg, cv, def, ctx, out)) return false;
    Value t{}; t.type = ValueType::Uint; t.u = msg.transaction_sequence;
    out.put("action_transaction", t);
    return true;
}

}  // namespace

extern const FzConverter kFzIasAceArm{
    .family            = FrameFamily::Zcl,
    .cluster           = "ssIasAce",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x00,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_ias_ace_arm },
    .user_config       = nullptr,
};

extern const FzConverter kFzIasAceArmWithTransaction{
    .family            = FrameFamily::Zcl,
    .cluster           = "ssIasAce",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x00,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_ias_ace_arm_with_transaction },
    .user_config       = nullptr,
};

extern const FzConverter kFzIasAcePanic{
    .family            = FrameFamily::Zcl,
    .cluster           = "ssIasAce",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x04,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_ias_ace_panic },
    .user_config       = nullptr,
};

// ssIasAce commandEmergency (cmd 0x02). z2m fz.command_emergency
// equivalent — emits action="emergency". No body.
namespace {
bool fz_ias_ace_emergency(const DecodedMessage&, const FzConverter&,
                            const PreparedDefinition&, RuntimeContext&,
                            FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    Value a{}; a.type = ValueType::StringRef; a.str = "emergency";
    out.put("action", a);
    return true;
}
}  // namespace

extern const FzConverter kFzIasAceEmergency{
    .family            = FrameFamily::Zcl,
    .cluster           = "ssIasAce",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x02,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_ias_ace_emergency },
    .user_config       = nullptr,
};

// ssIasWd commandStartWarning shorthand (cmd 0x00) — `kTzWarningSimple`.
// z2m tz.warning_simple writes a single u16 `warningmode` (0=stop /
// 1=burglar / 2=fire / 3=emergency / 4=police_panic / 5=fire_panic /
// 6=emergency_panic) plus zero strobe + zero duration. Accepts a
// StringRef matching the labels above OR a raw uint mode.
namespace {
constexpr struct { const char* label; std::uint8_t mode; } kWarnModeLut[] = {
    {"stop",            0}, {"OFF",             0},
    {"burglar",         1},
    {"fire",            2},
    {"emergency",       3}, {"alarm",           3}, {"ON",              3},
    {"police_panic",    4},
    {"fire_panic",      5},
    {"emergency_panic", 6},
};

bool tz_ias_wd_warning_simple(std::string_view key, const Value& input,
                                const TzConverter&,
                                const PreparedDefinition&,
                                RuntimeContext&,
                                std::span<std::uint8_t> out, std::size_t& n) {
    if (key != "alarm" && key != "warning_simple") return false;
    std::uint8_t mode = 0;
    if (input.type == ValueType::Bool) mode = input.b ? 3 : 0;
    else if (input.type == ValueType::Uint) mode = static_cast<std::uint8_t>(input.u);
    else if (input.type == ValueType::Int)  mode = static_cast<std::uint8_t>(input.i);
    else if (input.type == ValueType::StringRef && input.str) {
        bool found = false;
        for (const auto& e : kWarnModeLut) {
            if (std::strcmp(e.label, input.str) == 0) {
                mode = e.mode; found = true; break;
            }
        }
        if (!found) return false;
    } else return false;

    // Build startWarning frame. Body per ZCL spec:
    //   warningmode_strobe_sirenLevel (u8: bits 0-3=mode, 4=strobe, 6-7=siren_level)
    //   warningduration u16 LE (seconds; 0 = device default)
    //   strobeDutyCycle u8 (0-100) ; strobeLevel u8 (0-3)
    if (out.size() < 8) return false;
    out[0] = 0x01;                          // fc cluster-specific
    out[1] = 0x00;                          // tsn
    out[2] = 0x00;                          // cmd startWarning
    // info byte: mode in low nibble, level very_high (3) in high bits
    const std::uint8_t info = mode | (mode != 0 ? (3u << 6) | (1u << 4) : 0u);
    out[3] = info;
    out[4] = 0x00; out[5] = 0x00;           // duration u16
    out[6] = 0x00;                          // strobe duty
    out[7] = 0x00;                          // strobe level
    n = 8;
    return true;
}

bool tz_ias_wd_squawk(std::string_view key, const Value& input,
                       const TzConverter&,
                       const PreparedDefinition&,
                       RuntimeContext&,
                       std::span<std::uint8_t> out, std::size_t& n) {
    if (key != "squawk") return false;
    // Pragmatic: accept Bool (true=armed-squawk default high) or
    // StringRef "system_is_armed"/"system_is_disarmed". Squawk
    // info: state(0=armed/1=disarmed) | strobe<<4 | level<<6.
    std::uint8_t state = 0;
    if (input.type == ValueType::Bool) state = input.b ? 0 : 1;
    else if (input.type == ValueType::StringRef && input.str) {
        if (std::strcmp(input.str, "system_is_armed") == 0)    state = 0;
        else if (std::strcmp(input.str, "system_is_disarmed") == 0) state = 1;
        else return false;
    } else if (input.type == ValueType::Uint) state = static_cast<std::uint8_t>(input.u);
    else return false;

    if (out.size() < 4) return false;
    out[0] = 0x01;                          // fc cluster-specific
    out[1] = 0x00;                          // tsn
    out[2] = 0x02;                          // cmd squawk
    // info: state | (strobe=1)<<4 | (level=very_high=3)<<6
    out[3] = state | (1u << 4) | (3u << 6);
    n = 4;
    return true;
}
}  // namespace

extern const TzConverter kTzIasWdWarningSimple{
    .key         = "alarm",
    .cluster     = "ssIasWd",
    .cluster_id  = 0x0502,
    .command_id  = 0x00,
    .fn          = tz_ias_wd_warning_simple,
    .user_config = nullptr,
};

extern const TzConverter kTzIasWdSquawk{
    .key         = "squawk",
    .cluster     = "ssIasWd",
    .cluster_id  = 0x0502,
    .command_id  = 0x02,
    .fn          = tz_ias_wd_squawk,
    .user_config = nullptr,
};

// ── ColorCtrl extras: enhanced_move_to_hue_and_saturation, color_loop_set ─

namespace {

bool fz_cmd_enhanced_move_to_hue_and_sat(const DecodedMessage& msg,
                                            const FzConverter&,
                                            const PreparedDefinition&,
                                            RuntimeContext&,
                                            FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    // Body: enhancehue u16le + saturation u8 + transtime u16le.
    const std::size_t off = msg.manufacturer_specific ? 5u : 3u;
    if (msg.raw_data.size() < off + 5) return false;
    const std::uint16_t enh =
        static_cast<std::uint16_t>(msg.raw_data[off]) |
        (static_cast<std::uint16_t>(msg.raw_data[off + 1]) << 8);
    const std::uint8_t sat = msg.raw_data[off + 2];
    const std::uint16_t tt =
        static_cast<std::uint16_t>(msg.raw_data[off + 3]) |
        (static_cast<std::uint16_t>(msg.raw_data[off + 4]) << 8);

    Value a{}; a.type = ValueType::StringRef;
    a.str = "enhanced_move_to_hue_and_saturation";
    out.put("action", a);

    Value e{}; e.type = ValueType::Uint; e.u = enh;
    out.put("action_enhanced_hue", e);

    Value h{}; h.type = ValueType::Uint;
    h.u = static_cast<std::uint32_t>(
        (static_cast<std::uint64_t>(enh) * 360u) / 65535u);
    out.put("action_hue", h);

    Value s{}; s.type = ValueType::Uint; s.u = sat;
    out.put("action_saturation", s);

    Value t{}; t.type = ValueType::Float;
    t.f = static_cast<float>(tt) / 10.0f;
    out.put("action_transition_time", t);
    return true;
}

constexpr const char* kColorLoopSetActionLut[] = {
    "deactivate",                                  // 0
    "activate_from_color_loop_start_enhanced_hue", // 1
    "activate_from_enhanced_current_hue",          // 2
};

bool fz_cmd_color_loop_set(const DecodedMessage& msg, const FzConverter&,
                             const PreparedDefinition&, RuntimeContext&,
                             FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    // Body: updateflags u8 + action u8 + direction u8 + time u16le +
    //       startHue u16le.
    const std::size_t off = msg.manufacturer_specific ? 5u : 3u;
    if (msg.raw_data.size() < off + 1) return false;
    const std::uint8_t flags = msg.raw_data[off];
    Value f{}; f.type = ValueType::Uint; f.u = flags;
    out.put("action_update_flags", f);

    if (msg.raw_data.size() >= off + 2) {
        const std::uint8_t act = msg.raw_data[off + 1];
        Value a{}; a.type = ValueType::StringRef;
        a.str = act < (sizeof(kColorLoopSetActionLut)/sizeof(kColorLoopSetActionLut[0]))
                ? kColorLoopSetActionLut[act] : "color_loop_set";
        out.put("action", a);
    }
    return true;
}

bool fz_tint_scene(const DecodedMessage& msg, const FzConverter&,
                     const PreparedDefinition&, RuntimeContext& ctx,
                     FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    // genBasic.write of attr 0x4005 — z2m emits action = "scene_<n>".
    const Value* v = msg.payload.find("16389");
    if (!v || v->type != ValueType::Uint) return false;
    char tmp[24];
    const int n = std::snprintf(tmp, sizeof(tmp), "scene_%u",
                                  static_cast<unsigned>(v->u));
    if (n <= 0) return false;
    const std::size_t slen =
        static_cast<std::size_t>(n) >= sizeof(tmp) ? sizeof(tmp) - 1
                                                    : static_cast<std::size_t>(n);
    const char* s = ctx.alloc_str(tmp, slen);
    if (!s) return false;
    Value a{}; a.type = ValueType::StringRef; a.str = s;
    out.put("action", a);
    return true;
}

}  // namespace

extern const FzConverter kFzCommandEnhancedMoveToHueAndSat{
    .family            = FrameFamily::Zcl,
    .cluster           = "lightingColorCtrl",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x43,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_cmd_enhanced_move_to_hue_and_sat },
    .user_config       = nullptr,
};

extern const FzConverter kFzCommandColorLoopSet{
    .family            = FrameFamily::Zcl,
    .cluster           = "lightingColorCtrl",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x44,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_cmd_color_loop_set },
    .user_config       = nullptr,
};

// genBasic write of attr 0x4005 (16389) — Tint scene picker. z2m
// `fz.tint_scene` equivalent. Emits action = "scene_<n>".
extern const FzConverter kFzTintScene{
    .family            = FrameFamily::Zcl,
    .cluster           = "genBasic",
    .type_mask         = type_bit(MessageType::Write),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_tint_scene },
    .user_config       = nullptr,
};

#undef ZHC_IAS_TYPED_CVT

// ── power_on_behavior (genOnOff attr 0x4003) ─────────────────────────

namespace {

bool fz_pob1(const DecodedMessage& msg, const FzConverter&,
              const PreparedDefinition&, RuntimeContext&,
              FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    // Attr id 0x4003 = 16387 — payload key formatted as decimal.
    const Value* v = msg.payload.find("16387");
    if (!v || v->type != ValueType::Uint) return false;
    const char* label = nullptr;
    switch (v->u) {
        case 0:   label = "off";      break;
        case 1:   label = "on";       break;
        case 2:   label = "toggle";   break;
        case 255: label = "previous"; break;
        default:  return false;
    }
    Value o{}; o.type = ValueType::StringRef; o.str = label;
    out.put("power_on_behavior", o);
    return true;
}

bool tz_pob1(std::string_view key, const Value& input, const TzConverter&,
              const PreparedDefinition&, RuntimeContext&,
              std::span<std::uint8_t> out_frame, std::size_t& out_size) {
    if (key != "power_on_behavior") return false;

    std::uint8_t val = 0xFF;
    if (input.type == ValueType::StringRef && input.str) {
        if (std::strcmp(input.str, "off")      == 0) val = 0;
        else if (std::strcmp(input.str, "on")  == 0) val = 1;
        else if (std::strcmp(input.str, "toggle")   == 0) val = 2;
        else if (std::strcmp(input.str, "previous") == 0) val = 0xFF;
        else return false;
    } else if (input.type == ValueType::Uint) {
        // SPA's device.attr.set path forwards an int32 — accept 0/1/2/255.
        val = static_cast<std::uint8_t>(input.u == 0xFF || input.u <= 2 ? input.u : 0xFF);
        if (val != 0 && val != 1 && val != 2 && val != 0xFF) return false;
    } else {
        return false;
    }

    if (out_frame.size() < 8) return false;
    // ZCL writeAttributes: FC=0x10 (profile-wide, disable-default-response
    // off). TSN fill-in by adapter. CmdID=0x02.
    // Body: attrId LE (2), dataType u8, value u8.
    out_frame[0] = 0x10; out_frame[1] = 0; out_frame[2] = 0x02;
    out_frame[3] = 0x03; out_frame[4] = 0x40;     // attr 0x4003 LE
    out_frame[5] = 0x30;                          // dataType enum8
    out_frame[6] = val;
    out_size = 7;
    return true;
}

}  // namespace

extern const FzConverter kFzPowerOnBehavior1{
    .family            = FrameFamily::Zcl,
    .cluster           = "genOnOff",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_pob1 },
    .user_config       = nullptr,
};

extern const TzConverter kTzPowerOnBehavior1{
    .key         = "power_on_behavior",
    .cluster     = "genOnOff",
    .cluster_id  = 0x0006,
    .command_id  = 0x02,        // Write Attributes
    .fn          = tz_pob1,
    .user_config = nullptr,
};

// ── genOnOff onWithTimedOff (cmd 0x42) — countdown setter ────────────
//
// z2m-source: lib/tuya.ts tuyaTz.on_off_countdown.
// Body per ZCL spec: ctrlbits(1) + ontime(2 LE) + offwaittime(2 LE).
// z2m mirrors `ontime` into `offwaittime` per Tuya doc.

namespace {

bool tz_on_with_timed_off(std::string_view key, const Value& input,
                            const TzConverter&,
                            const PreparedDefinition&, RuntimeContext&,
                            std::span<std::uint8_t> out_frame,
                            std::size_t& out_size) {
    out_size = 0;
    if (key != "countdown") return false;

    // Range 0..43200s (12h). 0 cancels a running countdown.
    std::uint32_t seconds = 0;
    if (input.type == ValueType::Uint) {
        seconds = static_cast<std::uint32_t>(input.u);
    } else if (input.type == ValueType::Int) {
        if (input.i < 0) return false;
        seconds = static_cast<std::uint32_t>(input.i);
    } else {
        return false;
    }
    if (seconds > 43200) return false;

    if (out_frame.size() < 8) return false;
    // FC=0x11 (cluster-specific cmd + disable-default-response). TSN
    // patched by adapter. CmdID=0x42.
    const std::uint16_t t = static_cast<std::uint16_t>(seconds);
    out_frame[0] = 0x11;
    out_frame[1] = 0;
    out_frame[2] = 0x42;
    out_frame[3] = 0x00;                                   // ctrlbits
    out_frame[4] = static_cast<std::uint8_t>(t & 0xFF);    // ontime LE
    out_frame[5] = static_cast<std::uint8_t>((t >> 8) & 0xFF);
    out_frame[6] = static_cast<std::uint8_t>(t & 0xFF);    // offwaittime LE
    out_frame[7] = static_cast<std::uint8_t>((t >> 8) & 0xFF);
    out_size = 8;
    return true;
}

}  // namespace

extern const TzConverter kTzOnWithTimedOff{
    .key         = "countdown",
    .cluster     = "genOnOff",
    .cluster_id  = 0x0006,
    .command_id  = 0x42,        // onWithTimedOff
    .fn          = tz_on_with_timed_off,
    .user_config = nullptr,
};

namespace {
constexpr ZclAttrRow kOnOffCountdownRows[] = { {0x4001, "countdown"}, {0x4002, "countdown"} };
constexpr ZclAttrMap kOnOffCountdownMap{ kOnOffCountdownRows, 2 };
}  // namespace

extern const FzConverter kFzOnOffCountdown = zcl_attr_fz("genOnOff", &kOnOffCountdownMap);

namespace {
// The first matching label wins on write, the first matching value on read.
constexpr ZclWriteLookup kAcLouver[] = {
    {"fully_closed", 1}, {"fully_open", 2}, {"quarter_open", 3}, {"half_open", 4},
    {"three_quarters_open", 5}, {"fully_closed", 0} };
constexpr ZclAttrRow kAcLouverRows[] = { {0x0045, "ac_louver_position", 1, kAcLouver, 6} };
constexpr ZclAttrMap kAcLouverMap{ kAcLouverRows, 1 };
constexpr ZclWriteSpec kAcLouverSpec{ "ac_louver_position", 0x0045, 0x30, 0, kAcLouver, 6 };
}  // namespace

extern const FzConverter kFzAcLouverPosition = zcl_attr_fz("hvacThermostat", &kAcLouverMap);
extern const TzConverter kTzAcLouverPosition = zcl_write_tz("hvacThermostat", 0x0201, &kAcLouverSpec);

// ── eWeLink action (SNZB-01 family) ──────────────────────────────────

namespace {

bool fz_ewelink_action(const DecodedMessage& msg, const FzConverter&,
                        const PreparedDefinition&, RuntimeContext&,
                        FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const char* label = nullptr;
    switch (msg.command_id) {
        case 0x00: label = "double"; break;
        case 0x01: label = "single"; break;
        case 0x02: label = "long";   break;
        default:   return false;
    }
    return emit_action(label, out);
}

}  // namespace

extern const FzConverter kFzEwelinkAction{
    .family            = FrameFamily::Zcl,
    .cluster           = "genOnOff",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_ewelink_action },
    .user_config       = nullptr,
};

// ── IKEA TRADFRI arrow buttons (genScenes custom cmds 0x07/0x08/0x09) ─

namespace {

bool fz_ikea_arrow_click(const DecodedMessage& msg, const FzConverter&,
                           const PreparedDefinition&, RuntimeContext&,
                           FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const std::size_t off = zcl_hdr_len(msg);
    if (msg.raw_data.size() < off + 2) return false;
    const std::uint16_t v = static_cast<std::uint16_t>(msg.raw_data[off]) |
                             (static_cast<std::uint16_t>(msg.raw_data[off + 1]) << 8);
    if (v == 2) return false;   // spurious on toggle hold
    const char* label = (v == 257) ? "arrow_left_click" : "arrow_right_click";
    return emit_action(label, out);
}

bool fz_ikea_arrow_hold(const DecodedMessage& msg, const FzConverter&,
                          const PreparedDefinition&, RuntimeContext&,
                          FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const std::size_t off = zcl_hdr_len(msg);
    if (msg.raw_data.size() < off + 2) return false;
    const std::uint16_t v = static_cast<std::uint16_t>(msg.raw_data[off]) |
                             (static_cast<std::uint16_t>(msg.raw_data[off + 1]) << 8);
    const char* label = (v == 3329) ? "arrow_left_hold" : "arrow_right_hold";
    return emit_action(label, out);
}

bool fz_ikea_arrow_release(const DecodedMessage& msg, const FzConverter&,
                             const PreparedDefinition&, RuntimeContext&,
                             FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    emit_action("arrow_release", out);
    const std::size_t off = zcl_hdr_len(msg);
    if (msg.raw_data.size() >= off + 2) {
        const std::uint16_t ms = static_cast<std::uint16_t>(msg.raw_data[off]) |
                                  (static_cast<std::uint16_t>(msg.raw_data[off + 1]) << 8);
        Value dur{}; dur.type = ValueType::Float; dur.f = static_cast<float>(ms) / 1000.0f;
        out.put("action_duration", dur);
    }
    return true;
}

}  // namespace

extern const FzConverter kFzIkeaArrowClick{
    .family            = FrameFamily::Zcl,
    .cluster           = "genScenes",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x07,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_ikea_arrow_click },
    .user_config       = nullptr,
};

extern const FzConverter kFzIkeaArrowHold{
    .family            = FrameFamily::Zcl,
    .cluster           = "genScenes",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x08,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_ikea_arrow_hold },
    .user_config       = nullptr,
};

extern const FzConverter kFzIkeaArrowRelease{
    .family            = FrameFamily::Zcl,
    .cluster           = "genScenes",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x09,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_ikea_arrow_release },
    .user_config       = nullptr,
};

// ── lightingColorCtrl StepColorTemperature (cmd 0x4C) ───────────────

namespace {

bool fz_cmd_step_color_temp(const DecodedMessage& msg, const FzConverter&,
                              const PreparedDefinition&, RuntimeContext&,
                              FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    // Payload: step_mode u8, step_size u16 LE, transition_time u16 LE,
    // (then min/max mireds we ignore). Some firmware omits the min/max
    // tail — guard accordingly.
    const std::size_t off = zcl_hdr_len(msg);
    if (msg.raw_data.size() < off + 5) return false;
    const std::uint8_t  mode = msg.raw_data[off];
    const std::uint16_t size = static_cast<std::uint16_t>(msg.raw_data[off + 1]) |
                                (static_cast<std::uint16_t>(msg.raw_data[off + 2]) << 8);
    const std::uint16_t tt   = static_cast<std::uint16_t>(msg.raw_data[off + 3]) |
                                (static_cast<std::uint16_t>(msg.raw_data[off + 4]) << 8);

    const char* label = (mode == 0x01) ? "color_temperature_step_up"
                       : (mode == 0x03) ? "color_temperature_step_down"
                                          : nullptr;
    if (!label) return false;

    emit_action(label, out);

    Value sz{}; sz.type = ValueType::Uint; sz.u = size;
    out.put("action_step_size", sz);

    Value tf{}; tf.type = ValueType::Float; tf.f = static_cast<float>(tt) / 10.0f;
    out.put("action_transition_time", tf);
    return true;
}

}  // namespace

extern const FzConverter kFzCommandStepColorTemp{
    .family            = FrameFamily::Zcl,
    .cluster           = "lightingColorCtrl",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x4C,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_cmd_step_color_temp },
    .user_config       = nullptr,
};

// ── Philips Hue dimmer (manuSpecificPhilips 0xFC00 cmd 0x00) ──────────

namespace {

bool fz_hue_dimmer_notification(const DecodedMessage& msg, const FzConverter&,
                                   const PreparedDefinition&, RuntimeContext&,
                                   FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    // Payload after 5-byte manu-specific ZCL header:
    //   [0]      button  u8  (1 on, 2 up, 3 down, 4 off)
    //   [1..3]   unknown u24 (skipped)
    //   [4]      type    u8  (0 press, 1 hold, 2 press_release,
    //                          3 hold_release)
    //   [5]      unknown u8, [6] time u8, [7] unknown u8
    const std::size_t off = zcl_hdr_len(msg);
    if (msg.raw_data.size() < off + 5) return false;
    const std::uint8_t button = msg.raw_data[off];
    const std::uint8_t type   = msg.raw_data[off + 4];
    if (button < 1 || button > 4 || type > 3) return false;

    // 4 buttons × 4 types = 16 stable string literals.
    static constexpr const char* kLabels[4][4] = {
        { "on_press",   "on_hold",   "on_press_release",   "on_hold_release"   },
        { "up_press",   "up_hold",   "up_press_release",   "up_hold_release"   },
        { "down_press", "down_hold", "down_press_release", "down_hold_release" },
        { "off_press",  "off_hold",  "off_press_release",  "off_hold_release"  },
    };
    return emit_action(kLabels[button - 1][type], out);
}

}  // namespace

extern const FzConverter kFzHueDimmerNotification{
    .family            = FrameFamily::Zcl,
    .cluster           = "manuSpecificPhilips",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x00,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_hue_dimmer_notification },
    .user_config       = nullptr,
};

// ── genScenes Recall (cmd 0x05) ──────────────────────────────────────

namespace {

bool fz_cmd_recall(const DecodedMessage& msg, const FzConverter&,
                    const PreparedDefinition&, RuntimeContext&,
                    FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    // Payload: group u16 LE, scene u8.
    const std::size_t off = zcl_hdr_len(msg);
    if (msg.raw_data.size() < off + 3) return false;
    const std::uint8_t scene = msg.raw_data[off + 2];
    // Stable literals for 0..15 (typical scene ID range). Out-of-band
    // scenes fall through without emitting — this is rare in practice.
    static constexpr const char* kLabels[16] = {
        "recall_0",  "recall_1",  "recall_2",  "recall_3",
        "recall_4",  "recall_5",  "recall_6",  "recall_7",
        "recall_8",  "recall_9",  "recall_10", "recall_11",
        "recall_12", "recall_13", "recall_14", "recall_15",
    };
    if (scene >= 16) return false;
    return emit_action(kLabels[scene], out);
}

}  // namespace

extern const FzConverter kFzCommandRecall{
    .family            = FrameFamily::Zcl,
    .cluster           = "genScenes",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x05,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_cmd_recall },
    .user_config       = nullptr,
};

// genScenes commandStore (cmd 0x04). z2m fz.command_store equivalent —
// emits action="store_<scene>" from u16 group + u8 scene_id body.
namespace {

bool fz_cmd_store(const DecodedMessage& msg, const FzConverter&,
                    const PreparedDefinition&, RuntimeContext&,
                    FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const std::size_t off = zcl_hdr_len(msg);
    if (msg.raw_data.size() < off + 3) return false;
    const std::uint8_t scene = msg.raw_data[off + 2];
    static constexpr const char* kLabels[16] = {
        "store_0",  "store_1",  "store_2",  "store_3",
        "store_4",  "store_5",  "store_6",  "store_7",
        "store_8",  "store_9",  "store_10", "store_11",
        "store_12", "store_13", "store_14", "store_15",
    };
    if (scene >= 16) return false;
    return emit_action(kLabels[scene], out);
}

}  // namespace

extern const FzConverter kFzCommandStore{
    .family            = FrameFamily::Zcl,
    .cluster           = "genScenes",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x04,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ClientToServer,
    .fn                = { .zcl_fn = fz_cmd_store },
    .user_config       = nullptr,
};

// ── window covering (closuresWindowCovering 0x0102) ──────────────────

namespace {

bool tz_cover_state(std::string_view key, const Value& input,
                     const TzConverter&, const PreparedDefinition&,
                     RuntimeContext&, std::span<std::uint8_t> out_frame,
                     std::size_t& out_size) {
    if (key != "state") return false;

    std::uint8_t cmd = 0xFF;
    if (input.type == ValueType::StringRef && input.str) {
        // Case-insensitive match — z2m sends uppercase OPEN/CLOSE/STOP.
        auto ieq = [](const char* s, const char* target) {
            while (*s && *target) {
                char a = *s, b = *target;
                if (a >= 'a' && a <= 'z') a -= 32;
                if (b >= 'a' && b <= 'z') b -= 32;
                if (a != b) return false;
                ++s; ++target;
            }
            return *s == 0 && *target == 0;
        };
        if      (ieq(input.str, "OPEN"))  cmd = 0x00;
        else if (ieq(input.str, "CLOSE")) cmd = 0x01;
        else if (ieq(input.str, "STOP"))  cmd = 0x02;
        else return false;
    } else if (input.type == ValueType::Uint) {
        // SPA path: 0=OPEN, 1=CLOSE, 2=STOP — matches the underlying
        // ZCL cluster-specific command IDs.
        if      (input.u == 0) cmd = 0x00;
        else if (input.u == 1) cmd = 0x01;
        else if (input.u == 2) cmd = 0x02;
        else return false;
    } else {
        return false;
    }

    // FC = 0x11 (cluster-specific + disable default response), TSN
    // placeholder, cmd, no payload.
    if (out_frame.size() < 3) return false;
    out_frame[0] = 0x11; out_frame[1] = 0; out_frame[2] = cmd;
    out_size = 3;
    return true;
}

bool tz_cover_lift(std::string_view key, const Value& input,
                    const TzConverter&, const PreparedDefinition&,
                    RuntimeContext&, std::span<std::uint8_t> out_frame,
                    std::size_t& out_size) {
    if (key != "position") return false;
    if (input.type != ValueType::Uint && input.type != ValueType::Int) return false;
    std::int64_t pct = (input.type == ValueType::Uint)
                        ? static_cast<std::int64_t>(input.u)
                        : input.i;
    if (pct < 0 || pct > 100) return false;

    if (out_frame.size() < 4) return false;
    out_frame[0] = 0x11; out_frame[1] = 0; out_frame[2] = 0x05;
    out_frame[3] = static_cast<std::uint8_t>(pct);
    out_size = 4;
    return true;
}

// closuresWindowCovering cmd 0x08 (goToTiltPercentage). z2m
// tz.cover_position_tilt equivalent — accepts `tilt` (Uint/Int 0..100).
bool tz_cover_tilt(std::string_view key, const Value& input,
                    const TzConverter&, const PreparedDefinition&,
                    RuntimeContext&, std::span<std::uint8_t> out_frame,
                    std::size_t& out_size) {
    if (key != "tilt") return false;
    if (input.type != ValueType::Uint && input.type != ValueType::Int) return false;
    std::int64_t pct = (input.type == ValueType::Uint)
                        ? static_cast<std::int64_t>(input.u)
                        : input.i;
    if (pct < 0 || pct > 100) return false;

    if (out_frame.size() < 4) return false;
    out_frame[0] = 0x11; out_frame[1] = 0; out_frame[2] = 0x08;
    out_frame[3] = static_cast<std::uint8_t>(pct);
    out_size = 4;
    return true;
}

}  // namespace

extern const TzConverter kTzCoverState{
    .key         = "state",
    .cluster     = "closuresWindowCovering",
    .cluster_id  = 0x0102,
    .command_id  = 0x00,        // runtime-selected (open/close/stop)
    .fn          = tz_cover_state,
    .user_config = nullptr,
};

extern const TzConverter kTzCoverPositionLift{
    .key         = "position",
    .cluster     = "closuresWindowCovering",
    .cluster_id  = 0x0102,
    .command_id  = 0x05,        // goToLiftPercentage
    .fn          = tz_cover_lift,
    .user_config = nullptr,
};

extern const TzConverter kTzCoverPositionTilt{
    .key         = "tilt",
    .cluster     = "closuresWindowCovering",
    .cluster_id  = 0x0102,
    .command_id  = 0x08,        // goToTiltPercentage
    .fn          = tz_cover_tilt,
    .user_config = nullptr,
};

// ── Outbound encoders ───────────────────────────────────────────────

namespace {

// ZCL frame-control byte for a cluster-specific c→s command with the
// default-response bit suppressed. Matches z2m's convention.
constexpr std::uint8_t kCmdFc = 0x11;

bool write_header(std::span<std::uint8_t> out, std::uint8_t cmd_id,
                   std::size_t payload_len, std::size_t& out_size) {
    const std::size_t total = 3 + payload_len;
    if (out.size() < total) return false;
    out[0] = kCmdFc;
    out[1] = 0x00;         // TSN — platform adapter patches.
    out[2] = cmd_id;
    out_size = total;
    return true;
}

}  // namespace

// ── on/off fade (z2m tz.light_onoff_brightness with `transition`) ────
// A light turned off with a transition goes through genLevelCtrl
// (moveToLevelWithOnOff 0), so it must come back through it to the brightness
// it had: the level and a "turned off with a transition" flag live in the
// device's runtime scratch (bytes 20..23, below the ColorMem at 24; nothing
// else writes there). One slot per device, so a multi-endpoint light would
// share it; those keep plain genOnOff (see light_fade_def). Without a store
// the memory is simply absent.
namespace {
struct LevelMem {
    std::uint8_t level{0};   // brightness when the light was last faded off, 0 = none
    std::uint8_t flags{0};   // kLevelFaded
    std::uint8_t tag{0};     // kLevelTag once written
};
constexpr std::size_t  kLevelMemOff = 20;
constexpr std::uint8_t kLevelTag = 0xB1;
constexpr std::uint8_t kLevelFaded = 1;
static_assert(kLevelMemOff + sizeof(LevelMem) <= kColorMemOff, "fits scratch[20..23]");

bool level_mem_load(RuntimeContext& ctx, LevelMem& m) {
    DeviceRuntimeState* st = ctx.device_state();
    if (!st) return false;
    std::memcpy(&m, st->scratch.data() + kLevelMemOff, sizeof(m));
    if (m.tag != kLevelTag) { m = LevelMem{}; m.tag = kLevelTag; }
    return true;
}
void level_mem_store(RuntimeContext& ctx, const LevelMem& m) {
    if (DeviceRuntimeState* st = ctx.device_state())
        std::memcpy(st->scratch.data() + kLevelMemOff, &m, sizeof(m));
}

// The light is no longer where a fade left it (brightness written, or turned
// off plainly while on, as z2m clears turnedOffWithTransition): drop the
// remembered level and the fact, so the next ON does not jump back to it.
void level_mem_forget(RuntimeContext& ctx) {
    LevelMem m{};
    if (level_mem_load(ctx, m) && (m.level || m.flags)) {
        m.level = 0;
        m.flags = 0;
        level_mem_store(ctx, m);
    }
}

// The shadow's on/off state, from the host's text ("1"/"0" from the hub's
// shadow, or "ON"/"OFF"): 1 on, 0 off, -1 unknown (no hook, nothing kept).
int shadow_on(const RuntimeContext& ctx) {
    static const char* const kLabels[] = {"1", "ON", "0", "OFF"};
    const int i = ctx.state_index("state", kLabels, 4);
    return i < 0 ? -1 : (i < 2 ? 1 : 0);
}
// The shadow's brightness clamped to 1..254; 0 when unknown or zero.
int shadow_brightness(const RuntimeContext& ctx) {
    char b[48];
    if (!ctx.state_text || !ctx.state_text(ctx.device_index, "brightness", b, sizeof b)) return 0;
    b[sizeof b - 1] = '\0';
    char* end = nullptr;
    const long v = std::strtol(b, &end, 10);
    if (end == b || *end != '\0' || v < 1) return 0;
    return v > 254 ? 254 : static_cast<int>(v);
}
// Only a single-endpoint def that writes `brightness` on genLevelCtrl fades: it
// is the light's own level the fade moves, and the memory is per device.
bool light_fade_def(const PreparedDefinition& def) {
    if (def.endpoint_map_count != 0) return false;
    for (std::uint8_t i = 0; def.to_zigbee && i < def.to_zigbee_count; i++) {
        const TzConverter* c = def.to_zigbee[i];
        if (c && c->key && c->cluster_id == 0x0008 && std::strcmp(c->key, "brightness") == 0) return true;
    }
    return false;
}
}  // namespace

bool tz_on_off(std::string_view key, const Value& input,
                const TzConverter& self,
                const PreparedDefinition& def, RuntimeContext& ctx,
                std::span<std::uint8_t> out_frame, std::size_t& out_size) {
    out_size = 0;
    if (key != "state") return false;

    // Accept Bool, Uint (0/1/2), Int (same), and StringRef ("ON"/"OFF"/
    // "TOGGLE"). The UI's `device.attr.set` path ultimately arrives as
    // Uint (`attr.val` is int32_t cast to uint64), so narrowing to Bool
    // only was silently rejecting every toggle from the SPA.
    std::uint8_t cmd;
    if (input.type == ValueType::Bool) {
        cmd = input.b ? 0x01 : 0x00;
    } else if (input.type == ValueType::Uint) {
        cmd = (input.u == 2) ? 0x02 : (input.u ? 0x01 : 0x00);
    } else if (input.type == ValueType::Int) {
        cmd = (input.i == 2) ? 0x02 : (input.i != 0 ? 0x01 : 0x00);
    } else if (input.type == ValueType::StringRef && input.str) {
        const char* s = input.str;
        if      (std::strcmp(s, "ON")     == 0) cmd = 0x01;
        else if (std::strcmp(s, "OFF")    == 0) cmd = 0x00;
        else if (std::strcmp(s, "TOGGLE") == 0) cmd = 0x02;
        else return false;
    } else {
        return false;
    }

    // With a `transition` (or after one turned the light off) on a light that
    // takes brightness through genLevelCtrl, on/off is a fade there:
    //   OFF + transition: moveToLevelWithOnOff 0, remembering the brightness
    //     (kept as it was when the light is off or unknown) and the fact;
    //   ON + transition, or ON after such an OFF: moveToLevelWithOnOff to the
    //     remembered level, else the shadow's, else 254 (z2m reads onLevel
    //     first; the previous brightness is its fallback), clearing the fact
    //     and the remembered level.
    // A plain OFF while the shadow says ON, and a brightness write (tz_brightness),
    // forget both: the light is no longer where the fade left it.
    // TOGGLE takes its target from the shadow; unknown stays a plain toggle,
    // and so does any case above that does not apply.
    if (self.cluster_id == 0x0006 && light_fade_def(def)) {
        const int  cur    = shadow_on(ctx);
        const int  target = cmd != 0x02 ? cmd : (cur < 0 ? -1 : !cur);   // -1: toggle of an unknown state
        const bool timed  = transition_specified(ctx);
        LevelMem   mem{};
        const bool have   = level_mem_load(ctx, mem);
        int level = -1;                                 // -1: no fade
        if (target == 0 && timed) {
            if (cur == 1) {
                const int b = shadow_brightness(ctx);
                if (b) mem.level = static_cast<std::uint8_t>(b);
            }
            mem.flags = static_cast<std::uint8_t>(mem.flags | kLevelFaded);
            level = 0;
        } else if (target == 1 && (timed || (mem.flags & kLevelFaded))) {
            level = mem.level ? mem.level : shadow_brightness(ctx);
            if (!level) level = 254;
            mem.flags = static_cast<std::uint8_t>(mem.flags & ~kLevelFaded);
            mem.level = 0;      // used up: the next ON falls back to the shadow, then 254
        }
        if (level >= 0) {
            // moveToLevelWithOnOff (0x04): level u8, transition u16 LE.
            if (!write_header(out_frame, 0x04, /*payload_len=*/3, out_size)) return false;
            const std::uint16_t t = transition_time(ctx);
            out_frame[3] = static_cast<std::uint8_t>(level);
            out_frame[4] = static_cast<std::uint8_t>(t & 0xFF);
            out_frame[5] = static_cast<std::uint8_t>(t >> 8);
            ctx.tz_cluster_override = 0x0008;
            if (have) level_mem_store(ctx, mem);
            return true;
        }
        if (target == 0 && cur == 1) {      // plain OFF (or toggle off) of a light that is on
            if (!write_header(out_frame, cmd, /*payload_len=*/0, out_size)) return false;
            level_mem_forget(ctx);
            return true;
        }
    }
    return write_header(out_frame, cmd, /*payload_len=*/0, out_size);
}

extern const TzConverter kTzOnOff{
    .key          = "state",
    .cluster      = "genOnOff",
    .cluster_id   = 0x0006,
    .command_id   = 0x00,    // encoded per-request (on/off/toggle)
    .fn           = tz_on_off,
    .user_config  = nullptr,
};

bool tz_brightness(std::string_view key, const Value& input,
                    const TzConverter& self,
                    const PreparedDefinition&, RuntimeContext& ctx,
                    std::span<std::uint8_t> out_frame, std::size_t& out_size) {
    out_size = 0;
    if (key != "brightness") return false;
    // A decimal rounds to the nearest level, as the other raw level writers
    // do; NaN and negatives fail the bounds, which also keep the cast defined.
    std::uint64_t level;
    if (input.type == ValueType::Uint) {
        level = input.u;
    } else if (input.type == ValueType::Float) {
        if (!(input.f >= 0.0f && input.f < 255.5f)) return false;
        level = static_cast<std::uint64_t>(input.f + 0.5f);
    } else {
        return false;
    }
    // z2m tz.light_onoff_brightness: 255 goes out as 254 ("backwards
    // compatibility"), anything else above 254 is refused.
    if (level == 255) level = 254;
    if (level > 254) return false;

    // moveToLevelWithOnOff (0x04) or moveToLevel (0x00), per the converter —
    // payload: level u8, transtime u16 LE.
    if (!write_header(out_frame, static_cast<std::uint8_t>(self.command_id),
                      /*payload_len=*/3, out_size)) {
        return false;
    }
    const std::uint16_t t = transition_time(ctx);    // 0 when none was given
    out_frame[3] = static_cast<std::uint8_t>(level);
    out_frame[4] = static_cast<std::uint8_t>(t & 0xFF);
    out_frame[5] = static_cast<std::uint8_t>(t >> 8);
    if (level != 0) level_mem_forget(ctx);      // a new level: the fade memory is stale
    return true;
}

extern const TzConverter kTzBrightness{
    .key          = "brightness",
    .cluster      = "genLevelCtrl",
    .cluster_id   = 0x0008,
    .command_id   = 0x04,
    .fn           = tz_brightness,
    .user_config  = nullptr,
};

extern const TzConverter kTzBrightnessMoveToLevel{
    .key          = "brightness",
    .cluster      = "genLevelCtrl",
    .cluster_id   = 0x0008,
    .command_id   = 0x00,
    .fn           = tz_brightness,
    .user_config  = nullptr,
};

// z2m `tz.effect`: the identify effects go out as genIdentify triggerEffect
// [effect id, variant 0]; colorloop / stop_colorloop are `hue_move` on
// lightingColorCtrl (below). Each converter abstains on the other's labels.
namespace {
struct EffectId { const char* label; std::uint8_t id; };
constexpr EffectId kIdentifyEffects[] = {
    {"blink", 0x00}, {"breathe", 0x01}, {"okay", 0x02},
    {"channel_change", 0x0B}, {"finish_effect", 0xFE}, {"stop_effect", 0xFF},
};

bool tz_effect(std::string_view key, const Value& input, const TzConverter&,
               const PreparedDefinition&, RuntimeContext&,
               std::span<std::uint8_t> out_frame, std::size_t& out_size) {
    out_size = 0;
    if (key != "effect" || input.type != ValueType::StringRef || !input.str) return false;
    for (const auto& e : kIdentifyEffects) {
        if (std::strcmp(input.str, e.label) != 0) continue;
        if (!write_header(out_frame, 0x40, /*payload_len=*/2, out_size)) return false;
        out_frame[3] = e.id;
        out_frame[4] = 0x00;     // effect variant
        return true;
    }
    return false;
}
}  // namespace

extern const TzConverter kTzEffect{
    .key          = "effect",
    .cluster      = "genIdentify",
    .cluster_id   = 0x0003,
    .command_id   = 0x40,     // triggerEffect
    .fn           = tz_effect,
    .user_config  = nullptr,
};

// colorloop = moveHue up at 255 / 15 s = 17 (z2m's default transition),
// stop_colorloop = moveHue stop, rate 1. Payload: mode, rate, optionsMask,
// optionsOverride.
namespace {
bool tz_effect_color_loop(std::string_view key, const Value& input, const TzConverter&,
                          const PreparedDefinition&, RuntimeContext&,
                          std::span<std::uint8_t> out_frame, std::size_t& out_size) {
    out_size = 0;
    if (key != "effect" || input.type != ValueType::StringRef || !input.str) return false;
    const bool start = std::strcmp(input.str, "colorloop") == 0;
    if (!start && std::strcmp(input.str, "stop_colorloop") != 0) return false;
    if (!write_header(out_frame, 0x01, /*payload_len=*/4, out_size)) return false;
    out_frame[3] = start ? 0x01 : 0x00;     // move mode: up / stop
    out_frame[4] = start ? 17 : 1;          // rate
    out_frame[5] = 0x00;
    out_frame[6] = 0x00;
    return true;
}
}  // namespace

extern const TzConverter kTzEffectColorLoop{
    .key          = "effect",
    .cluster      = "lightingColorCtrl",
    .cluster_id   = 0x0300,
    .command_id   = 0x01,     // moveHue
    .fn           = tz_effect_color_loop,
    .user_config  = nullptr,
};

bool tz_cover_via_brightness(std::string_view key, const Value& input,
                              const TzConverter&,
                              const PreparedDefinition&, RuntimeContext&,
                              std::span<std::uint8_t> out_frame,
                              std::size_t& out_size) {
    out_size = 0;
    if (key != "position") return false;
    if (input.type != ValueType::Uint || input.u > 100) return false;

    // z2m `tz.cover_via_brightness`: position (0-100 %) → level (0-255),
    // moveToLevelWithOnOff (cmd 0x04) — payload: level u8, transtime u16 LE.
    const std::uint32_t level = (static_cast<std::uint32_t>(input.u) * 255u + 50u) / 100u;
    if (!write_header(out_frame, 0x04, /*payload_len=*/3, out_size)) {
        return false;
    }
    out_frame[3] = static_cast<std::uint8_t>(level);
    out_frame[4] = 0x00;     // transition time LSB
    out_frame[5] = 0x00;     // transition time MSB
    return true;
}

extern const TzConverter kTzCoverViaBrightness{
    .key          = "position",
    .cluster      = "genLevelCtrl",
    .cluster_id   = 0x0008,
    .command_id   = 0x04,
    .fn           = tz_cover_via_brightness,
    .user_config  = nullptr,
};

namespace {

// The light's own colour-temperature range, when its definition declares one
// on the u16 mired scale; a bound outside 0..65535 counts as undeclared.
bool color_temp_range(const PreparedDefinition& def, std::int32_t& lo, std::int32_t& hi) {
    if (!def.exposes) return false;
    for (std::uint8_t i = 0; i < def.exposes_count; i++) {
        const auto& e = def.exposes[i];
        if (e.name && std::strcmp(e.name, "color_temp") == 0 && e.value_max > e.value_min &&
            e.value_min >= 0 && e.value_max <= 0xFFFF) {
            lo = e.value_min; hi = e.value_max;
            return true;
        }
    }
    return false;
}

}  // namespace

std::int32_t color_temp_to_send(const PreparedDefinition& def, const Value& input) {
    std::int64_t mireds = 0;
    if (input.type == ValueType::Uint) {
        if (input.u > 0xFFFF) return -1;
        mireds = static_cast<std::int64_t>(input.u);
    } else if (input.type == ValueType::Float) {
        if (!(input.f >= 0.0f && input.f < 65535.5f)) return -1;
        mireds = static_cast<std::int64_t>(input.f + 0.5f);
    } else {
        return -1;
    }
    // z2m clampColorTemp: the light's own range wins, when it has one.
    std::int32_t lo = 0, hi = 0;
    if (color_temp_range(def, lo, hi)) {
        if (mireds < lo) mireds = lo;
        if (mireds > hi) mireds = hi;
    }
    return static_cast<std::int32_t>(mireds);
}

// Uint or Float mireds; clamped to the definition's color_temp range when declared.
bool tz_color_temp(std::string_view key, const Value& input,
                    const TzConverter&,
                    const PreparedDefinition& def, RuntimeContext& ctx,
                    std::span<std::uint8_t> out_frame, std::size_t& out_size) {
    out_size = 0;
    if (key != "color_temp") return false;
    const std::int32_t sent = color_temp_to_send(def, input);
    if (sent < 0) return false;

    // moveToColorTemp (0x0A) — payload: colortemp u16 LE, transtime u16 LE.
    if (!write_header(out_frame, 0x0A, /*payload_len=*/4, out_size)) {
        return false;
    }
    const std::uint16_t mireds = static_cast<std::uint16_t>(sent);
    const std::uint16_t t = transition_time(ctx);
    out_frame[3] = static_cast<std::uint8_t>(mireds & 0xFF);
    out_frame[4] = static_cast<std::uint8_t>((mireds >> 8) & 0xFF);
    out_frame[5] = static_cast<std::uint8_t>(t & 0xFF);
    out_frame[6] = static_cast<std::uint8_t>(t >> 8);
    // z2m tz.light_colortemp returns color_mode "color_temp" as state; here
    // the light's next colour report carries it (fz_color).
    ColorMem mem{};
    if (color_mem_load(ctx, mem)) { set_mode(mem, kModeColorTemp); color_mem_store(ctx, mem); }
    return true;
}

extern const TzConverter kTzColorTemp{
    .key          = "color_temp",
    .cluster      = "lightingColorCtrl",
    .cluster_id   = 0x0300,
    .command_id   = 0x0A,
    .fn           = tz_color_temp,
    .user_config  = nullptr,
};

// ── tz_color (lightingColorCtrl 0x0300, multi-key) ───────────────────
//
// Single wildcard TzConverter that claims `color_x` / `color_y` /
// `hue` / `saturation`. Each key encodes a different ZCL command on
// the same cluster. See header docs for input shape contract.
namespace {

bool has_expose(const PreparedDefinition& def, const char* name) {
    if (!def.exposes) return false;
    for (std::uint8_t i = 0; i < def.exposes_count; i++)
        if (def.exposes[i].name && std::strcmp(def.exposes[i].name, name) == 0) return true;
    return false;
}

// Convert a Value-shaped color axis to a u16 ZCL CIE x/y. Accepts
// Float in [0,1] (z2m's normalised shape) or Uint already in [0,
// 65535]. Returns false on type mismatch / out-of-range.
bool color_axis_to_u16(const Value& v, std::uint16_t& out) {
    if (v.type == ValueType::Float) {
        if (v.f < 0.0f || v.f > 1.0f) return false;
        out = static_cast<std::uint16_t>(v.f * 65535.0f + 0.5f);
        return true;
    }
    if (v.type == ValueType::Uint) {
        if (v.u > 0xFFFF) return false;
        out = static_cast<std::uint16_t>(v.u);
        return true;
    }
    return false;
}

bool color_u8_arg(const Value& v, std::uint8_t& out) {
    // Accept Uint in [0, 254]. Float is also tolerated since the SPA
    // sometimes ships hue/saturation as fractions; clamp + scale.
    if (v.type == ValueType::Uint) {
        if (v.u > 254) return false;
        out = static_cast<std::uint8_t>(v.u);
        return true;
    }
    if (v.type == ValueType::Float) {
        if (v.f < 0.0f || v.f > 254.0f) return false;
        out = static_cast<std::uint8_t>(v.f + 0.5f);
        return true;
    }
    return false;
}

}  // namespace

// Claims `color_x` / `color_y` (the other axis from memory, centre when
// unknown), `color_xy` "x,y" in [0,1], `color_hs` "h,s" (0-360, 0-100),
// `color_hex` "#rrggbb" (moveToColor, or moveToHueAndSaturation on a
// hue/saturation-only light; malformed and black are refused) and the single
// `hue` / `saturation`. Every write also updates the memory, so two axis
// writes in a row land where the caller meant, and records the command's
// colour mode (moveToColor xy, the hue/saturation moves hs), which z2m's
// tz.light_color returns as state.
bool tz_color(std::string_view key, const Value& input,
               const TzConverter& self,
               const PreparedDefinition& def, RuntimeContext& ctx,
               std::span<std::uint8_t> out_frame, std::size_t& out_size) {
    out_size = 0;
    // kTzColorEnhancedHue (user_config set) sends hue/saturation writes as
    // enhancedMoveToHueAndSaturation; every key keeps its other command.
    const bool enhanced = self.user_config != nullptr;
    const std::uint16_t t = transition_time(ctx);    // 0 when none was given
    const std::uint8_t  tl = static_cast<std::uint8_t>(t & 0xFF);
    const std::uint8_t  th = static_cast<std::uint8_t>(t >> 8);
    ColorMem mem{};
    const bool have_mem = color_mem_load(ctx, mem);
    auto remember = [&]() { if (have_mem) color_mem_store(ctx, mem); };
    auto move_to_color = [&](std::uint16_t x, std::uint16_t y) {
        // moveToColor (0x07): x u16 LE, y u16 LE, transition u16 LE.
        if (!write_header(out_frame, 0x07, /*payload_len=*/6, out_size)) return false;
        out_frame[3] = static_cast<std::uint8_t>(x & 0xFF);
        out_frame[4] = static_cast<std::uint8_t>((x >> 8) & 0xFF);
        out_frame[5] = static_cast<std::uint8_t>(y & 0xFF);
        out_frame[6] = static_cast<std::uint8_t>((y >> 8) & 0xFF);
        out_frame[7] = tl;
        out_frame[8] = th;
        mem.x = x; mem.y = y; mem.have |= kHaveX | kHaveY;
        set_mode(mem, kModeXy);
        remember();
        return true;
    };
    auto move_to_hs = [&](float h, float sat) {
        const std::uint8_t hue8 = static_cast<std::uint8_t>(h * 254.0f / 360.0f + 0.5f);
        const std::uint8_t sat8 = static_cast<std::uint8_t>(sat * 254.0f / 100.0f + 0.5f);
        if (enhanced) {
            // enhancedMoveToHueAndSaturation (0x43): enhancedHue u16 LE
            // (round(h * 65535 / 360), as z2m's mapNumberRange), saturation u8,
            // transition u16 LE.
            if (!write_header(out_frame, 0x43, /*payload_len=*/5, out_size)) return false;
            const std::uint16_t eh = static_cast<std::uint16_t>(h * 65535.0f / 360.0f + 0.5f);
            out_frame[3] = static_cast<std::uint8_t>(eh & 0xFF);
            out_frame[4] = static_cast<std::uint8_t>(eh >> 8);
            out_frame[5] = sat8;
            out_frame[6] = tl;
            out_frame[7] = th;
        } else {
            // moveToHueAndSaturation (0x06): hue u8, saturation u8, transition u16 LE.
            if (!write_header(out_frame, 0x06, /*payload_len=*/4, out_size)) return false;
            out_frame[3] = hue8;
            out_frame[4] = sat8;
            out_frame[5] = tl;
            out_frame[6] = th;
        }
        mem.hue = hue8; mem.sat = sat8; mem.have |= kHaveHue | kHaveSat;
        set_mode(mem, kModeHs);
        remember();
        return true;
    };
    if (key == "color_x" || key == "color_y") {
        std::uint16_t axis = 0;
        if (!color_axis_to_u16(input, axis)) return false;
        const std::uint16_t kCentre = 0x8000;
        const std::uint16_t x = (key == "color_x") ? axis : ((mem.have & kHaveX) ? mem.x : kCentre);
        const std::uint16_t y = (key == "color_y") ? axis : ((mem.have & kHaveY) ? mem.y : kCentre);
        return move_to_color(x, y);
    }
    if (key == "color_xy") {
        float fx = 0, fy = 0;
        if (input.type != ValueType::StringRef || !parse_pair(input.str, fx, fy)) return false;
        if (fx < 0.0f || fx > 1.0f || fy < 0.0f || fy > 1.0f) return false;
        return move_to_color(static_cast<std::uint16_t>(fx * 65535.0f + 0.5f),
                             static_cast<std::uint16_t>(fy * 65535.0f + 0.5f));
    }
    if (key == "color_hs") {
        float h = 0, sat = 0;
        if (input.type != ValueType::StringRef || !parse_pair(input.str, h, sat)) return false;
        if (h < 0.0f || h > 360.0f || sat < 0.0f || sat > 100.0f) return false;
        return move_to_hs(h, sat);
    }
    if (key == "color_hex") {
        zhc::color::Rgb rgb{};
        if (input.type != ValueType::StringRef || !zhc::color::parse_hex(input.str, rgb)) return false;
        if (rgb.r == 0 && rgb.g == 0 && rgb.b == 0) return false;   // black has no colour
        if (color_hex_support(def).mode == kColorModes[0]) {        // an HS-only light
            float h = 0, sat = 0;
            zhc::color::rgb_to_hs(rgb, h, sat);
            return move_to_hs(h, sat * 100.0f);
        }
        float x = 0, y = 0;
        if (!zhc::color::rgb_to_xy(rgb, x, y)) return false;
        return move_to_color(static_cast<std::uint16_t>(x * 65535.0f + 0.5f),
                             static_cast<std::uint16_t>(y * 65535.0f + 0.5f));
    }
    if (key == "hue") {
        std::uint8_t hue = 0;
        if (!color_u8_arg(input, hue)) return false;
        // moveToHue (0x00): hue u8, direction u8 (0=shortest), transition u16 LE.
        if (!write_header(out_frame, 0x00, /*payload_len=*/4, out_size)) return false;
        out_frame[3] = hue;
        out_frame[4] = 0x00;
        out_frame[5] = tl;
        out_frame[6] = th;
        mem.hue = hue; mem.have |= kHaveHue;
        set_mode(mem, kModeHs);
        remember();
        return true;
    }
    if (key == "saturation") {
        std::uint8_t sat = 0;
        if (!color_u8_arg(input, sat)) return false;
        // moveToSaturation (0x03): saturation u8, transition u16 LE.
        if (!write_header(out_frame, 0x03, /*payload_len=*/3, out_size)) return false;
        out_frame[3] = sat;
        out_frame[4] = tl;
        out_frame[5] = th;
        mem.sat = sat; mem.have |= kHaveSat;
        set_mode(mem, kModeHs);
        remember();
        return true;
    }
    return false;
}

extern const TzConverter kTzColor{
    .key          = nullptr,
    .cluster      = "lightingColorCtrl",
    .cluster_id   = 0x0300,
    .command_id   = 0x07,
    .fn           = tz_color,
    .user_config  = nullptr,
};

// kTzColor with hue/saturation writes as enhancedMoveToHueAndSaturation (0x43):
// the same encoder, switched by a non-null user_config.
namespace { constexpr bool kEnhancedHueFlag = true; }
extern const TzConverter kTzColorEnhancedHue{
    .key          = nullptr,
    .cluster      = "lightingColorCtrl",
    .cluster_id   = 0x0300,
    .command_id   = 0x07,
    .fn           = tz_color,
    .user_config  = &kEnhancedHueFlag,
};

// ── Light move / step converters, color_temp_startup ─────────────────
//
// z2m toZigbee.ts (v26.139.0): light_brightness_step 940, light_brightness_move
// 986, light_colortemp_step 1013, light_colortemp_move 1049,
// light_hue_saturation_step 1187, light_hue_saturation_move 1217,
// light_colortemp_startup 1429. Payload layouts: herdsman cluster.ts (genLevelCtrl
// 728-825, lightingColorCtrl 3898-4199).
//
// Each move / step claims several keys (wildcard `key`, the encoder abstains on
// the others) and sends optionsMask = optionsOverride = 0, as z2m's
// `optionalParams`. A bad value (NaN, infinity, out of range, a wrong type, a
// numeral text) makes the encoder return false. z2m's read-backs go through
// ctx.read_back: the adapter sends them delay_ms after the command.
namespace {

constexpr std::uint16_t kClsOnOff = 0x0006, kClsLevel = 0x0008, kClsColor = 0x0300;
constexpr std::uint16_t kAttrOnOffOnOff = 0x0000, kAttrCurrentLevel = 0x0000;
constexpr std::uint16_t kAttrCurrentHue = 0x0000, kAttrCurrentSat = 0x0001;
constexpr std::uint16_t kAttrColorTemp = 0x0007, kAttrColorMode = 0x0008;

// A whole-number argument: Uint, Int, or a Float rounded to the nearest. NaN,
// infinity, every other type and anything past 2^53 (far beyond every field
// here) are refused, which keeps the casts defined.
bool ms_whole(const Value& v, std::int64_t& out) {
    constexpr std::int64_t kLim = std::int64_t{1} << 53;
    switch (v.type) {
        case ValueType::Uint:
            if (v.u > static_cast<std::uint64_t>(kLim)) return false;
            out = static_cast<std::int64_t>(v.u);
            return true;
        case ValueType::Int:
            if (v.i > kLim || v.i < -kLim) return false;
            out = v.i;
            return true;
        case ValueType::Float:
            if (!(v.f > -9.0e15f && v.f < 9.0e15f)) return false;   // NaN fails both
            out = std::llround(static_cast<double>(v.f));
            return true;
        default:
            return false;
    }
}

// The input is the text `word`; `nocase` = ASCII case-insensitive (z2m
// lower-cases color_temp_move's words, but compares "stop" elsewhere as is).
bool ms_word(const Value& v, const char* word, bool nocase) {
    if (v.type != ValueType::StringRef || !v.str) return false;
    const char* a = v.str;
    for (; *a && *word; ++a, ++word) {
        char c = *a;
        if (nocase && c >= 'A' && c <= 'Z') c = static_cast<char>(c + ('a' - 'A'));
        if (c != *word) return false;
    }
    return *a == '\0' && *word == '\0';
}

std::int64_t ms_abs(std::int64_t v) { return v < 0 ? -v : v; }

// Ask for a read of `attr` on `cluster` (at most two per command).
void ms_read(RuntimeContext& ctx, std::uint16_t cluster, std::uint16_t attr) {
    TzReadBack& rb = ctx.read_back;
    if (rb.count >= 2) return;
    rb.cluster[rb.count] = cluster;
    rb.attr[rb.count]    = attr;
    ++rb.count;
}
void ms_read_after(RuntimeContext& ctx, std::uint32_t ms) {
    ctx.read_back.delay_ms = static_cast<std::uint16_t>(ms > 0xFFFF ? 0xFFFF : ms);
}
void ms_put16(std::span<std::uint8_t> out, std::size_t at, std::uint32_t v) {
    out[at]     = static_cast<std::uint8_t>(v & 0xFF);
    out[at + 1] = static_cast<std::uint8_t>((v >> 8) & 0xFF);
}

// genLevelCtrl move 0x01 / moveWithOnOff 0x05: movemode u8 (0 up, 1 down), rate u8,
// options 00 00 (toZigbee.ts:1004-1009). "stop" or 0: stop 0x03 (options only),
// then z2m cannot know where the light ended and reads genOnOff onOff and
// genLevelCtrl currentLevel after 500 ms (toZigbee.ts:992-999).
bool tz_brightness_move(std::string_view key, const Value& input, const TzConverter&,
                        const PreparedDefinition&, RuntimeContext& ctx,
                        std::span<std::uint8_t> out_frame, std::size_t& out_size) {
    out_size = 0;
    const bool onoff = key == "brightness_move_onoff";
    if (!onoff && key != "brightness_move") return false;
    std::int64_t v = 0;
    bool stop = ms_word(input, "stop", false);
    if (!stop) {
        if (!ms_whole(input, v) || ms_abs(v) > 255) return false;
        stop = v == 0;
    }
    if (stop) {
        if (!write_header(out_frame, 0x03, /*payload_len=*/2, out_size)) return false;
        out_frame[3] = 0x00;
        out_frame[4] = 0x00;
        ms_read(ctx, kClsOnOff, kAttrOnOffOnOff);
        ms_read(ctx, kClsLevel, kAttrCurrentLevel);
        ms_read_after(ctx, 500);
        return true;
    }
    if (!write_header(out_frame, onoff ? 0x05 : 0x01, /*payload_len=*/4, out_size)) return false;
    out_frame[3] = v > 0 ? 0x00 : 0x01;
    out_frame[4] = static_cast<std::uint8_t>(ms_abs(v));
    out_frame[5] = 0x00;
    out_frame[6] = 0x00;
    return true;
}

// genLevelCtrl step 0x02 / stepWithOnOff 0x06: stepmode u8 (0 up, 1 down; a step
// of 0 is "down", toZigbee.ts:952), stepsize u8, transtime u16 (the command's
// `transition`), options 00 00. A step of 0 moves nothing: z2m reads currentLevel
// back (toZigbee.ts:964-968), at once.
bool tz_brightness_step(std::string_view key, const Value& input, const TzConverter&,
                        const PreparedDefinition&, RuntimeContext& ctx,
                        std::span<std::uint8_t> out_frame, std::size_t& out_size) {
    out_size = 0;
    const bool onoff = key == "brightness_step_onoff";
    if (!onoff && key != "brightness_step") return false;
    std::int64_t v = 0;
    if (!ms_whole(input, v) || ms_abs(v) > 255) return false;
    if (!write_header(out_frame, onoff ? 0x06 : 0x02, /*payload_len=*/6, out_size)) return false;
    out_frame[3] = v > 0 ? 0x00 : 0x01;
    out_frame[4] = static_cast<std::uint8_t>(ms_abs(v));
    ms_put16(out_frame, 5, transition_time(ctx));
    out_frame[7] = 0x00;
    out_frame[8] = 0x00;
    if (v == 0) ms_read(ctx, kClsLevel, kAttrCurrentLevel);
    return true;
}

// lightingColorCtrl moveColorTemp 0x4B: movemode u8 (1 up, 3 down, 0 stop), rate u16,
// minimum u16, maximum u16, options 00 00.
//   A number: 0 stops (rate 1), else rate |v|, limits 0..600 (toZigbee.ts:1056-1057,
//   1083-1094). The words stop / release / 0 (rate 1, mode 0), up / 1 and down
//   (rate 55, modes 1 / 3; z2m takes the message's own `rate` when it has one, an
//   encoder sees one key), all lower-cased first, with the legacy limits 153..370
//   (toZigbee.ts:1066-1081). z2m's object form {rate, minimum, maximum} is not ported.
//   A stop reads colorTemperature and colorMode after 100 ms (toZigbee.ts:1143-1150).
bool tz_color_temp_move(std::string_view key, const Value& input, const TzConverter&,
                        const PreparedDefinition&, RuntimeContext& ctx,
                        std::span<std::uint8_t> out_frame, std::size_t& out_size) {
    out_size = 0;
    if (key != "color_temp_move" && key != "colortemp_move") return false;
    std::uint8_t mode = 0;
    std::uint32_t rate = 1, mn = 0, mx = 600;
    if (input.type == ValueType::StringRef) {
        if (ms_word(input, "stop", true) || ms_word(input, "release", true) || ms_word(input, "0", true)) {
            mode = 0; rate = 1;
        } else if (ms_word(input, "up", true) || ms_word(input, "1", true)) {
            mode = 1; rate = 55;
        } else if (ms_word(input, "down", true)) {
            mode = 3; rate = 55;
        } else {
            return false;
        }
        mn = 153; mx = 370;
    } else {
        std::int64_t v = 0;
        if (!ms_whole(input, v) || ms_abs(v) > 0xFFFF) return false;
        if (v != 0) { mode = v > 0 ? 1 : 3; rate = static_cast<std::uint32_t>(ms_abs(v)); }
    }
    if (!write_header(out_frame, 0x4B, /*payload_len=*/9, out_size)) return false;
    out_frame[3] = mode;
    ms_put16(out_frame, 4, rate);
    ms_put16(out_frame, 6, mn);
    ms_put16(out_frame, 8, mx);
    out_frame[10] = 0x00;
    out_frame[11] = 0x00;
    if (mode == 0) {
        ms_read(ctx, kClsColor, kAttrColorTemp);
        ms_read(ctx, kClsColor, kAttrColorMode);
        ms_read_after(ctx, 100);
    }
    return true;
}

// lightingColorCtrl stepColorTemp 0x4C: stepmode u8 (1 up, 3 down), stepsize u16,
// transtime u16 (the command's `transition`), minimum u16 = 0, maximum u16 = 600,
// options 00 00 (toZigbee.ts:1023-1036). z2m cannot know the result (limits, colour
// mode) and reads colorTemperature after 100 ms + the transition (toZigbee.ts:1043-1046).
bool tz_color_temp_step(std::string_view key, const Value& input, const TzConverter&,
                        const PreparedDefinition&, RuntimeContext& ctx,
                        std::span<std::uint8_t> out_frame, std::size_t& out_size) {
    out_size = 0;
    if (key != "color_temp_step") return false;
    std::int64_t v = 0;
    if (!ms_whole(input, v) || ms_abs(v) > 0xFFFF) return false;
    if (!write_header(out_frame, 0x4C, /*payload_len=*/11, out_size)) return false;
    const std::uint16_t t = transition_time(ctx);
    out_frame[3] = v > 0 ? 0x01 : 0x03;
    ms_put16(out_frame, 4, static_cast<std::uint32_t>(ms_abs(v)));
    ms_put16(out_frame, 6, t);
    ms_put16(out_frame, 8, 0);
    ms_put16(out_frame, 10, 600);
    out_frame[12] = 0x00;
    out_frame[13] = 0x00;
    ms_read(ctx, kClsColor, kAttrColorTemp);
    ms_read_after(ctx, 100u + 100u * t);
    return true;
}

// moveHue 0x01 / moveSaturation 0x04: movemode u8 (1 up, 3 down, 0 stop), rate u8,
// options 00 00. "stop" or 0: mode 0, rate 1 (toZigbee.ts:1229-1231); a stop reads the
// attribute (currentHue / currentSaturation) and colorMode after 100 ms
// (toZigbee.ts:1242-1246).
bool tz_hue_sat_move(std::string_view key, const Value& input, const TzConverter&,
                     const PreparedDefinition&, RuntimeContext& ctx,
                     std::span<std::uint8_t> out_frame, std::size_t& out_size) {
    out_size = 0;
    const bool hue = key == "hue_move";
    if (!hue && key != "saturation_move") return false;
    std::int64_t v = 0;
    bool stop = ms_word(input, "stop", false);
    if (!stop) {
        if (!ms_whole(input, v) || ms_abs(v) > 255) return false;
        stop = v == 0;
    }
    if (!write_header(out_frame, hue ? 0x01 : 0x04, /*payload_len=*/4, out_size)) return false;
    out_frame[3] = stop ? 0x00 : (v > 0 ? 0x01 : 0x03);
    out_frame[4] = stop ? 0x01 : static_cast<std::uint8_t>(ms_abs(v));
    out_frame[5] = 0x00;
    out_frame[6] = 0x00;
    if (stop) {
        ms_read(ctx, kClsColor, hue ? kAttrCurrentHue : kAttrCurrentSat);
        ms_read(ctx, kClsColor, kAttrColorMode);
        ms_read_after(ctx, 100);
    }
    return true;
}

// stepHue 0x02 / stepSaturation 0x05: stepmode u8 (1 up, 3 down), stepsize u8,
// transtime u8 (cluster.ts:3914-3921, 3963-3970: not u16 as in the level and
// colour-temperature steps; the command's `transition` clamped to 255), options 00 00.
// z2m reads the attribute and colorMode after 100 ms + the transition
// (toZigbee.ts:1210-1213); the wait is for the transtime that was sent.
bool tz_hue_sat_step(std::string_view key, const Value& input, const TzConverter&,
                     const PreparedDefinition&, RuntimeContext& ctx,
                     std::span<std::uint8_t> out_frame, std::size_t& out_size) {
    out_size = 0;
    const bool hue = key == "hue_step";
    if (!hue && key != "saturation_step") return false;
    std::int64_t v = 0;
    if (!ms_whole(input, v) || ms_abs(v) > 255) return false;
    if (!write_header(out_frame, hue ? 0x02 : 0x05, /*payload_len=*/5, out_size)) return false;
    const std::uint16_t t = transition_time(ctx) > 0xFF ? std::uint16_t{0xFF} : transition_time(ctx);
    out_frame[3] = v > 0 ? 0x01 : 0x03;
    out_frame[4] = static_cast<std::uint8_t>(ms_abs(v));
    out_frame[5] = static_cast<std::uint8_t>(t);
    out_frame[6] = 0x00;
    out_frame[7] = 0x00;
    ms_read(ctx, kClsColor, hue ? kAttrCurrentHue : kAttrCurrentSat);
    ms_read(ctx, kClsColor, kAttrColorMode);
    ms_read_after(ctx, 100u + 100u * t);
    return true;
}

// color_temp_startup: write startUpColorTemperature (lightingColorCtrl 0x4010, u16,
// data type 0x21). The words warmest = the range's maximum, warm 454, neutral 370,
// cool 250, coolest = its minimum, previous 65535 (toZigbee.ts:1433); a number or a
// word is clamped to the range except 65535 = "previous" (toZigbee.ts:1444). The range
// is the definition's color_temp expose; without one z2m's default for a color_temp
// expose, 150..500 (exposes.ts:481 `range = [150, 500]`; z2m's own clamp reads the
// device's colorTempPhysicalMin / Max, which this library has no copy of).
bool tz_color_temp_startup(std::string_view key, const Value& input, const TzConverter&,
                           const PreparedDefinition& def, RuntimeContext&,
                           std::span<std::uint8_t> out_frame, std::size_t& out_size) {
    out_size = 0;
    if (key != "color_temp_startup") return false;
    std::int32_t lo = 0, hi = 0, step = 0;
    if (!color_temp_range(def, lo, hi) && !default_numeric_range("color_temp", lo, hi, step)) return false;
    std::int64_t v = 0;
    if (input.type == ValueType::StringRef) {
        if (ms_word(input, "warmest", false))       v = hi;
        else if (ms_word(input, "warm", false))     v = 454;
        else if (ms_word(input, "neutral", false))  v = 370;
        else if (ms_word(input, "cool", false))     v = 250;
        else if (ms_word(input, "coolest", false))  v = lo;
        else if (ms_word(input, "previous", false)) v = 65535;
        else return false;
    } else if (!ms_whole(input, v)) {
        return false;
    }
    if (v != 65535) v = v < lo ? lo : (v > hi ? hi : v);
    if (out_frame.size() < 8) return false;
    // writeAttributes (0x02): frame control 0x10 (profile-wide), TSN left to the adapter.
    out_frame[0] = 0x10; out_frame[1] = 0x00; out_frame[2] = 0x02;
    out_frame[3] = 0x10; out_frame[4] = 0x40;       // attr 0x4010 LE
    out_frame[5] = 0x21;                            // data type u16
    ms_put16(out_frame, 6, static_cast<std::uint32_t>(v));
    out_size = 8;
    return true;
}

// z2m fz.color_colortemp, attribute startUpColorTemperature (fromZigbee.ts:705-707).
bool fz_color_temp_startup(const DecodedMessage& msg, const FzConverter&, const PreparedDefinition&,
                           RuntimeContext&, FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const Value* v = msg.payload.find("16400");     // attr 0x4010 = 16400
    if (!v || v->type != ValueType::Uint) return false;
    Value o{}; o.type = ValueType::Uint; o.u = v->u;
    out.put("color_temp_startup", o);
    return true;
}

}  // namespace

extern const TzConverter kTzColorTempStartup{
    .key = nullptr, .cluster = "lightingColorCtrl", .cluster_id = 0x0300, .command_id = 0x02,   // writeAttributes
    .fn = tz_color_temp_startup, .user_config = nullptr,
};
extern const TzConverter kTzBrightnessMove{
    .key = nullptr, .cluster = "genLevelCtrl", .cluster_id = 0x0008, .command_id = 0x01,
    .fn = tz_brightness_move, .user_config = nullptr,
};
extern const TzConverter kTzBrightnessStep{
    .key = nullptr, .cluster = "genLevelCtrl", .cluster_id = 0x0008, .command_id = 0x02,
    .fn = tz_brightness_step, .user_config = nullptr,
};
extern const TzConverter kTzColorTempMove{
    .key = nullptr, .cluster = "lightingColorCtrl", .cluster_id = 0x0300, .command_id = 0x4B,
    .fn = tz_color_temp_move, .user_config = nullptr,
};
extern const TzConverter kTzColorTempStep{
    .key = nullptr, .cluster = "lightingColorCtrl", .cluster_id = 0x0300, .command_id = 0x4C,
    .fn = tz_color_temp_step, .user_config = nullptr,
};
extern const TzConverter kTzHueSatMove{
    .key = nullptr, .cluster = "lightingColorCtrl", .cluster_id = 0x0300, .command_id = 0x01,
    .fn = tz_hue_sat_move, .user_config = nullptr,
};
extern const TzConverter kTzHueSatStep{
    .key = nullptr, .cluster = "lightingColorCtrl", .cluster_id = 0x0300, .command_id = 0x02,
    .fn = tz_hue_sat_step, .user_config = nullptr,
};
extern const FzConverter kFzColorTempStartup{
    .family            = FrameFamily::Zcl,
    .cluster           = "lightingColorCtrl",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_color_temp_startup },
    .user_config       = nullptr,
};

ColorHexSupport color_hex_support(const PreparedDefinition& def) {
    ColorHexSupport s{};
    for (std::uint8_t i = 0; def.from_zigbee && i < def.from_zigbee_count; i++)
        if (def.from_zigbee[i] == &kFzColor) s.read = true;
    for (std::uint8_t i = 0; def.to_zigbee && i < def.to_zigbee_count; i++)
        if (def.to_zigbee[i] == &kTzColor || def.to_zigbee[i] == &kTzColorEnhancedHue) s.write = true;
    const bool xy = has_expose(def, "color_x") || has_expose(def, "color_xy");
    const bool hs = has_expose(def, "hue") || has_expose(def, "color_hs");
    s.mode = (hs && !xy) ? kColorModes[0] : kColorModes[1];
    return s;
}

ColorState color_state(RuntimeContext& ctx) {
    ColorState s{};
    ColorMem mem{};
    if (!color_mem_load(ctx, mem)) return s;
    mem_hex(mem, s.hex);
    s.mode = mode_name(mem);
    return s;
}

// ── tz_lock (closuresDoorLock 0x0101) ───────────────────────────────
//
// Accepts "state" StringRef "LOCK" / "UNLOCK" → cmd 0x00 / 0x01.
bool tz_lock(std::string_view key, const Value& input,
              const TzConverter&,
              const PreparedDefinition&, RuntimeContext&,
              std::span<std::uint8_t> out_frame,
              std::size_t& out_size) {
    out_size = 0;
    if (key != "state") return false;
    std::uint8_t cmd;
    if (input.type == ValueType::StringRef && input.str) {
        if      (std::strcmp(input.str, "LOCK")   == 0) cmd = 0x00;
        else if (std::strcmp(input.str, "UNLOCK") == 0) cmd = 0x01;
        else return false;
    } else if (input.type == ValueType::Bool) {
        cmd = input.b ? 0x00 : 0x01;   // true = LOCK
    } else if (input.type == ValueType::Uint) {
        cmd = input.u ? 0x00 : 0x01;   // 1 = LOCK, 0 = UNLOCK
    } else {
        return false;
    }
    return write_header(out_frame, cmd, /*payload_len=*/0, out_size);
}

extern const TzConverter kTzLock{
    .key          = "state",
    .cluster      = "closuresDoorLock",
    .cluster_id   = 0x0101,
    .command_id   = 0x00,
    .fn           = tz_lock,
    .user_config  = nullptr,
};

// ── tz_thermostat (hvacThermostat 0x0201 writeAttributes) ──────────
//
//   "occupied_heating_setpoint" / "current_heating_setpoint"
//        → attr 0x0012, int16 in 0.01 °C. Input °C (Float/Int/Uint):
//          21.5 → 2150, 21 → 2100, rounded to 0.01 °C. Refused outside
//          kThermostatTempMin..Max — a reading already in 0.01 °C
//          (2150) used to go out as 2150 × 100 cut to 16 bits = 183.92 °C.
//   "system_mode" → attr 0x001C, enum8 (off=0/auto=1/cool=3/heat=4, or
//          the number as Uint).
// Both are profile-wide writeAttributes (fc 0x10) built by
// tz_zcl_write_attr. This used to emit fc 0x11 (cluster-specific), which
// on hvacThermostat is command 0x02 GetWeeklySchedule, not a write.
namespace {
constexpr ZclWriteSpec kSpecHeatingSetpoint = thermostat_celsius_spec(nullptr, 0x0012);
constexpr ZclWriteLookup kSystemModes[] = {
    {"off", 0}, {"auto", 1}, {"cool", 3}, {"heat", 4},
};
constexpr ZclWriteSpec kSpecSystemMode{nullptr, 0x001C, 0x30, 0, kSystemModes, 4};
}  // namespace

bool tz_thermostat(std::string_view key, const Value& input,
                    const TzConverter& self,
                    const PreparedDefinition& def, RuntimeContext& ctx,
                    std::span<std::uint8_t> out_frame,
                    std::size_t& out_size) {
    out_size = 0;
    TzConverter attr = self;
    if (key == "occupied_heating_setpoint" || key == "current_heating_setpoint") {
        attr.user_config = &kSpecHeatingSetpoint;
    } else if (key == "system_mode" &&
               (input.type == ValueType::StringRef || input.type == ValueType::Uint)) {
        attr.user_config = &kSpecSystemMode;
    } else {
        return false;
    }
    return tz_zcl_write_attr(key, input, attr, def, ctx, out_frame, out_size);
}

extern const TzConverter kTzThermostat{
    .key          = nullptr,
    .cluster      = "hvacThermostat",
    .cluster_id   = 0x0201,
    .command_id   = 0x02,
    .fn           = tz_thermostat,
    .user_config  = nullptr,
};

// ── tz_warning (ssIasWd 0x0502) ─────────────────────────────────────
//
// startWarning (cmd 0x00) with z2m's defaults (tz.warning, m.iasWarning).
// z2m's `warning` is a composite (mode, level, strobe…); ez has no composite
// expose, so `warning` is a settable binary:
//   Bool true  — mode emergency, level medium, strobe on, 10 s.
//   Uint n     — the same warning for n seconds; 0 stops.
//   Bool false — m.iasWarning's stop: mode stop, level low, strobe off, 0 s.
//   Text       — z2m's warning object as "mode[,level[,strobe[,duration]]]",
//                e.g. "burglar,high,1,180", each left-out field at the default
//                above (rules and the alarm panel send it). Mode stop or 0 s stops.
// Payload: info u8, duration u16 LE, strobe duty cycle 0, strobe level 1
// (medium). info = (mode << 4) | (strobe << 2) | level, or with a non-null
// user_config z2m's reversed byte mode | (strobe << 4) | (level << 6).
bool warning_text(std::string_view s, unsigned& mode, unsigned& level, unsigned& strobe,
                  std::uint16_t& dur) {
    static constexpr std::string_view kLevels[] = {"low", "medium", "high", "very_high"};
    for (unsigned field = 0;; ++field) {
        const std::size_t comma = s.find(',');
        const std::string_view w = s.substr(0, comma);
        bool ok = false;
        if (field == 0) {
            for (const auto& e : kWarnModeLut)   // warning_simple's words (z2m's modes, plus ON/OFF/alarm)
                if (w == e.label) { mode = e.mode; ok = true; }
        } else if (field == 1) {
            for (unsigned i = 0; i < 4; ++i)
                if (w == kLevels[i]) { level = i; ok = true; }
        } else if (field == 2) {
            ok = w == "1" || w == "true" || w == "0" || w == "false";
            strobe = w == "1" || w == "true";
        } else if (field == 3) {
            unsigned long n = 0;
            const auto r = std::from_chars(w.data(), w.data() + w.size(), n);
            ok = !w.empty() && r.ec == std::errc() && r.ptr == w.data() + w.size();
            dur = static_cast<std::uint16_t>(n > 0xFFFF ? 0xFFFF : n);
        }
        if (!ok) return false;
        if (comma == std::string_view::npos) return true;
        s.remove_prefix(comma + 1);
    }
}

bool tz_warning(std::string_view key, const Value& input,
                 const TzConverter& self,
                 const PreparedDefinition&, RuntimeContext&,
                 std::span<std::uint8_t> out_frame,
                 std::size_t& out_size) {
    out_size = 0;
    if (key != "warning") return false;
    unsigned mode = 3, level = 1, strobe = 1;   // emergency, medium, strobe on
    std::uint16_t dur = 10;
    if (input.type == ValueType::Bool) {
        if (!input.b) dur = 0;
    } else if (input.type == ValueType::Uint) {
        dur = static_cast<std::uint16_t>(input.u > 0xFFFF ? 0xFFFF : input.u);
    } else if (input.type != ValueType::StringRef || !input.str ||
               !warning_text(input.str, mode, level, strobe, dur)) {
        return false;
    }
    if (mode == 0 || dur == 0) {   // the stop: mode stop, level low, strobe off, 0 s
        mode = level = strobe = 0;
        dur = 0;
    }
    const unsigned info = self.user_config ? mode | (strobe << 4) | (level << 6)
                                           : (mode << 4) | (strobe << 2) | level;
    if (!write_header(out_frame, 0x00, /*payload_len=*/5, out_size)) {
        return false;
    }
    out_frame[3] = static_cast<std::uint8_t>(info);
    out_frame[4] = static_cast<std::uint8_t>(dur & 0xFF);
    out_frame[5] = static_cast<std::uint8_t>(dur >> 8);
    out_frame[6] = 0;   // strobe duty cycle
    out_frame[7] = 1;   // strobe level medium
    return true;
}

extern const TzConverter kTzWarning{
    .key          = "warning",
    .cluster      = "ssIasWd",
    .cluster_id   = 0x0502,
    .command_id   = 0x00,
    .fn           = tz_warning,
    .user_config  = nullptr,
};

constexpr bool kWarningReversed = true;
extern const TzConverter kTzWarningReversed{
    .key          = "warning",
    .cluster      = "ssIasWd",
    .cluster_id   = 0x0502,
    .command_id   = 0x00,
    .fn           = tz_warning,
    .user_config  = &kWarningReversed,
};

// ── tz_cover_position (closuresWindowCovering 0x0102) ───────────────
//
// Accepts:
//   "position" (Uint 0–100)          → goToLiftPercentage (0x05)
//   "state"    (StringRef "OPEN"|    → upOpen (0x00) / downClose (0x01)
//               "CLOSE"|"STOP")         / stop (0x02)
bool tz_cover_position(std::string_view key, const Value& input,
                        const TzConverter&,
                        const PreparedDefinition&, RuntimeContext&,
                        std::span<std::uint8_t> out_frame,
                        std::size_t& out_size) {
    out_size = 0;
    if (key == "position") {
        if (input.type != ValueType::Uint || input.u > 100) return false;
        if (!write_header(out_frame, 0x05, /*payload_len=*/1, out_size)) {
            return false;
        }
        out_frame[3] = static_cast<std::uint8_t>(input.u);
        return true;
    }
    if (key == "state") {
        std::uint8_t cmd;
        if (input.type == ValueType::StringRef && input.str) {
            if      (std::strcmp(input.str, "OPEN")  == 0) cmd = 0x00;
            else if (std::strcmp(input.str, "CLOSE") == 0) cmd = 0x01;
            else if (std::strcmp(input.str, "STOP")  == 0) cmd = 0x02;
            else return false;
        } else if (input.type == ValueType::Uint) {
            // SPA path: 0=OPEN, 1=CLOSE, 2=STOP — matches ZCL cmd IDs.
            if      (input.u == 0) cmd = 0x00;
            else if (input.u == 1) cmd = 0x01;
            else if (input.u == 2) cmd = 0x02;
            else return false;
        } else {
            return false;
        }
        return write_header(out_frame, cmd, /*payload_len=*/0, out_size);
    }
    return false;
}

extern const TzConverter kTzCoverPosition{
    .key          = nullptr,  // claims "position" + "state"
    .cluster      = "closuresWindowCovering",
    .cluster_id   = 0x0102,
    .command_id   = 0x05,
    .fn           = tz_cover_position,
    .user_config  = nullptr,
};

// ── tz_zcl_write_attr — generic writeAttributes encoder ──────────

namespace {

std::size_t zcl_type_len(std::uint8_t t) {
    switch (t) {
        case 0x10: return 1;   // boolean
        case 0x18: return 1;   // 8-bit bitmap
        case 0x19: return 2;   // 16-bit bitmap
        case 0x20: return 1;   // u8
        case 0x21: return 2;   // u16
        case 0x22: return 3;   // u24
        case 0x23: return 4;   // u32
        case 0x28: return 1;   // s8
        case 0x29: return 2;   // s16
        case 0x30: return 1;   // enum8
        case 0x31: return 2;   // enum16
        default:   return 0;
    }
}

bool zcl_coerce(const Value& in, const ZclWriteSpec& s,
                 std::uint32_t& out) {
    // A whole number on a key whose labels are numbers names the label, as
    // z2m's getFromLookup does (keep_time 60 -> index 1). A number no label
    // names goes out as-is below.
    if (s.lookup && (in.type == ValueType::Uint || in.type == ValueType::Int)) {
        char num[24];
        if (in.type == ValueType::Uint) {
            std::snprintf(num, sizeof(num), "%llu", static_cast<unsigned long long>(in.u));
        } else {
            std::snprintf(num, sizeof(num), "%lld", static_cast<long long>(in.i));
        }
        for (std::uint8_t i = 0; i < s.lookup_count; ++i) {
            if (s.lookup[i].label && std::strcmp(s.lookup[i].label, num) == 0) {
                out = s.lookup[i].value; return true;
            }
        }
    }
    if (in.type == ValueType::Bool) { out = in.b ? 1 : 0; return true; }
    if (in.type == ValueType::Uint) { out = static_cast<std::uint32_t>(in.u); return true; }
    if (in.type == ValueType::Int)  { out = static_cast<std::uint32_t>(in.i); return true; }
    if (in.type == ValueType::Float) {
        // Raw attribute writes carry the wire unit as-is; a decimal is
        // rounded to the nearest integer rather than refused or truncated.
        // NaN, inf and anything no 32-bit wire value holds are refused
        // (casting them is undefined behaviour).
        if (!(in.f >= -2147483648.0f && in.f <= 4294967295.0f)) return false;
        out = static_cast<std::uint32_t>(static_cast<std::int64_t>(
                  in.f + (in.f >= 0.0f ? 0.5f : -0.5f)));
        return true;
    }
    if (in.type == ValueType::StringRef && in.str && s.lookup) {
        for (std::uint8_t i = 0; i < s.lookup_count; ++i) {
            if (s.lookup[i].label &&
                std::strcmp(s.lookup[i].label, in.str) == 0) {
                out = s.lookup[i].value; return true;
            }
        }
    }
    return false;
}

}  // namespace

bool tz_zcl_write_attr(std::string_view key,
                        const Value& input,
                        const TzConverter& self,
                        const PreparedDefinition&,
                        RuntimeContext&,
                        std::span<std::uint8_t> out_frame,
                        std::size_t& out_size) {
    out_size = 0;
    const auto* spec = static_cast<const ZclWriteSpec*>(self.user_config);
    if (!spec) return false;
    if (spec->key && key != spec->key) return false;

    std::uint32_t v = 0;
    if (!zcl_coerce(input, *spec, v)) return false;
    if ((spec->flags & kZclWriteFlagInvertBool) &&
        input.type == ValueType::Bool) {
        v = v ? 0 : 1;
    }
    if (spec->multiplier != 1) {
        double d = 0.0;
        if (input.type == ValueType::Float)     d = static_cast<double>(input.f);
        else if (input.type == ValueType::Int)  d = static_cast<double>(input.i);
        else if (input.type == ValueType::Uint) d = static_cast<double>(input.u);
        else return false;   // a scaled attribute takes numbers only
        d = std::round(d * static_cast<double>(spec->multiplier));
        // Refused rather than cut to the attribute's width: NaN / inf, a value
        // no 32-bit wire integer holds, and one outside the spec's range.
        if (!(d >= -2147483648.0 && d <= 4294967295.0)) return false;
        if (spec->max_value > spec->min_value &&
            (d < spec->min_value || d > spec->max_value)) return false;
        v = static_cast<std::uint32_t>(static_cast<std::int64_t>(d));
    }
    const std::size_t vlen = zcl_type_len(spec->attr_type);
    if (vlen == 0) return false;

    const bool manu = spec->manufacturer_code != 0;
    // fc: bit 2 = manu-specific, bit 4 = disable-default-response.
    const std::uint8_t fc = static_cast<std::uint8_t>((manu ? 0x04 : 0x00) |
        ((spec->flags & kZclWriteFlagDefaultResponse) ? 0x00 : 0x10));
    const std::size_t total = 1 + (manu ? 2 : 0) + 1 + 1 + 2 + 1 + vlen;
    if (out_frame.size() < total) return false;

    std::size_t p = 0;
    out_frame[p++] = fc;
    if (manu) {
        out_frame[p++] = static_cast<std::uint8_t>(spec->manufacturer_code & 0xFF);
        out_frame[p++] = static_cast<std::uint8_t>((spec->manufacturer_code >> 8) & 0xFF);
    }
    out_frame[p++] = 0x00;                  // tsn placeholder
    out_frame[p++] = 0x02;                  // cmd = writeAttributes
    out_frame[p++] = static_cast<std::uint8_t>(spec->attr_id & 0xFF);
    out_frame[p++] = static_cast<std::uint8_t>((spec->attr_id >> 8) & 0xFF);
    out_frame[p++] = spec->attr_type;
    for (std::size_t i = 0; i < vlen; ++i) {
        out_frame[p++] = static_cast<std::uint8_t>((v >> (i * 8)) & 0xFF);
    }
    out_size = total;
    return true;
}

// ── fz_battery_voltage_pct — batteryVoltage → voltage + linear % ────
bool fz_battery_voltage_pct(const DecodedMessage& msg,
                            const FzConverter& self,
                            const PreparedDefinition&,
                            RuntimeContext&,
                            FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const auto* r = static_cast<const BatteryVoltageRange*>(self.user_config);
    const Value* v = msg.payload.find("32");   // batteryVoltage
    if (!r || r->max_mv <= r->min_mv || !v || v->type != ValueType::Uint || v->u >= 255) return false;
    const std::uint32_t mv = static_cast<std::uint32_t>(v->u) * 100;
    const std::uint32_t c = mv < r->min_mv ? r->min_mv : mv > r->max_mv ? r->max_mv : mv;
    const std::uint32_t span = r->max_mv - r->min_mv;
    Value volt{}; volt.type = ValueType::Uint; volt.u = mv;
    Value pct{};  pct.type  = ValueType::Uint; pct.u  = ((c - r->min_mv) * 200 + span) / (2 * span);   // round half up
    out.put("voltage", volt);
    out.put("battery", pct);
    return true;
}

// ── fz_zcl_attr_map — data-driven attribute decoder ─────────────────

bool fz_zcl_attr_map(const DecodedMessage& msg,
                      const FzConverter& self,
                      const PreparedDefinition&,
                      RuntimeContext&,
                      FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const auto* map = static_cast<const ZclAttrMap*>(self.user_config);
    if (!map || !map->rows) return false;
    if (map->manufacturer_code != 0 &&
        (!msg.manufacturer_specific || msg.manufacturer_code != map->manufacturer_code)) {
        return false;
    }
    bool any = false;
    for (std::uint8_t i = 0; i < map->count; ++i) {
        const ZclAttrRow& r = map->rows[i];
        char key[8];
        std::snprintf(key, sizeof(key), "%u", static_cast<unsigned>(r.attr_id));
        const Value* v = msg.payload.find(key);
        if (!v) continue;

        if (r.lookup) {
            std::int64_t raw = 0;
            if (v->type == ValueType::Uint)      raw = static_cast<std::int64_t>(v->u);
            else if (v->type == ValueType::Int)  raw = v->i;
            else if (v->type == ValueType::Bool) raw = v->b ? 1 : 0;
            else continue;
            const char* label = nullptr;
            for (std::uint8_t k = 0; k < r.lookup_count; ++k) {
                if (static_cast<std::int64_t>(r.lookup[k].value) == raw) { label = r.lookup[k].label; break; }
            }
            if (!label) continue;
            Value o{}; o.type = ValueType::StringRef; o.str = label;
            any |= out.put(r.key, o);
            continue;
        }
        if (r.flags & kZclAttrFlagBool) {
            Value o{}; o.type = ValueType::Bool;
            if (v->type == ValueType::Bool)      o.b = v->b;
            else if (v->type == ValueType::Uint) o.b = v->u != 0;
            else if (v->type == ValueType::Int)  o.b = v->i != 0;
            else continue;
            if (r.flags & kZclAttrFlagInvert) o.b = !o.b;
            any |= out.put(r.key, o);
            continue;
        }
        if (r.divisor > 1) {
            float f = 0.0f;
            if (v->type == ValueType::Uint)       f = static_cast<float>(v->u);
            else if (v->type == ValueType::Int)   f = static_cast<float>(v->i);
            else if (v->type == ValueType::Float) f = v->f;
            else continue;
            Value o{}; o.type = ValueType::Float; o.f = f / static_cast<float>(r.divisor);
            any |= out.put(r.key, o);
            continue;
        }
        any |= out.put(r.key, *v);
    }
    return any;
}

// ── hvacUserInterfaceCfg (keypad lockout / display unit) ────────────

namespace {
constexpr ZclAttrRow kHvacUiRows[] = {
    { 0x0001, "keypad_lockout", 1, kKeypadLockoutModes, 6 },
    { 0x0000, "temperature_display_mode", 1, kTemperatureDisplayModes, 2 },
};
constexpr ZclAttrMap kHvacUiMap{ kHvacUiRows, sizeof(kHvacUiRows)/sizeof(kHvacUiRows[0]) };
}  // namespace

extern const FzConverter kFzHvacUserInterface = zcl_attr_fz("hvacUserInterfaceCfg", &kHvacUiMap);
extern const TzConverter kTzKeypadLockout = zcl_write_tz("hvacUserInterfaceCfg", 0x0204, &kKeypadLockoutSpec);
extern const TzConverter kTzTemperatureDisplayMode = zcl_write_tz("hvacUserInterfaceCfg", 0x0204, &kTemperatureDisplayModeSpec);

// ── fz_lock (closuresDoorLock 0x0101) ───────────────────────────────
//
// Emits "lock_state" from attribute 0x0000 (LockState, enum8):
//   0 = not fully locked, 1 = locked, 2 = unlocked.

bool fz_lock(const DecodedMessage& msg,
              const FzConverter&,
              const PreparedDefinition&,
              RuntimeContext&,
              FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const Value* v = msg.payload.find("0");
    if (!v || v->type != ValueType::Uint) return false;
    // ZCL LockState enum8, in zigbee2mqtt's words (0xFF "undefined" is dropped).
    const char* word = v->u == 0 ? "not_fully_locked" : v->u == 1 ? "locked" : v->u == 2 ? "unlocked" : nullptr;
    if (!word) return false;
    Value o{}; o.type = ValueType::StringRef; o.str = word;
    out.put("lock_state", o);
    return true;
}

extern const FzConverter kFzLock{
    .family            = FrameFamily::Zcl,
    .cluster           = "closuresDoorLock",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_lock },
    .user_config       = nullptr,
};

// ── fz_ias_zone ─────────────────────────────────────────────────────
//
// ssIasZone (0x0500). Decodes ZoneStatus (attr 0x0002, u16):
//   bit 0 — alarm1       → "alarm" (Bool)
//   bit 2 — tamper       → "tamper"
//   bit 3 — battery_low  → "battery_low"
// Semantic key ("water_leak", "contact", "smoke", …) is device-
// specific; the generic emits "alarm" and callers rename via an
// outer layer (per-device z2m key lives in the `exposes[]`).

bool fz_ias_zone(const DecodedMessage& msg,
                  const FzConverter&,
                  const PreparedDefinition&,
                  RuntimeContext&,
                  FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    // attr 0x0002 — ZoneStatus (u16).
    const Value* v = msg.payload.find("2");
    if (!v || v->type != ValueType::Uint) return false;
    const std::uint32_t s = static_cast<std::uint32_t>(v->u);
    Value a{};  a.type  = ValueType::Bool; a.b  = (s & 0x0001) != 0;
    Value tp{}; tp.type = ValueType::Bool; tp.b = (s & 0x0004) != 0;
    Value bl{}; bl.type = ValueType::Bool; bl.b = (s & 0x0008) != 0;
    out.put("alarm", a);
    out.put("tamper", tp);
    out.put("battery_low", bl);
    return true;
}

extern const FzConverter kFzIasZone{
    .family            = FrameFamily::Zcl,
    .cluster           = "ssIasZone",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse) |
                         type_bit(MessageType::Command),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_ias_zone },
    .user_config       = nullptr,
};

// ── fz_ias_zone_alarm_only ──────────────────────────────────────────
//
// z2m `fz.ias_alarm_only_alarm_1` (type: attributeReport): decodes
// ZoneStatus (attr 0x0002, u16) bit 0 → `alarm` (Bool) and NOTHING
// else. Tuya sirens (TS0216 / TS0219) expose a single `alarm` binary;
// the broader kFzIasZone would leak phantom tamper / battery_low keys.

bool fz_ias_zone_alarm_only(const DecodedMessage& msg,
                             const FzConverter&,
                             const PreparedDefinition&,
                             RuntimeContext&,
                             FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    // attr 0x0002 — ZoneStatus (u16).
    const Value* v = msg.payload.find("2");
    if (!v || v->type != ValueType::Uint) return false;
    Value a{}; a.type = ValueType::Bool;
    a.b = (static_cast<std::uint32_t>(v->u) & 0x0001) != 0;
    out.put("alarm", a);
    return true;
}

extern const FzConverter kFzIasZoneAlarmOnly{
    .family            = FrameFamily::Zcl,
    .cluster           = "ssIasZone",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_ias_zone_alarm_only },
    .user_config       = nullptr,
};

// ── fz_ias_zone_config (sensitivity + keep_time) ────────────────────
//
// Tuya PIR family (ZG-204Z / IH012-RT01 / ZMS-102 / …) configures
// sensitivity + PIR keep-time via two ssIasZone attributes:
//
//   attr 0x0013 currentZoneSensitivityLevel (ENUM8): 0=low / 1=medium / 2=high
//   attr 0xF001 (61441, manuSpec, ENUM8):            0=30s / 1=60s / 2=120s
//
// Mirrors z2m `fz.ZM35HQ_attr`. The decoder runs the dispatcher with an
// empty AttrKeyEntry table so attr ids surface as decimal-string keys
// in `msg.payload` (`"19"` and `"61441"`). Both keys are independent;
// either or both may be present in a single AttributeReport / ReadResponse.
//
// Output uses StringRef so the SPA's enum picker can render the values
// directly; the matching TZ uses `tz_zcl_write_attr` with a string
// lookup table for symmetry.

bool fz_ias_zone_config(const DecodedMessage& msg,
                         const FzConverter&,
                         const PreparedDefinition&,
                         RuntimeContext&,
                         FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    bool emitted = false;
    if (const Value* v = msg.payload.find("19");
        v && v->type == ValueType::Uint && v->u < 3) {
        static const char* const kSens[3] = { "low", "medium", "high" };
        Value o{}; o.type = ValueType::StringRef; o.str = kSens[v->u];
        out.put("sensitivity", o);
        emitted = true;
    }
    if (const Value* v = msg.payload.find("61441");
        v && v->type == ValueType::Uint && v->u < 3) {
        static const char* const kKeep[3] = { "30", "60", "120" };
        Value o{}; o.type = ValueType::StringRef; o.str = kKeep[v->u];
        out.put("keep_time", o);
        emitted = true;
    }
    return emitted;
}

extern const FzConverter kFzIasZoneConfig{
    .family            = FrameFamily::Zcl,
    .cluster           = "ssIasZone",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_ias_zone_config },
    .user_config       = nullptr,
};

// ── fz_fan_mode (hvacFanCtrl 0x0202) ────────────────────────────────
//
// Emits "fan_mode" (u8 enum) from attribute 0x0000 (FanMode).

bool fz_fan_mode(const DecodedMessage& msg,
                  const FzConverter&,
                  const PreparedDefinition&,
                  RuntimeContext&,
                  FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const Value* v = msg.payload.find("0");
    if (!v || v->type != ValueType::Uint) return false;
    Value o{}; o.type = ValueType::Uint; o.u = v->u;
    out.put("fan_mode", o);
    return true;
}

extern const FzConverter kFzFanMode{
    .family            = FrameFamily::Zcl,
    .cluster           = "hvacFanCtrl",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_fan_mode },
    .user_config       = nullptr,
};

// ── fz_cover_position ───────────────────────────────────────────────
//
// closuresWindowCovering (0x0102). Emits "position" from attribute
// 0x0008 (CurrentPositionLiftPercentage, u8). No tilt variant yet.
//
// z2m-source: fromZigbee.ts `cover_position_tilt` (lift half).

bool fz_cover_position(const DecodedMessage& msg,
                        const FzConverter&,
                        const PreparedDefinition&,
                        RuntimeContext&,
                        FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const Value* v = msg.payload.find("8");
    if (!v || v->type != ValueType::Uint) return false;
    Value o{}; o.type = ValueType::Uint; o.u = v->u;
    out.put("position", o);
    return true;
}

extern const FzConverter kFzCoverPosition{
    .family            = FrameFamily::Zcl,
    .cluster           = "closuresWindowCovering",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_cover_position },
    .user_config       = nullptr,
};

// ── fz_cover_tilt (closuresWindowCovering attr 0x0009) ──────────────
// currentPositionTiltPercentage (u8) → "tilt". Mirrors fz_cover_position;
// the lift/tilt halves coexist on a tilt-capable cover.
// z2m-source: fromZigbee.ts `cover_position_tilt` (tilt half).
bool fz_cover_tilt(const DecodedMessage& msg,
                    const FzConverter&,
                    const PreparedDefinition&,
                    RuntimeContext&,
                    FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const Value* v = msg.payload.find("9");
    if (!v || v->type != ValueType::Uint) return false;
    Value o{}; o.type = ValueType::Uint; o.u = v->u;
    out.put("tilt", o);
    return true;
}

extern const FzConverter kFzCoverTilt{
    .family            = FrameFamily::Zcl,
    .cluster           = "closuresWindowCovering",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_cover_tilt },
    .user_config       = nullptr,
};

// ── fz_cover_position_via_brightness (genLevelCtrl 0x0008) ──────────
//
// z2m `fz.cover_position_via_brightness`: reads `currentLevel` (attr
// 0x0000, u8 0-255) and maps it onto a 0-100 % `position`, deriving
// `state` ("OPEN" when position > 0, else "CLOSE"). Used by covers that
// proxy lift through the level cluster (Climax SCM-5ZBS). No invert
// option support — matches the default (non-inverted) z2m path.

bool fz_cover_position_via_brightness(const DecodedMessage& msg,
                                       const FzConverter&,
                                       const PreparedDefinition&,
                                       RuntimeContext&,
                                       FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const Value* v = msg.payload.find("0");   // attr 0x0000 currentLevel
    if (!v || v->type != ValueType::Uint) return false;
    // mapNumberRange(level, 0,255, 0,100) — round to nearest, like z2m.
    const std::uint32_t level = static_cast<std::uint32_t>(v->u);
    const std::uint32_t pos = (level * 100u + 127u) / 255u;
    Value p{}; p.type = ValueType::Uint; p.u = pos;
    out.put("position", p);
    Value s{}; s.type = ValueType::StringRef; s.str = pos > 0 ? "OPEN" : "CLOSE";
    out.put("state", s);
    return true;
}

extern const FzConverter kFzCoverPositionViaBrightness{
    .family            = FrameFamily::Zcl,
    .cluster           = "genLevelCtrl",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_cover_position_via_brightness },
    .user_config       = nullptr,
};

// ── fz_cover_state_via_onoff (genOnOff 0x0006) ──────────────────────
//
// z2m `fz.cover_state_via_onoff`: `onOff` attr (0x0000) 1 → "OPEN",
// 0 → "CLOSE". Complements fz_cover_position_via_brightness on covers
// that report open/close through the on/off cluster.

bool fz_cover_state_via_onoff(const DecodedMessage& msg,
                               const FzConverter&,
                               const PreparedDefinition&,
                               RuntimeContext&,
                               FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const Value* v = msg.payload.find("0");   // attr 0x0000 onOff
    if (!v) return false;
    bool on;
    if (v->type == ValueType::Bool)      on = v->b;
    else if (v->type == ValueType::Uint) on = v->u != 0;
    else return false;
    Value s{}; s.type = ValueType::StringRef;
    s.str = on ? "OPEN" : "CLOSE";
    out.put("state", s);
    return true;
}

extern const FzConverter kFzCoverStateViaOnOff{
    .family            = FrameFamily::Zcl,
    .cluster           = "genOnOff",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_cover_state_via_onoff },
    .user_config       = nullptr,
};

// ── fz_metering (seMetering 0x0702) ────────────────────────────────
//
// Emits "energy" (kWh, from CurrentSummDelivered /1000 via Int) and
// "power" (W, from InstantaneousDemand) as raw Int pass-through.
// Device-specific divisors live in the meta-aware path.

bool fz_metering(const DecodedMessage& msg,
                  const FzConverter&,
                  const PreparedDefinition&,
                  RuntimeContext&,
                  FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    bool emitted = false;
    // attr 0x0000 — CurrentSummDelivered (u48).
    if (const Value* v = msg.payload.find("0")) {
        if (v->type == ValueType::Uint) {
            Value e{}; e.type = ValueType::Uint; e.u = v->u;
            out.put("energy", e); emitted = true;
        }
    }
    // attr 0x0400 — InstantaneousDemand (s24).
    if (const Value* v = msg.payload.find("1024")) {
        if (v->type == ValueType::Int || v->type == ValueType::Uint) {
            Value p{}; p.type = ValueType::Int;
            p.i = v->type == ValueType::Int ? v->i
                                              : static_cast<std::int64_t>(v->u);
            out.put("power", p); emitted = true;
        }
    }
    return emitted;
}

extern const FzConverter kFzMetering{
    .family            = FrameFamily::Zcl,
    .cluster           = "seMetering",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_metering },
    .user_config       = nullptr,
};

// ── fz_electrical_measurement (haElectricalMeasurement 0x0B04) ──────
//
// Emits "power" (W), "voltage" (V), "current" (A) from their
// RMS attrs as raw Int pass-through.

bool fz_electrical_measurement(const DecodedMessage& msg,
                                 const FzConverter&,
                                 const PreparedDefinition&,
                                 RuntimeContext&,
                                 FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    bool emitted = false;
    // attr 0x050B — ActivePower (s16).
    if (const Value* v = msg.payload.find("1291")) {
        if (v->type == ValueType::Int || v->type == ValueType::Uint) {
            Value p{}; p.type = ValueType::Int;
            p.i = v->type == ValueType::Int ? v->i
                                              : static_cast<std::int64_t>(v->u);
            out.put("power", p); emitted = true;
        }
    }
    // attr 0x0505 — RMSVoltage (u16).
    if (const Value* v = msg.payload.find("1285")) {
        if (v->type == ValueType::Uint) {
            Value o{}; o.type = ValueType::Uint; o.u = v->u;
            out.put("voltage", o); emitted = true;
        }
    }
    // attr 0x0508 — RMSCurrent (u16).
    if (const Value* v = msg.payload.find("1288")) {
        if (v->type == ValueType::Uint) {
            Value o{}; o.type = ValueType::Uint; o.u = v->u;
            out.put("current", o); emitted = true;
        }
    }
    return emitted;
}

extern const FzConverter kFzElectricalMeasurement{
    .family            = FrameFamily::Zcl,
    .cluster           = "haElectricalMeasurement",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_electrical_measurement },
    .user_config       = nullptr,
};

// ── fz_binary_input (genBinaryInput 0x000F) ─────────────────────────
//
// Emits "input" (Bool) from presentValue (attr 0x0055 = decimal "85").
// Mirrors z2m's `m.binary({cluster:"genBinaryInput", attribute:
// "presentValue", valueOn:["ON",1], valueOff:["OFF",0]})`. Tolerates
// the present-value arriving as Bool (data-type 0x10) or as a numeric
// (Uint/Int) and normalises to Bool. On multi-endpoint devices the
// dispatch layer suffixes the bare key to `input_<label>` per the
// definition's endpoint_map.

bool fz_binary_input(const DecodedMessage& msg,
                      const FzConverter&,
                      const PreparedDefinition&,
                      RuntimeContext&,
                      FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    // attr 0x0055 — PresentValue.
    const Value* v = msg.payload.find("85");
    if (v == nullptr) return false;
    bool state;
    if      (v->type == ValueType::Bool) state = v->b;
    else if (v->type == ValueType::Uint) state = v->u != 0;
    else if (v->type == ValueType::Int)  state = v->i != 0;
    else return false;
    Value o{}; o.type = ValueType::Bool; o.b = state;
    out.put("input", o);
    return true;
}

extern const FzConverter kFzBinaryInput{
    .family            = FrameFamily::Zcl,
    .cluster           = "genBinaryInput",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_binary_input },
    .user_config       = nullptr,
};

// ── fz_binary_output (genBinaryOutput 0x0010) ───────────────────────
//
// Emits "state" (Bool) from presentValue (attr 0x0055 = decimal "85").
// Mirror of fz_binary_input but on the genBinaryOutput cluster (0x0010),
// for devices whose channel state lives in the writable binary-output
// presentValue rather than a binary-input. Tolerates the present-value
// arriving as Bool (0x10) or numeric (Uint/Int) and normalises to Bool.
// On multi-endpoint devices the dispatch layer suffixes the bare key to
// `state_<label>` per the definition's endpoint_map.
//
// z2m faithfully maps presentValue===1 to a per-device activeText /
// inactiveText string (e.g. "heating"/"cooling"); those texts are only
// known at runtime from the device's cluster attributes, so the static
// port emits the decodable boolean half. Callers that need the enum
// labels read activeText/inactiveText on the device side.

bool fz_binary_output(const DecodedMessage& msg,
                       const FzConverter&,
                       const PreparedDefinition&,
                       RuntimeContext&,
                       FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    // attr 0x0055 — PresentValue.
    const Value* v = msg.payload.find("85");
    if (v == nullptr) return false;
    bool state;
    if      (v->type == ValueType::Bool) state = v->b;
    else if (v->type == ValueType::Uint) state = v->u != 0;
    else if (v->type == ValueType::Int)  state = v->i != 0;
    else return false;
    Value o{}; o.type = ValueType::Bool; o.b = state;
    out.put("state", o);
    return true;
}

extern const FzConverter kFzBinaryOutput{
    .family            = FrameFamily::Zcl,
    .cluster           = "genBinaryOutput",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_binary_output },
    .user_config       = nullptr,
};

// ── fz_thermostat (hvacThermostat 0x0201) ───────────────────────────
//
// z2m fz.thermostat for the attributes every generic port shares:
// "local_temperature" (0x0000) and "current_heating_setpoint" (0x0012)
// in °C, 0x8000 "invalid" dropped; "system_mode" (0x001C) as the raw u8
// enum. Vendors layer the other attributes with put_thermostat_celsius.

bool put_thermostat_celsius(FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out,
                            const char* key, const Value* v,
                            int divisor, bool drop_invalid) {
    if (!v) return false;
    std::int64_t raw = 0;
    if (v->type == ValueType::Int)       raw = v->i;
    else if (v->type == ValueType::Uint) raw = static_cast<std::int64_t>(v->u);
    else return false;
    Value o{}; o.type = ValueType::Float;
    o.f = static_cast<float>(raw) / static_cast<float>(divisor);
    if (drop_invalid && o.f < -273.15f) return false;
    return out.put(key, o);
}

bool fz_thermostat(const DecodedMessage& msg,
                    const FzConverter&,
                    const PreparedDefinition&,
                    RuntimeContext&,
                    FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    bool emitted = put_thermostat_celsius(out, "local_temperature",
                                          msg.payload.find("0"), 100, true);
    if (put_thermostat_celsius(out, "current_heating_setpoint",
                               msg.payload.find("18"), 100, true)) emitted = true;
    // attr 0x001C — SystemMode (u8 enum).
    if (const Value* v = msg.payload.find("28")) {
        if (v->type == ValueType::Uint) {
            Value o{}; o.type = ValueType::Uint; o.u = v->u;
            out.put("system_mode", o); emitted = true;
        }
    }
    return emitted;
}

extern const FzConverter kFzThermostat{
    .family            = FrameFamily::Zcl,
    .cluster           = "hvacThermostat",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_thermostat },
    .user_config       = nullptr,
};

// ── Lock programming/operation event decoders + PIN encoder ──────
//
// Closes z2m fz.lock_programming_event / fz.lock_operation_event /
// tz.pincode_lock. Used cross-vendor by datek 0402946, onesti
// easyCodeTouch_v1 / Nimly, and any future closuresDoorLock device.

namespace {

constexpr const char* kProgEventCodeLut[] = {
    "unknown",              "master_code_changed",
    "pin_code_added",       "pin_code_deleted",
    "pin_code_changed",     "rfid_code_added",
    "rfid_code_deleted",
};

constexpr const char* kOpEventCodeLut[] = {
    "unknown",                              "lock",
    "unlock",                               "lock_failure_invalid_pin_or_id",
    "lock_failure_invalid_schedule",        "unlock_failure_invalid_pin_or_id",
    "unlock_failure_invalid_schedule",      "one_touch_lock",
    "key_lock",                             "key_unlock",
    "auto_lock",                            "schedule_lock",
    "schedule_unlock",                      "manual_lock",
    "manual_unlock",                        "non_access_user_event",
};

constexpr const char* kLockSourceLut[] = {
    "keypad", "rf", "manual", "rfid", "indeterminate",
};

bool fz_lock_event_common(const DecodedMessage& msg,
                           const char* const* code_lut,
                           std::size_t code_lut_n,
                           FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    // Body: src:u8 code:u8 user_id:u16le ...  (rest unused).
    if (msg.raw_body.size() < 4) return false;
    const std::uint8_t  src  = msg.raw_body[0];
    const std::uint8_t  code = msg.raw_body[1];
    const std::uint16_t user_id =
        static_cast<std::uint16_t>(msg.raw_body[2]) |
        (static_cast<std::uint16_t>(msg.raw_body[3]) << 8);
    Value a{}; a.type = ValueType::StringRef;
    a.str = code < code_lut_n ? code_lut[code] : "unknown";
    out.put("action", a);
    Value u{}; u.type = ValueType::Uint; u.u = user_id;
    out.put("action_user", u);
    Value sn{}; sn.type = ValueType::Uint; sn.u = src;
    out.put("action_source", sn);
    if (src < sizeof(kLockSourceLut)/sizeof(kLockSourceLut[0])) {
        Value s{}; s.type = ValueType::StringRef;
        s.str = kLockSourceLut[src];
        out.put("action_source_name", s);
    }
    return true;
}

bool fz_lock_programming_event(const DecodedMessage& msg,
                                const FzConverter&,
                                const PreparedDefinition&,
                                RuntimeContext&,
                                FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    return fz_lock_event_common(msg, kProgEventCodeLut,
        sizeof(kProgEventCodeLut)/sizeof(kProgEventCodeLut[0]), out);
}

bool fz_lock_operation_event(const DecodedMessage& msg,
                              const FzConverter&,
                              const PreparedDefinition&,
                              RuntimeContext&,
                              FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    return fz_lock_event_common(msg, kOpEventCodeLut,
        sizeof(kOpEventCodeLut)/sizeof(kOpEventCodeLut[0]), out);
}

// closuresDoorLock setPinCode (cmd 0x05) / clearPinCode (cmd 0x07).
// Input: StringRef "<user_id>:<pin_digits>" — empty pin clears slot.
// user_status defaults to enabled (1), user_type unrestricted (0).
bool tz_lock_pin_code(std::string_view key, const Value& input,
                       const TzConverter&,
                       const PreparedDefinition&,
                       RuntimeContext&,
                       std::span<std::uint8_t> out, std::size_t& n) {
    if (key != "pin_code") return false;
    if (input.type != ValueType::StringRef || !input.str) return false;
    const char* s = input.str;
    std::uint16_t user = 0;
    bool have_digit = false;
    while (*s >= '0' && *s <= '9') {
        user = static_cast<std::uint16_t>(user * 10 + (*s - '0'));
        ++s; have_digit = true;
    }
    if (!have_digit || *s != ':') return false;
    ++s;
    const char* pin = s;
    std::size_t pin_len = 0;
    while (pin[pin_len] != '\0' && pin_len < 32) ++pin_len;
    if (pin[pin_len] != '\0') return false;
    if (pin_len == 0) {
        if (out.size() < 5) return false;
        out[0] = 0x01;  out[1] = 0x00;  out[2] = 0x07;  // clearPinCode
        out[3] = static_cast<std::uint8_t>(user & 0xFF);
        out[4] = static_cast<std::uint8_t>((user >> 8) & 0xFF);
        n = 5; return true;
    }
    const std::size_t total = 3 + 2 + 1 + 1 + 1 + pin_len;
    if (out.size() < total) return false;
    std::size_t p = 0;
    out[p++] = 0x01;  out[p++] = 0x00;  out[p++] = 0x05;  // setPinCode
    out[p++] = static_cast<std::uint8_t>(user & 0xFF);
    out[p++] = static_cast<std::uint8_t>((user >> 8) & 0xFF);
    out[p++] = 0x01;   // user_status: enabled
    out[p++] = 0x00;   // user_type:   unrestricted
    out[p++] = static_cast<std::uint8_t>(pin_len);
    for (std::size_t i = 0; i < pin_len; ++i) {
        out[p++] = static_cast<std::uint8_t>(pin[i]);
    }
    n = p; return true;
}

// closuresDoorLock soundVolume (attr 0x0024, ENUM8). z2m lookup.
constexpr ZclWriteLookup kLockSoundVolumeLut[] = {
    {"silent", 0}, {"low", 1}, {"high", 2},
};
constexpr ZclWriteSpec kLockSoundVolumeSpec{
    "sound_volume", 0x0024, 0x30, 0,
    kLockSoundVolumeLut,
    sizeof(kLockSoundVolumeLut)/sizeof(kLockSoundVolumeLut[0]),
};

}  // namespace

extern const FzConverter kFzLockProgrammingEvent{
    .family            = FrameFamily::Zcl,
    .cluster           = "closuresDoorLock",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x21  /* programmingEventNotification */,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_lock_programming_event },
    .user_config       = nullptr,
};

extern const FzConverter kFzLockOperationEvent{
    .family            = FrameFamily::Zcl,
    .cluster           = "closuresDoorLock",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x20  /* operationEventNotification */,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_lock_operation_event },
    .user_config       = nullptr,
};

extern const TzConverter kTzLockPinCode{
    .key         = "pin_code",
    .cluster     = "closuresDoorLock",
    .cluster_id  = 0x0101,
    .command_id  = 0x05,
    .fn          = tz_lock_pin_code,
    .user_config = nullptr,
};

extern const TzConverter kTzLockSoundVolume{
    .key         = "sound_volume",
    .cluster     = "closuresDoorLock",
    .cluster_id  = 0x0101,
    .command_id  = 0x02,
    .fn          = tz_zcl_write_attr,
    .user_config = &kLockSoundVolumeSpec,
};

// closuresDoorLock autoRelockTime (attr 0x0023, UINT32 seconds).
// z2m tz.lock_auto_relock_time + tz.easycode_auto_relock both write
// this attribute (the latter as bool→0/1; tz_zcl_write_attr's Bool
// coercion handles that automatically).
namespace {
constexpr ZclWriteSpec kLockAutoRelockTimeSpec{
    "auto_relock_time", 0x0023, 0x23 /* UINT32 */, 0, nullptr, 0,
};
}  // namespace

extern const TzConverter kTzLockAutoRelockTime{
    .key         = "auto_relock_time",
    .cluster     = "closuresDoorLock",
    .cluster_id  = 0x0101,
    .command_id  = 0x02,
    .fn          = tz_zcl_write_attr,
    .user_config = &kLockAutoRelockTimeSpec,
};

// closuresDoorLock commandGetUserStatusRsp (cmd 0x05 response).
// z2m fz.lock_user_status_response decodes via constants.lockUserStatus
// lookup. Body per ZCL spec:
//   userid     u16 LE
//   userstatus u8  enum
namespace {

bool fz_lock_user_status_response(const DecodedMessage& msg,
                                    const FzConverter&,
                                    const PreparedDefinition&,
                                    RuntimeContext&,
                                    FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    if (msg.raw_body.size() < 3) return false;
    const std::uint16_t uid =
        static_cast<std::uint16_t>(msg.raw_body[0]) |
        (static_cast<std::uint16_t>(msg.raw_body[1]) << 8);
    const std::uint8_t status_raw = msg.raw_body[2];

    Value u{}; u.type = ValueType::Uint; u.u = uid;
    out.put("user_id", u);

    Value s{}; s.type = ValueType::Uint; s.u = status_raw;
    out.put("user_status_raw", s);

    // Common z2m statuses → friendly labels. Anything else stays
    // exposed via `user_status_raw` for the caller to interpret.
    const char* label = nullptr;
    if (status_raw == 0) label = "available";
    else if (status_raw == 1) label = "enabled";
    else if (status_raw == 3) label = "disabled";
    if (label) {
        Value sl{}; sl.type = ValueType::StringRef; sl.str = label;
        out.put("user_status", sl);
    }
    return true;
}

}  // namespace

extern const FzConverter kFzLockUserStatusResponse{
    .family            = FrameFamily::Zcl,
    .cluster           = "closuresDoorLock",
    .type_mask         = type_bit(MessageType::Command),
    .command_id        = 0x05,   // commandGetUserStatusRsp
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_lock_user_status_response },
    .user_config       = nullptr,
};

// ssIasWd `maxDuration` (cluster 0x0502 attr 0x0000, UINT16 seconds).
// z2m tz.ias_max_duration / tz.ts0216_duration both write here.
// Also wire a read-side decoder for the same attribute.
namespace {
constexpr ZclWriteSpec kIasWdMaxDurationSpec{
    "max_duration", 0x0000, 0x21 /* UINT16 */, 0, nullptr, 0,
};

bool fz_ias_wd_max_duration(const DecodedMessage& msg,
                              const FzConverter&,
                              const PreparedDefinition&,
                              RuntimeContext&,
                              FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const Value* v = msg.payload.find("0");   // attr 0x0000
    if (!v || v->type != ValueType::Uint) return false;
    Value o{}; o.type = ValueType::Uint; o.u = v->u;
    out.put("max_duration", o);
    return true;
}
}  // namespace

extern const TzConverter kTzIasWdMaxDuration{
    .key         = "max_duration",
    .cluster     = "ssIasWd",
    .cluster_id  = 0x0502,
    .command_id  = 0x02,   // writeAttributes
    .fn          = tz_zcl_write_attr,
    .user_config = &kIasWdMaxDurationSpec,
};

extern const FzConverter kFzIasWdMaxDuration{
    .family            = FrameFamily::Zcl,
    .cluster           = "ssIasWd",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_ias_wd_max_duration },
    .user_config       = nullptr,
};

// ── msOccupancySensing decoder ──────────────────────────────────────
//
// Closes z2m fz.occupancy. Attribute 0x0000 is `occupancy` (bitmap8).
// Bit 0 is the "currently occupied" flag; z2m emits
// `occupancy: (raw & 1) > 0`. Used cross-vendor on PIR / mmWave
// sensors (Shelly S4SN_0U61X, Phi_D9290030675, Owon PCT504,
// Bacchus Presence_Sensor_v2*, Wirenboard WB-MSW-ZIGBEE-v3/v4,
// imhotepcreation E-Ctrl).

namespace {

bool fz_occupancy(const DecodedMessage& msg,
                   const FzConverter&,
                   const PreparedDefinition&,
                   RuntimeContext&,
                   FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const Value* v = msg.payload.find("0");   // attr 0x0000
    if (!v || v->type != ValueType::Uint) return false;
    Value o{}; o.type = ValueType::Bool; o.b = (v->u & 0x01u) != 0;
    out.put("occupancy", o);
    return true;
}

}  // namespace

extern const FzConverter kFzOccupancy{
    .family            = FrameFamily::Zcl,
    .cluster           = "msOccupancySensing",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_occupancy },
    .user_config       = nullptr,
};

// ── msCO2 decoder ───────────────────────────────────────────────────
//
// Closes z2m fz.co2. Attribute 0x0000 (MeasuredValue) on the standard
// msCO2 cluster (0x040D) is a single-precision float holding the CO2
// mole fraction (0.0004 == 400 ppm); z2m emits
// `co2: Math.floor(measuredValue * 1000000)` → ppm. We mirror that:
// read the Float, scale by 1e6, floor, emit `co2` as Uint ppm.
// A few firmwares report the value as an already-scaled integer ppm on
// the same attr — pass those through unscaled so we never report a
// wildly wrong 1e6× value. Used by Wirenboard WB-MSW-ZIGBEE-v3/v4 and
// any other vendor binding the standard msCO2 cluster.

namespace {

bool fz_co2(const DecodedMessage& msg,
             const FzConverter&,
             const PreparedDefinition&,
             RuntimeContext&,
             FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const Value* v = msg.payload.find("0");   // attr 0x0000 MeasuredValue
    if (!v) return false;
    Value o{}; o.type = ValueType::Uint;
    if (v->type == ValueType::Float) {
        if (v->f < 0.0f) return false;        // invalid / unmeasured
        o.u = static_cast<std::uint64_t>(v->f * 1000000.0f);
    } else if (v->type == ValueType::Uint) {
        o.u = v->u;                           // already ppm
    } else if (v->type == ValueType::Int) {
        if (v->i < 0) return false;
        o.u = static_cast<std::uint64_t>(v->i);
    } else {
        return false;
    }
    out.put("co2", o);
    return true;
}

}  // namespace

extern const FzConverter kFzCO2{
    .family            = FrameFamily::Zcl,
    .cluster           = "msCO2",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_co2 },
    .user_config       = nullptr,
};

// ── msPM25Measurement + msCarbonMonoxide decoders ───────────────────
//
// Air-quality siblings of the msCO2 decoder above — two independent
// standard clusters, each carrying MeasuredValue on attr 0x0000:
//
//   pm25Measurement (0x042A) → "pm25". z2m `fz.pm25` returns the raw
//       `measuredValue` with NO scaling (the device already reports
//       µg/m³; the unit lives on the expose). The wire type is
//       preserved (u16 → Uint, single float → Float).
//
//   msCarbonMonoxide (0x040C) → "co" (ppm). z2m has no standalone
//       `fz.co`; the CO numeric is `m.numeric({name:"co",
//       cluster:"msCarbonMonoxide", attribute:"measuredValue",
//       scale:0.000001, unit:"ppm"})` (Heiman HM-722ESY-E / HS1CA-E /
//       HM-636THV). modernExtend divides the raw float by `scale`, i.e.
//       co = measuredValue * 1e6 → ppm — identical math to fz_co2.
//       Already-scaled integer ppm reports pass through unscaled. Key
//       is `co` (Numeric); NOT `carbon_monoxide` (z2m's IAS bool binary).
//
// NOTE: cluster ids 0x042A and 0x040C are NOT yet in
// include/zhc/cluster_names.hpp, so the decoder leaves `msg.cluster`
// null for them and dispatch matches via its null-is-any rule. Add both
// ids to that table when wiring these into a combo air-quality device —
// otherwise kFzPm25 and kFzCO can both claim the same unlabelled
// measuredValue frame.

namespace {

bool fz_pm25(const DecodedMessage& msg,
              const FzConverter&,
              const PreparedDefinition&,
              RuntimeContext&,
              FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const Value* v = msg.payload.find("0");   // attr 0x0000 MeasuredValue
    if (!v) return false;
    Value o{};
    if (v->type == ValueType::Float)     { o.type = ValueType::Float; o.f = v->f; }
    else if (v->type == ValueType::Uint) { o.type = ValueType::Uint;  o.u = v->u; }
    else if (v->type == ValueType::Int)  { o.type = ValueType::Int;   o.i = v->i; }
    else return false;
    out.put("pm25", o);                       // raw µg/m³ (z2m fz.pm25)
    return true;
}

bool fz_co(const DecodedMessage& msg,
            const FzConverter&,
            const PreparedDefinition&,
            RuntimeContext&,
            FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const Value* v = msg.payload.find("0");   // attr 0x0000 MeasuredValue
    if (!v) return false;
    Value o{}; o.type = ValueType::Uint;
    if (v->type == ValueType::Float) {
        if (v->f < 0.0f) return false;        // invalid / unmeasured
        o.u = static_cast<std::uint64_t>(v->f * 1000000.0f);
    } else if (v->type == ValueType::Uint) {
        o.u = v->u;                           // already ppm
    } else if (v->type == ValueType::Int) {
        if (v->i < 0) return false;
        o.u = static_cast<std::uint64_t>(v->i);
    } else {
        return false;
    }
    out.put("co", o);
    return true;
}

}  // namespace

extern const FzConverter kFzPm25{
    .family            = FrameFamily::Zcl,
    .cluster           = "pm25Measurement",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_pm25 },
    .user_config       = nullptr,
};

extern const FzConverter kFzCO{
    .family            = FrameFamily::Zcl,
    .cluster           = "msCarbonMonoxide",
    .type_mask         = type_bit(MessageType::AttributeReport) |
                         type_bit(MessageType::ReadResponse),
    .command_id        = WILDCARD_CMD_ID,
    .attr_id           = WILDCARD_ATTR_ID,
    .endpoint          = WILDCARD_ENDPOINT,
    .frame_flags_mask  = 0,
    .frame_flags_value = 0,
    .direction         = Direction::ServerToClient,
    .fn                = { .zcl_fn = fz_co },
    .user_config       = nullptr,
};

// ── hvacThermostat setpoint-limit attribute writes ──────────────────
//
// Closes z2m tz.thermostat_min_heat_setpoint_limit /
// max_heat_setpoint_limit / min_cool_setpoint_limit /
// max_cool_setpoint_limit. Attributes are INT16 in 0.01 °C units; the
// input is °C (15 → 1500), like the kTzThermostat setpoint.

namespace {
constexpr ZclWriteSpec kSpecMinHeatSetpointLimit =
    thermostat_celsius_spec("min_heat_setpoint_limit", 0x0015);
constexpr ZclWriteSpec kSpecMaxHeatSetpointLimit =
    thermostat_celsius_spec("max_heat_setpoint_limit", 0x0016);
constexpr ZclWriteSpec kSpecMinCoolSetpointLimit =
    thermostat_celsius_spec("min_cool_setpoint_limit", 0x0017);
constexpr ZclWriteSpec kSpecMaxCoolSetpointLimit =
    thermostat_celsius_spec("max_cool_setpoint_limit", 0x0018);
}  // namespace

extern const TzConverter kTzMinHeatSetpointLimit{
    .key = "min_heat_setpoint_limit", .cluster = "hvacThermostat",
    .cluster_id = 0x0201, .command_id = 0x02,
    .fn = tz_zcl_write_attr, .user_config = &kSpecMinHeatSetpointLimit,
};
extern const TzConverter kTzMaxHeatSetpointLimit{
    .key = "max_heat_setpoint_limit", .cluster = "hvacThermostat",
    .cluster_id = 0x0201, .command_id = 0x02,
    .fn = tz_zcl_write_attr, .user_config = &kSpecMaxHeatSetpointLimit,
};
extern const TzConverter kTzMinCoolSetpointLimit{
    .key = "min_cool_setpoint_limit", .cluster = "hvacThermostat",
    .cluster_id = 0x0201, .command_id = 0x02,
    .fn = tz_zcl_write_attr, .user_config = &kSpecMinCoolSetpointLimit,
};
extern const TzConverter kTzMaxCoolSetpointLimit{
    .key = "max_cool_setpoint_limit", .cluster = "hvacThermostat",
    .cluster_id = 0x0201, .command_id = 0x02,
    .fn = tz_zcl_write_attr, .user_config = &kSpecMaxCoolSetpointLimit,
};

// ── hvacThermostat setpointRaiseLower (cluster cmd 0x00) ────────────
//
// Closes z2m tz.thermostat_setpoint_raise_lower. Body: u8 mode +
// s8 amount-in-0.1°C-steps. mode lookup heat=0 / cool=1 / both=2.
// Input formats:
//   - Int / Uint: amount in 0.1°C steps, mode defaults to both (2)
//   - StringRef "heat:5" / "cool:-3" / "both:10" / "5" — explicit
//     mode prefix optional.

namespace {

bool tz_setpoint_raise_lower(std::string_view key, const Value& input,
                              const TzConverter&,
                              const PreparedDefinition&,
                              RuntimeContext&,
                              std::span<std::uint8_t> out, std::size_t& n) {
    if (key != "setpoint_raise_lower") return false;
    std::uint8_t mode = 2;       // both
    int amount        = 0;

    if (input.type == ValueType::Int) {
        amount = static_cast<int>(input.i);
    } else if (input.type == ValueType::Uint) {
        amount = static_cast<int>(input.u);
    } else if (input.type == ValueType::StringRef && input.str) {
        const char* s = input.str;
        if (std::strncmp(s, "heat:", 5) == 0) { mode = 0; s += 5; }
        else if (std::strncmp(s, "cool:", 5) == 0) { mode = 1; s += 5; }
        else if (std::strncmp(s, "both:", 5) == 0) { mode = 2; s += 5; }
        bool neg = false;
        if (*s == '-') { neg = true; ++s; }
        else if (*s == '+') { ++s; }
        int v = 0;
        bool have_digit = false;
        while (*s >= '0' && *s <= '9') {
            v = v * 10 + (*s - '0');
            ++s; have_digit = true;
        }
        if (!have_digit) return false;
        amount = neg ? -v : v;
    } else {
        return false;
    }
    if (amount < -128 || amount > 127) return false;
    if (out.size() < 5) return false;
    out[0] = 0x01;        // fc: cluster-specific
    out[1] = 0x00;        // tsn placeholder
    out[2] = 0x00;        // cmd = setpointRaiseLower
    out[3] = mode;
    out[4] = static_cast<std::uint8_t>(static_cast<std::int8_t>(amount));
    n = 5;
    return true;
}

}  // namespace

extern const TzConverter kTzSetpointRaiseLower{
    .key         = "setpoint_raise_lower",
    .cluster     = "hvacThermostat",
    .cluster_id  = 0x0201,
    .command_id  = 0x00,
    .fn          = tz_setpoint_raise_lower,
    .user_config = nullptr,
};

}  // namespace zhc::generic
