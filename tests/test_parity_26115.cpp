// SPDX-FileCopyrightText: 2025-2026 Evgenij Cjura and project contributors
// SPDX-License-Identifier: Apache-2.0
//
// z2m v26.105.0 → v26.115.1 (zigbee2mqtt 2.14.2) parity window. Pins what
// was hand-written this window. The phaseVariant2WithPhase 24-bit reads live
// in zhc_tuya_packed_dp_tests.
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <span>
#include <string>
#include <vector>
#include "definitions/_generic/_shared.hpp"
#include "definitions/tuya/_shared.hpp"
#include "zhc/cluster_names.hpp"
#include "zhc/devices/candeo_registry.hpp"
#include "zhc/devices/develco_registry.hpp"
#include "zhc/devices/efekta_registry.hpp"
#include "zhc/devices/immax_registry.hpp"
#include "zhc/devices/ledvance_registry.hpp"
#include "zhc/devices/legrand_registry.hpp"
#include "zhc/devices/lincukoo_registry.hpp"
#include "zhc/devices/lumi_registry.hpp"
#include "zhc/devices/moes_registry.hpp"
#include "zhc/devices/namron_registry.hpp"
#include "zhc/devices/owon_registry.hpp"
#include "zhc/devices/philips_registry.hpp"
#include "zhc/devices/qa_registry.hpp"
#include "zhc/devices/schneider_registry.hpp"
#include "zhc/devices/sinope_registry.hpp"
#include "zhc/devices/sonoff_registry.hpp"
#include "zhc/devices/third_reality_registry.hpp"
#include "zhc/devices/tier_e_registries.hpp"
#include "zhc/devices/tuya_registry.hpp"
#include "zhc/devices/zemismart_registry.hpp"
#include "zhc/runtime/definition.hpp"
#include "zhc/runtime/definition_runtime.hpp"
#include "zhc/runtime/dispatch.hpp"
#include "zhc/runtime/store.hpp"
#include "zhc/types.hpp"
#include "zhc/zcl/decoder.hpp"
#include "test_ctx.hpp"

namespace zhc::devices::tplink      { extern const PreparedDefinition kDef_MS100; }
namespace zhc::devices::shinasystem { extern const PreparedDefinition kDef_USM_300ZB; }
namespace zhc::devices::wmun        { extern const PreparedDefinition kDef_ZS05; }
namespace zhc::devices::tuya        { extern const PreparedDefinition kDef_TS0601_cover_5;
                                      extern const PreparedDefinition kDef_TS0601_cover_5_uqfph8ah;
                                      extern const PreparedDefinition kDef_TS0601_cover_5_waa352qv;
                                      extern const PreparedDefinition kDef_TS0601_cover_switch_2;
                                      extern const PreparedDefinition kDef_TS0601_cover_with_1_switch;
                                      extern const PreparedDefinition kDef_TS0601_cover_with_2_switch;
                                      extern const PreparedDefinition kDef_TS0601_cover_13;
                                      extern const PreparedDefinition kDef_TS0601_cover_14;
                                      extern const PreparedDefinition kDef_TZE200_mlglxwp3;
                                      extern const PreparedDefinition kDefTS0601_cover;
                                      extern const PreparedDefinition kDef_WSER40;
                                      extern const PreparedDefinition kDef_TS0601_heat_meter;
                                      extern const PreparedDefinition kDef_TS0601_fan_5_levels_and_light_switch;
                                      extern const PreparedDefinition kDef_ZHT_002;
                                      extern const PreparedDefinition kDef_Tervix_6kijc7nd; }
namespace zhc::devices::moes        { extern const PreparedDefinition kDef_ZS_SR_EUC_cover;
                                      extern const PreparedDefinition kDef_SFD02_Z;
                                      extern const PreparedDefinition kDef_SFD02_Z_2; }
namespace zhc::devices::zemismart   { extern const PreparedDefinition kDef_ZN_USC1U_HT;
                                      extern const PreparedDefinition kDef_ZM25RX_08_30;
                                      extern const PreparedDefinition kDef_ZMS_206US_4; }
namespace zhc::devices::lumi        { extern const PreparedDefinition kDefJYGZ01AQ; }
namespace zhc::devices::profalux    { extern const PreparedDefinition kDef_MOT_C1ZxxC_F; }
namespace zhc::devices::purmo       { extern const PreparedDefinition kDef_Yali_Parada_Plus; }
namespace zhc::devices::bituo_technik { extern const PreparedDefinition kDef_SDM02_U01; }
namespace zhc::devices::philips     { extern const PreparedDefinition kDef_D929004610402; }
namespace zhc::devices::tuya        { extern const PreparedDefinition kDef_TS0601_wsek35um;
                                      extern const PreparedDefinition kDef_ZY_N1; }
namespace zhc::devices::avatto      { extern const PreparedDefinition kDef_ZSD20; }
namespace zhc::devices::qa          { extern const PreparedDefinition kDef_QADZ1LR; }
namespace zhc::devices::owon        { extern const PreparedDefinition kDef_PB206; }
namespace zhc::devices::sonoff      { extern const PreparedDefinition kDef_SNZT_03P;
                                      extern const PreparedDefinition kDef_SNZT_04P; }
namespace zhc::devices::candeo      { extern const PreparedDefinition kDef_C_ZB_SSFS; }
namespace zhc::devices::atlantic    { extern const PreparedDefinition kDef_D100042838900;
                                      extern const PreparedDefinition kDef_D100052992400; }
namespace zhc::devices::zigbeetlc   { extern const PreparedDefinition kDef_ZG_303Z_z; }
namespace zhc::devices::legrand     { extern const PreparedDefinition kDef_WNP10; }
namespace zhc::devices::sinope      { extern const PreparedDefinition kDef_OTH3600_GA_ZB; }
namespace zhc::devices::waxman      { extern const PreparedDefinition kDef_D8840100H; }
namespace zhc::devices::ekaza       { extern const PreparedDefinition kDef_TS0225_EKAZA; }
namespace zhc::devices::moes        { extern const PreparedDefinition kDef_SFL02_Z_2_dp;
                                      extern const PreparedDefinition kDef_ZC_HM_dp;
                                      extern const PreparedDefinition kDef_FWJZCEH18A001_dp; }
namespace zhc::devices::tuya        { extern const PreparedDefinition kDef_CK_BL702_AL_01_Z102; }
namespace zhc::devices::yale        { extern const PreparedDefinition kDef_LIA; }
namespace zhc::devices::lumi        { extern const PreparedDefinition kDefZNMHLDJ01LM;
                                      extern const PreparedDefinition kDefWSDCGQ12LM; }
namespace zhc::devices::schneider   { extern const PreparedDefinition kDefSchneider_CCTFR6000; }
namespace zhc::devices::third_reality { extern const PreparedDefinition kDefThirdReality_3RDP01072Z; }
namespace zhc::devices::climax      { extern const PreparedDefinition kDef_SRAC_23B_ZBSR; }
namespace zhc::devices::develco     { extern const PreparedDefinition kDef_SMSZB_120; }
namespace zhc::devices::efekta      { extern const PreparedDefinition kDefEfekta_PST_V1;
                                      extern const PreparedDefinition kDefEfekta_PST_DUO_V1;
                                      extern const PreparedDefinition kDefEfekta_TH_POW;
                                      extern const PreparedDefinition kDefEfekta_eFlora; }

using namespace zhc;

namespace {

int g_failures = 0;
void check(bool cond, const char* what) {
    if (!cond) { std::printf("  FAIL: %s\n", what); ++g_failures; }
}
bool approx(float a, float b, float eps = 0.01f) { return std::fabs(a - b) <= eps; }

// ── Tuya datapoint path ─────────────────────────────────────────────
[[maybe_unused]] const tuya::TuyaDatapointMap* map_of(const PreparedDefinition& def) {
    for (std::size_t i = 0; i < def.from_zigbee_count; ++i) {
        const FzConverter* c = def.from_zigbee[i];
        if (c && c->family == FrameFamily::TuyaDp && c->user_config)
            return static_cast<const tuya::TuyaDatapointMap*>(c->user_config);
    }
    return nullptr;
}
[[maybe_unused]] bool run_dp(const PreparedDefinition& def, const TuyaDpRecord& rec,
            RuntimeContext& ctx, FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const auto* map = map_of(def);
    if (!map) return false;
    FzConverter cvt = tuya::kFzTuyaDatapoints;
    cvt.user_config = map;
    DecodedMessage msg{};
    return tuya::fz_tuya_datapoints(std::span<const TuyaDpRecord>(&rec, 1), msg, cvt, def, ctx, out);
}
[[maybe_unused]] bool dp_bool(const PreparedDefinition& def, std::uint8_t dp, bool v, RuntimeContext& ctx,
             FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const std::uint8_t b[] = { static_cast<std::uint8_t>(v ? 1 : 0) };
    return run_dp(def, {dp, 0x01, std::span<const std::uint8_t>(b, 1)}, ctx, out);
}
[[maybe_unused]] bool dp_num(const PreparedDefinition& def, std::uint8_t dp, std::int32_t v, RuntimeContext& ctx,
            FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const std::uint32_t u = static_cast<std::uint32_t>(v);
    const std::uint8_t b[] = { std::uint8_t(u >> 24), std::uint8_t(u >> 16), std::uint8_t(u >> 8), std::uint8_t(u) };
    return run_dp(def, {dp, 0x02, std::span<const std::uint8_t>(b, 4)}, ctx, out);
}
[[maybe_unused]] bool dp_enum(const PreparedDefinition& def, std::uint8_t dp, std::uint8_t v, RuntimeContext& ctx,
             FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    const std::uint8_t b[] = { v };
    return run_dp(def, {dp, 0x04, std::span<const std::uint8_t>(b, 1)}, ctx, out);
}
[[maybe_unused]] bool dp_raw(const PreparedDefinition& def, std::uint8_t dp, std::span<const std::uint8_t> b,
            RuntimeContext& ctx, FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& out) {
    return run_dp(def, {dp, 0x00, b}, ctx, out);
}

[[maybe_unused]] float float_of(const FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& p, const char* key) {
    const Value* v = p.find(key);
    if (!v) return -1e9f;
    if (v->type == ValueType::Float) return v->f;
    if (v->type == ValueType::Int)   return static_cast<float>(v->i);
    if (v->type == ValueType::Uint)  return static_cast<float>(v->u);
    return -1e9f;
}
[[maybe_unused]] bool str_is(const FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& p, const char* key, const char* want) {
    const Value* v = p.find(key);
    return v && v->type == ValueType::StringRef && v->str && std::strcmp(v->str, want) == 0;
}
[[maybe_unused]] bool bool_is(const FixedPayload<ZHC_FIXED_PAYLOAD_CAP>& p, const char* key, bool want) {
    const Value* v = p.find(key);
    return v && v->type == ValueType::Bool && v->b == want;
}

// Outbound: encode one key through the definition's to_zigbee list.
struct Encoded { bool ok = false; std::uint16_t cluster = 0; std::uint8_t ep = 0; std::vector<std::uint8_t> frame; };
[[maybe_unused]] Encoded encode(const PreparedDefinition& def, const char* key, const Value& v) {
    Encoded e{};
    RuntimeContext ctx{};
    std::uint8_t buf[96] = {};
    for (std::size_t i = 0; i < def.to_zigbee_count; ++i) {
        const TzConverter* c = def.to_zigbee[i];
        if (!c || (c->key && std::strcmp(c->key, key) != 0)) continue;   // null key = wildcard
        std::size_t n = 0;
        if (c->fn(key, v, *c, def, ctx, std::span<std::uint8_t>(buf, sizeof(buf)), n) && n) {
            e.ok = true; e.cluster = c->cluster_id; e.ep = c->endpoint;
            e.frame.assign(buf, buf + n);
            return e;
        }
    }
    return e;
}
[[maybe_unused]] Value num(double d)          { Value v{}; v.type = ValueType::Float; v.f = static_cast<float>(d); return v; }
[[maybe_unused]] Value str(const char* s)     { Value v{}; v.type = ValueType::StringRef; v.str = s; return v; }
[[maybe_unused]] Value boolean(bool b)        { Value v{}; v.type = ValueType::Bool; v.b = b; return v; }

// ── ZCL path ────────────────────────────────────────────────────────
[[maybe_unused]] DispatchResult dispatch(const PreparedDefinition& def, std::uint16_t cluster_id,
                        std::uint8_t src_ep, std::span<const std::uint8_t> bytes,
                        RuntimeContext* ctx_in = nullptr) {
    InboundApsFrame raw{};
    raw.cluster_id   = cluster_id;
    raw.src_endpoint = src_ep;
    raw.dst_endpoint = 1;
    raw.linkquality  = 0xC8;
    raw.data         = bytes;
    DecodedMessage msg{};
    assert(decode_frame(raw, {}, msg));
    return dispatch_from_zigbee(msg, {}, def, raw, ctx_in ? *ctx_in : test_ctx());
}
// Attribute report builder: frame control 0x18 (server->client, no default
// response), or 0x1C with a manufacturer code.
struct Report {
    std::vector<std::uint8_t> v;
    Report() : v{0x18, 0x01, 0x0A} {}
    explicit Report(std::uint16_t manu) : v{0x1C, std::uint8_t(manu & 0xFF), std::uint8_t(manu >> 8), 0x01, 0x0A} {}
    Report& u8(std::uint16_t attr, std::uint8_t type, std::uint8_t val) {
        v.insert(v.end(), {std::uint8_t(attr & 0xFF), std::uint8_t(attr >> 8), type, val}); return *this; }
    Report& u16(std::uint16_t attr, std::uint8_t type, std::uint16_t val) {
        v.insert(v.end(), {std::uint8_t(attr & 0xFF), std::uint8_t(attr >> 8), type,
                           std::uint8_t(val & 0xFF), std::uint8_t(val >> 8)}); return *this; }
    Report& u32(std::uint16_t attr, std::uint8_t type, std::uint32_t val) {
        v.insert(v.end(), {std::uint8_t(attr & 0xFF), std::uint8_t(attr >> 8), type,
                           std::uint8_t(val), std::uint8_t(val >> 8), std::uint8_t(val >> 16), std::uint8_t(val >> 24)}); return *this; }
    std::span<const std::uint8_t> span() const { return std::span<const std::uint8_t>(v.data(), v.size()); }
};
[[maybe_unused]] const Value* r_find(const DispatchResult& r, const char* key) { return r.merged.find(key); }
[[maybe_unused]] bool r_str(const DispatchResult& r, const char* key, const char* want) {
    const Value* v = r.merged.find(key);
    return v && v->type == ValueType::StringRef && v->str && std::strcmp(v->str, want) == 0;
}
[[maybe_unused]] bool r_bool(const DispatchResult& r, const char* key, bool want) {
    const Value* v = r.merged.find(key);
    return v && v->type == ValueType::Bool && v->b == want;
}
[[maybe_unused]] float r_float(const DispatchResult& r, const char* key) {
    const Value* v = r.merged.find(key);
    if (!v) return -1e9f;
    if (v->type == ValueType::Float) return v->f;
    if (v->type == ValueType::Int)   return static_cast<float>(v->i);
    if (v->type == ValueType::Uint)  return static_cast<float>(v->u);
    return -1e9f;
}
[[maybe_unused]] bool has_manu(const PreparedDefinition& d, const char* name) {
    for (std::size_t i = 0; i < d.manufacturer_names_count; ++i)
        if (d.manufacturer_names[i] && std::strcmp(d.manufacturer_names[i], name) == 0) return true;
    return false;
}
[[maybe_unused]] bool has_model(const PreparedDefinition& d, const char* name) {
    for (std::size_t i = 0; i < d.zigbee_models_count; ++i)
        if (d.zigbee_models[i] && std::strcmp(d.zigbee_models[i], name) == 0) return true;
    return false;
}
[[maybe_unused]] bool has_expose(const PreparedDefinition& d, const char* name) {
    for (std::size_t i = 0; i < d.exposes_count; ++i)
        if (std::strcmp(d.exposes[i].name, name) == 0) return true;
    return false;
}

// ── tests ───────────────────────────────────────────────────────────

void test_illuminance_lux() {
    std::printf("generic illuminance publishes lux, 0 stays 0\n");
    const auto& def = devices::tplink::kDef_MS100;   // z2m m.illuminance()
    { Report r; r.u16(0x0000, 0x21, 30001);
      auto d = dispatch(def, 0x0400, 1, r.span());
      check(approx(r_float(d, "illuminance"), 1000.0f, 0.1f), "30001 -> 1000 lx"); }
    { Report r; r.u16(0x0000, 0x21, 0);
      auto d = dispatch(def, 0x0400, 1, r.span());
      const Value* v = r_find(d, "illuminance");
      check(v && approx(r_float(d, "illuminance"), 0.0f, 0.0001f), "0 -> 0 lx (too low to measure)"); }
    { Report r; r.u16(0x0000, 0x21, 1);
      auto d = dispatch(def, 0x0400, 1, r.span());
      check(approx(r_float(d, "illuminance"), 1.0f, 0.0001f), "1 -> 1 lx"); }
    // ShinaSystem USM-300ZB is `m.illuminance({scale: (value) => value})`.
    { Report r; r.u16(0x0000, 0x21, 345);
      auto d = dispatch(devices::shinasystem::kDef_USM_300ZB, 0x0400, 1, r.span());
      check(approx(r_float(d, "illuminance"), 345.0f), "USM-300ZB stays unscaled (345)"); }
}

void test_attr_map_and_write_multiplier() {
    std::printf("data-driven attribute decoder and write multiplier\n");
    static constexpr generic::ZclWriteLookup kOnOff[] = { {"OFF", 0}, {"ON", 1} };
    static constexpr generic::ZclAttrRow kRows[] = {
        { 0x0340, "vpd", 100 },
        { 0x0020, "overheating", 1, kOnOff, 2 },
        { 0x0021, "flag", 1, nullptr, 0, generic::kZclAttrFlagBool },
        { 0x0022, "plain" },
    };
    static constexpr generic::ZclAttrMap kMap{ kRows, 4 };
    static constexpr FzConverter kFz = generic::zcl_attr_fz("msTemperatureMeasurement", &kMap);
    static const FzConverter* const kFzList[] = { &kFz };
    PreparedDefinition def{};
    def.from_zigbee = kFzList; def.from_zigbee_count = 1;
    Report r; r.u16(0x0340, 0x29, 0xFF38 /* -200 */).u8(0x0020, 0x10, 1).u8(0x0021, 0x20, 0).u16(0x0022, 0x21, 1234);
    auto d = dispatch(def, 0x0402, 1, r.span());
    check(approx(r_float(d, "vpd"), -2.0f), "s16 -200 / 100 = -2.00");
    check(r_str(d, "overheating", "ON"), "bool 1 -> ON via lookup");
    check(r_bool(d, "flag", false), "u8 0 -> false");
    check(approx(r_float(d, "plain"), 1234.0f), "plain value passes through");

    // Manufacturer-gated map ignores frames without the code.
    static constexpr generic::ZclAttrMap kGated{ kRows, 4, 0x1286 };
    static constexpr FzConverter kFzG = generic::zcl_attr_fz(nullptr, &kGated);
    static const FzConverter* const kFzListG[] = { &kFzG };
    PreparedDefinition g{};
    g.from_zigbee = kFzListG; g.from_zigbee_count = 1;
    auto dn = dispatch(g, 0xFC11, 1, r.span());
    check(r_find(dn, "plain") == nullptr, "no manufacturer code -> ignored");
    Report rm(0x1286); rm.u16(0x0022, 0x21, 77);
    auto dm = dispatch(g, 0xFC11, 1, rm.span());
    check(approx(r_float(dm, "plain"), 77.0f), "matching manufacturer code -> decoded");

    // Write multiplier: z2m `scale: 10` writes value * 10.
    static constexpr generic::ZclWriteSpec kSpec{ "calib", 0x8001, 0x29, 0x128B, nullptr, 0, 0, 10 };
    static constexpr TzConverter kTz = generic::zcl_write_tz("nodonIrExtender", 0xFC82, &kSpec);
    static const TzConverter* const kTzList[] = { &kTz };
    PreparedDefinition w{};
    w.to_zigbee = kTzList; w.to_zigbee_count = 1;
    auto e = encode(w, "calib", num(-1.5));
    check(e.ok && e.frame.size() == 10, "manufacturer-specific write frame");
    if (e.ok && e.frame.size() == 10) {
        check(e.frame[0] == 0x14 && e.frame[1] == 0x8B && e.frame[2] == 0x12, "fc + manu code");
        check(e.frame[5] == 0x01 && e.frame[6] == 0x80 && e.frame[7] == 0x29, "attr 0x8001 int16");
        check(e.frame[8] == 0xF1 && e.frame[9] == 0xFF, "-1.5 * 10 = -15 on the wire");
    }
}


void test_zosung_learn_stop() {
    std::printf("zosung learn_ir_code OFF stops learning\n");
    const auto& def = devices::wmun::kDef_ZS05;
    auto body = [](const Encoded& e) {
        return e.frame.size() > 4 ? std::string(e.frame.begin() + 4, e.frame.end()) : std::string();
    };
    auto on  = encode(def, "learn_ir_code", str("ON"));
    auto off = encode(def, "learn_ir_code", str("OFF"));
    auto f   = encode(def, "learn_ir_code", boolean(false));
    check(on.ok && body(on) == "{\"study\":0}", "ON starts learning (study 0)");
    check(off.ok && body(off) == "{\"study\":1}", "OFF stops learning (study 1)");
    check(f.ok && body(f) == "{\"study\":1}", "false stops learning (study 1)");
}

void test_tuya_covers() {
    std::printf("Tuya covers: motor_direction, cover_12/13/14, WSER40, cover_with_1_switch\n");
    using namespace devices::tuya;
    RuntimeContext ctx{};
    // #13207: DP8 motor_steering -> motor_direction {normal, reversed}.
    for (const PreparedDefinition* d : { &kDef_TS0601_cover_5, &kDef_TS0601_cover_5_uqfph8ah,
                                         &kDef_TS0601_cover_5_waa352qv, &kDef_TS0601_cover_switch_2,
                                         &kDef_TS0601_cover_with_1_switch, &kDef_TS0601_cover_with_2_switch }) {
        FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{};
        check(dp_enum(*d, 8, 1, ctx, o), d->model);
        check(str_is(o, "motor_direction", "reversed"), "DP8 1 -> motor_direction reversed");
        check(o.find("motor_steering") == nullptr, "no motor_steering any more");
        check(has_expose(*d, "motor_direction") && !has_expose(*d, "motor_steering"), "motor_direction exposed");
        auto e = encode(*d, "motor_direction", str("normal"));
        check(e.ok, "motor_direction writable");
    }
    check(has_manu(kDef_TS0601_cover_5, "_TZE284_pxwixtky"), "cover_5 + _TZE284_pxwixtky (#13261)");
    check(has_manu(kDef_TS0601_cover_5, "_TZE204_p6vz3wzt"), "cover_5 lists _TZE204_p6vz3wzt");
    // _TZE284_waa352qv reports DP1 in another order.
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_enum(kDef_TS0601_cover_5_waa352qv, 1, 0, ctx, o);
      check(str_is(o, "state", "STOP"), "waa352qv DP1 0 = STOP"); }
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_enum(kDef_TS0601_cover_5, 1, 0, ctx, o);
      check(str_is(o, "state", "OPEN"), "cover_5 DP1 0 = OPEN"); }
    check(has_expose(kDef_TS0601_cover_5_uqfph8ah, "quick_calibration") &&
          !has_expose(kDef_TS0601_cover_5_uqfph8ah, "child_lock"), "BSEED variant exposes quick_calibration");
    // _TZE200_jhkttplm is a curtain switch (DP1 cover action), not a contact sensor.
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_enum(kDef_TS0601_cover_with_1_switch, 1, 2, ctx, o);
      check(str_is(o, "state", "CLOSE") && o.find("contact") == nullptr, "jhkttplm DP1 is the cover action"); }
    // TS0601_cover_12 family: motor_state with stopped; variant-only datapoints.
    for (const PreparedDefinition* d : { &kDef_TZE200_mlglxwp3, &kDef_TS0601_cover_13, &kDef_TS0601_cover_14 }) {
        FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{};
        dp_enum(*d, 7, 2, ctx, o);
        check(str_is(o, "motor_state", "stopped") && o.find("work_state") == nullptr, "DP7 motor_state stopped");
    }
    check(std::strcmp(kDef_TZE200_mlglxwp3.model, "TS0601_cover_12") == 0, "mlglxwp3 is TS0601_cover_12");
    check(has_manu(kDef_TS0601_cover_14, "_TZE284_a0hirjnh"), "cover_14 fingerprint (#13295)");
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_num(kDef_TS0601_cover_14, 19, 40, ctx, o);
      check(approx(float_of(o, "favorite_position"), 40.f), "cover_14 DP19 favorite_position"); }
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_bool(kDef_TS0601_cover_13, 6, true, ctx, o);
      check(bool_is(o, "auto_power", true), "cover_13 DP6 auto_power boolean"); }
    // WSER40 off the legacy layout; cover_2 + ZMS1-TYZ manufacturers.
    check(!has_manu(kDefTS0601_cover, "_TZE200_pk0sfzvr") && has_manu(kDef_WSER40, "_TZE200_pk0sfzvr"), "pk0sfzvr -> WSER40");
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_num(kDef_WSER40, 103, 55, ctx, o);
      check(approx(float_of(o, "position"), 55.f), "WSER40 DP103 position"); }
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_enum(kDef_WSER40, 1, 1, ctx, o);
      check(str_is(o, "state", "CLOSE"), "WSER40 DP1 1 = CLOSE"); }
    check(has_manu(kDefTS0601_cover, "_TZE200_fu14oapz"), "TS0601_cover_2 + _TZE200_fu14oapz (#13208)");
    check(has_manu(kDefTS0601_cover, "_TZE284_zuq5xxib"), "ZMS1-TYZ + _TZE284_zuq5xxib (#13222)");
}

void test_tuya_thermostats_meters() {
    std::printf("Tuya heat meter, fan, ZHT-002, Tervix, ZS-SR-EUC, ZN-USC1U-HT\n");
    using namespace devices::tuya;
    RuntimeContext ctx{};
    // #13184: DP7 is the metering switch, DP8 the cumulative heat.
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_bool(kDef_TS0601_heat_meter, 7, true, ctx, o);
      check(bool_is(o, "prepayment_switch", true) && o.find("cumulative_heat") == nullptr, "DP7 prepayment_switch"); }
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_num(kDef_TS0601_heat_meter, 8, 12345, ctx, o);
      check(approx(float_of(o, "cumulative_heat"), 123.45f), "DP8 cumulative_heat /100"); }
    { const std::uint8_t b[] = {0,0,0,0, 0,0,0x30,0x39};   // bytes 4..7 = 12345 -> 12.345 m3
      FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_raw(kDef_TS0601_heat_meter, 2, b, ctx, o);
      check(approx(float_of(o, "monthly_water_consumption"), 12.345f, 0.001f), "DP2 waterConsumption bytes 4..7 / 1000"); }
    { const std::uint8_t b[] = {0,0,0x04,0xD2};             // 1234 -> 1.234 m3/h
      FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_raw(kDef_TS0601_heat_meter, 19, b, ctx, o);
      check(approx(float_of(o, "instantaneous_flow_rate"), 1.234f, 0.001f), "DP19 flow rate / 1000"); }
    { const std::uint8_t b[] = {0x05};                      // bits 0 + 2
      FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; run_dp(kDef_TS0601_heat_meter, {5, 0x05, std::span<const std::uint8_t>(b, 1)}, ctx, o);
      check(str_is(o, "fault", "battery_alarm, cover_alarm"), "DP5 fault names joined with \", \""); }
    { const std::uint8_t b[] = {0x00};
      FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; run_dp(kDef_TS0601_heat_meter, {5, 0x05, std::span<const std::uint8_t>(b, 1)}, ctx, o);
      check(str_is(o, "fault", "OK"), "DP5 zero fault -> OK"); }
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_num(kDef_TS0601_heat_meter, 24, 360, ctx, o);
      check(approx(float_of(o, "voltage"), 3600.f), "DP24 voltage x10"); }
    // #13151: fan speed key.
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_enum(kDef_TS0601_fan_5_levels_and_light_switch, 3, 2, ctx, o);
      check(str_is(o, "speed", "3") && o.find("fan_speed") == nullptr, "DP3 speed '3'"); }
    check(has_manu(kDef_TS0601_fan_5_levels_and_light_switch, "_TZE204_lawxy9e2"), "fan lists _TZE204_lawxy9e2");
    // ZHT-002: DP47 running_state, DP1 system_mode next to state.
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_enum(kDef_ZHT_002, 47, 1, ctx, o);
      check(str_is(o, "running_state", "heat") && o.find("valve_state") == nullptr, "ZHT-002 DP47 running_state heat"); }
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_bool(kDef_ZHT_002, 1, false, ctx, o);
      check(str_is(o, "system_mode", "off") && bool_is(o, "state", false), "ZHT-002 DP1 -> state + system_mode off"); }
    // #13329: Tervix DP1 is a boolean system_mode.
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_bool(kDef_Tervix_6kijc7nd, 1, true, ctx, o);
      check(str_is(o, "system_mode", "heat"), "Tervix DP1 true -> heat"); }
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_num(kDef_Tervix_6kijc7nd, 58, 2, ctx, o);
      check(str_is(o, "run_mode", "cool_mode"), "Tervix DP58 numeric lookup"); }
    { auto e = encode(kDef_Tervix_6kijc7nd, "system_mode", str("heat"));
      check(e.ok, "Tervix system_mode writable"); }
    // Moes ZS-SR-EUC / Zemismart ZN-USC1U-HT: motor_direction, overshoot clamp.
    for (const PreparedDefinition* d : { &devices::moes::kDef_ZS_SR_EUC_cover, &devices::zemismart::kDef_ZN_USC1U_HT }) {
        FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_enum(*d, 8, 1, ctx, o);
        check(str_is(o, "motor_direction", "reversed"), "DP8 motor_direction reversed");
    }
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_num(devices::moes::kDef_ZS_SR_EUC_cover, 2, 254, ctx, o);
      check(approx(float_of(o, "position"), 0.f), "ZS-SR-EUC 254 -> 0 (closed overshoot)"); }
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_num(devices::moes::kDef_ZS_SR_EUC_cover, 2, 102, ctx, o);
      check(approx(float_of(o, "position"), 100.f), "ZS-SR-EUC 102 -> 100 (open overshoot)"); }
}

// IAS Zone Status Change Notification (cmd 0x00, cluster-specific, server->client).
std::vector<std::uint8_t> ias_notif(std::uint16_t status) {
    return {0x09, 0x10, 0x00, std::uint8_t(status & 0xFF), std::uint8_t(status >> 8), 0x00, 0x01, 0x00, 0x00};
}

void test_misc_fixes() {
    std::printf("JY-GZ-01AQ smoke, MOT-C1Z temperature, Yali keypad lock, SDM02 phases, ZM25RX, detects\n");
    RuntimeContext ctx{};
    // #13338: smoke via IAS zone.
    { auto f = ias_notif(0x0001);
      auto d = dispatch(devices::lumi::kDefJYGZ01AQ, 0x0500, 1, std::span<const std::uint8_t>(f.data(), f.size()));
      check(r_bool(d, "smoke", true), "JY-GZ-01AQ IAS bit0 -> smoke"); }
    check(has_expose(devices::lumi::kDefJYGZ01AQ, "smoke"), "JY-GZ-01AQ exposes smoke");
    // #13136: device temperature on endpoint 2.
    { Report r; r.u16(0x0000, 0x29, 23);
      auto d = dispatch(devices::profalux::kDef_MOT_C1ZxxC_F, 0x0002, 2, r.span());
      check(approx(r_float(d, "device_temperature"), 23.f), "MOT-C1Z device_temperature 23"); }
    // #13247: keypad lockout decode + write.
    { Report r; r.u8(0x0001, 0x30, 1);
      auto d = dispatch(devices::purmo::kDef_Yali_Parada_Plus, 0x0204, 1, r.span());
      check(r_str(d, "keypad_lockout", "lock1"), "Yali keypad_lockout lock1"); }
    { auto e = encode(devices::purmo::kDef_Yali_Parada_Plus, "keypad_lockout", str("lock2"));
      check(e.ok && e.cluster == 0x0204 && e.frame.size() == 7 && e.frame[3] == 0x01 && e.frame[5] == 0x30 && e.frame[6] == 2,
            "Yali keypad_lockout write enum8 2"); }
    // #13115: per-phase energy exposed.
    check(has_expose(devices::bituo_technik::kDef_SDM02_U01, "energy_phase_a") &&
          has_expose(devices::bituo_technik::kDef_SDM02_U01, "produced_energy_phase_b"), "SDM02-U01 phase energy exposed");
    // #13293: ZM25RX motor_state stopped; DP1 action; motor_direction 'reversed'.
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_enum(devices::zemismart::kDef_ZM25RX_08_30, 7, 2, ctx, o);
      check(str_is(o, "motor_state", "stopped"), "ZM25RX DP7 stopped"); }
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_enum(devices::zemismart::kDef_ZM25RX_08_30, 5, 1, ctx, o);
      check(str_is(o, "motor_direction", "reversed"), "ZM25RX DP5 reversed (was 'reverse')"); }
    { auto e = encode(devices::zemismart::kDef_ZM25RX_08_30, "state", str("CLOSE"));
      check(e.ok, "ZM25RX state writable"); }
    // Detects.
    check(has_manu(devices::zemismart::kDef_ZMS_206US_4, "_TZE28C1000000_pmbxyf97"), "ZMS-206US-4 + pmbxyf97 (#13241)");
    // By z2m v26.133.0 z98viqa6 has its own SFD02-Z_2 datapoint layout (R10).
    check(has_manu(devices::moes::kDef_SFD02_Z_2, "_TZE284_z98viqa6") &&
          !has_manu(devices::moes::kDef_SFD02_Z, "_TZE284_z98viqa6"), "SFD02-Z_2 + z98viqa6 (#13280)");
    check(has_model(devices::philips::kDef_D929004610402, "929004610603"), "929004610402 + 929004610603 (#13313)");
}

// The registries the new devices land in, plus the ones whose definitions
// claim the same zigbeeModels (generic TS0001 / TS0202 / TLSR82xx), in the
// adapter's order: vendor registries first, tier E last.
const std::vector<const PreparedDefinition*>& registries() {
    static std::vector<const PreparedDefinition*> reg;
    if (!reg.empty()) return reg;
    auto add = [&](const PreparedDefinition* const* r, std::size_t n) { reg.insert(reg.end(), r, r + n); };
    add(devices::tuya::kTuyaRegistry, devices::tuya::kTuyaRegistryCount);
    add(devices::immax::kImmaxRegistry, devices::immax::kImmaxRegistryCount);
    add(devices::qa::kQaRegistry, devices::qa::kQaRegistryCount);
    add(devices::owon::kOwonRegistry, devices::owon::kOwonRegistryCount);
    add(devices::candeo::kCandeoRegistry, devices::candeo::kCandeoRegistryCount);
    add(devices::sonoff::kSonoffRegistry, devices::sonoff::kSonoffRegistryCount);
    add(devices::lumi::kLumiRegistry, devices::lumi::kLumiRegistryCount);
    add(devices::zemismart::kZemismartRegistry, devices::zemismart::kZemismartRegistryCount);
    add(devices::legrand::kLegrandRegistry, devices::legrand::kLegrandRegistryCount);
    add(devices::sinope::kSinopeRegistry, devices::sinope::kSinopeRegistryCount);
    add(devices::philips::kPhilipsRegistry, devices::philips::kPhilipsRegistryCount);
    add(devices::moes::kMoesRegistry, devices::moes::kMoesRegistryCount);
    add(devices::lincukoo::kLincukooRegistry, devices::lincukoo::kLincukooRegistryCount);
    add(devices::efekta::kEfektaRegistry, devices::efekta::kEfektaRegistryCount);
    add(devices::ledvance::kLedvanceRegistry, devices::ledvance::kLedvanceRegistryCount);
    add(devices::schneider::kSchneiderRegistry, devices::schneider::kSchneiderRegistryCount);
    add(devices::third_reality::kThirdRealityRegistry, devices::third_reality::kThirdRealityRegistryCount);
    add(devices::develco::kDevelcoRegistry, devices::develco::kDevelcoRegistryCount);
    add(devices::namron::kNamronRegistry, devices::namron::kNamronRegistryCount);
    for (std::size_t i = 0; i < devices::tier_e::kTierERegistriesCount; ++i)
        add(devices::tier_e::kTierERegistries[i].reg, devices::tier_e::kTierERegistries[i].count);
    return reg;
}
struct Want { const char* zm; const char* manu; const char* model; };
void resolves(std::span<const PreparedDefinition* const> all, const Want& w) {
    const PreparedDefinition* d = find_definition(w.zm, w.manu, all);
    if (!d || std::strcmp(d->model, w.model) != 0) {
        std::printf("  %s/%s -> %s (want %s)\n", w.zm, w.manu, d ? d->model : "none", w.model);
        check(false, "new device resolves");
    }
}

// New devices: resolved through the same registries the adapter walks
// (Tuya, Immax, QA and the tier-E vendors), then one datapoint each where
// the mapping is not a plain numeric.
void test_new_devices() {
    std::printf("New devices resolve; ZY-N1, wsek35um, ZSD20, QADZ1LR decode\n");
    const auto& reg = registries();
    const std::span<const PreparedDefinition* const> all(reg.data(), reg.size());
    const Want wants[] = {
        {"TS0601", "_TZE284_1oft6qso", "CH8Z"},
        {"TS0601", "_TZE284_16m4bgsv", "1443ZK"},
        {"TS011F", "_TZ3218_fv20refe", "ZOT60"},
        {"TS0601", "_TZE284_zeeqkb0p", "ZSD20"},
        {"TS0601", "_TZE284_rhocfd6y", "07519L"},
        {"TS0601", "_TZE200_4jvmbiph", "MG-AU03"},
        {"TS0601", "_TZE200_lq0ffndf", "MG-GPO02Z"},
        {"TS0601", "_TZE284_mexuq6lm", "MW836P"},
        {"TS0601", "_TZE28C1000000_brx4eku5", "QADZ1LR"},
        {"TS0601", "_TZE204_eaasry7v", "AE-5503-S-H-ZIGBEE"},
        {"TS0601", "_TZE284_5qfrnbqs", "CTL-Mini-DTP-TYZ/AC"},
        {"TS0202", "_TZD200_sjjp9bti", "HS208Z"},
        {"HS208Z", "HYSYIOT", "HS208Z"},
        {"TS0601", "_TZE20C_tjz9ad5g", "MG-BJQ002"},
        {"TS0601", "_TZE284_rfpyqax9", "Pro Line X10"},
        {"TS0601", "_TZE20C1000000_p3g8xiug", "TS0601_3ch_bidirectional_meter"},
        {"TS0601", "_TZE204_dak2k10o", "TS0601_air_quality_sensor_2"},
        {"TS0601", "_TZE204_pxbjch8m", "TS0601_cover_with_1_switch_limited"},
        {"TS0601", "_TZE204_wsek35um", "TS0601_wsek35um"},
        {"TS0601", "_TZE284_grxx6qek", "_TZE284_grxx6qek"},
        {"TS0601", "_TZE20C_ycab9txf", "ZAS-01P"},
        {"ZG-308Z", "HOBEIAN", "ZG-308Z"},
        {"TS0601", "_TZE204_r6kfl9ta", "ZY-N1"},
        {"TS0601", "_TZE204_6ewjlefg", "BVRF-L001"},
    };
    for (const Want& w : wants) {
        resolves(all, w);
    }
    RuntimeContext ctx{};
    // ZY-N1: DP101 is noise_state, and noise_detected for 0/2/3.
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_enum(devices::tuya::kDef_ZY_N1, 101, 2, ctx, o);
      check(str_is(o, "noise_state", "noise_2min") && bool_is(o, "noise_detected", true), "ZY-N1 DP101 2 -> noise_2min, detected"); }
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_enum(devices::tuya::kDef_ZY_N1, 101, 1, ctx, o);
      check(str_is(o, "noise_state", "no_noise") && bool_is(o, "noise_detected", false), "ZY-N1 DP101 1 -> no_noise"); }
    // ZY-N1: DP2 (frequency, always 0) and DP12 (battery on a USB device) are
    // claimed but publish nothing, so they never surface as raw dp_2 / dp_12,
    // and a dp_2 / dp_12 row left from before counts as stale.
    for (const std::uint8_t dp : {std::uint8_t{2}, std::uint8_t{12}}) {
        FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{};
        check(dp_num(devices::tuya::kDef_ZY_N1, dp, 0, ctx, o) && o.count == 0, "ZY-N1 DP2/DP12 claimed, nothing published");
        check(tuya::definition_decodes_dp(devices::tuya::kDef_ZY_N1, dp), "ZY-N1 DP2/DP12 known to the def");
    }
    // wsek35um: mode Off reads as a 5 degree setpoint; other modes leave it alone.
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_num(devices::tuya::kDef_TS0601_wsek35um, 2, 0, ctx, o);
      check(str_is(o, "mode", "Off") && approx(float_of(o, "current_heating_setpoint"), 5.f), "wsek35um DP2 Off -> setpoint 5"); }
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_num(devices::tuya::kDef_TS0601_wsek35um, 2, 3, ctx, o);
      check(str_is(o, "mode", "Day") && o.find("current_heating_setpoint") == nullptr, "wsek35um DP2 Day -> no setpoint"); }
    // ZSD20: zero fault bitmap reads "No faults".
    { const std::uint8_t b[] = {0x00};
      FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; run_dp(devices::avatto::kDef_ZSD20, {11, 0x05, std::span<const std::uint8_t>(b, 1)}, ctx, o);
      check(str_is(o, "fault", "No faults"), "ZSD20 DP11 0 -> No faults"); }
    // QADZ1LR: brightness 0..1000 on the wire, 0..254 exposed.
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_num(devices::qa::kDef_QADZ1LR, 2, 1000, ctx, o);
      check(approx(float_of(o, "brightness"), 254.f, 0.5f), "QADZ1LR DP2 1000 -> 254"); }
}

// New ZCL devices: fingerprints, and the converters that are not stock.
void test_new_zcl_devices() {
    std::printf("New ZCL devices resolve; alerts, IAS, custom attributes, endpoint routing\n");
    const auto& reg = registries();
    const std::span<const PreparedDefinition* const> all(reg.data(), reg.size());
    const Want wants[] = {
        {"OCP305", "OWON", "OPS305"}, {"OCP_305", "OWON", "OPS305"}, {"WLS316", "OWON", "WLS316"},
        {"PB206", "OWON", "PB206"}, {"WSP406-UK", "OWON", "WSP406"},
        {"TLSR82xx", "Aubor", "allesin_cover"},
        {"Glydea 2 Ultra WF Curtain", "Somfy", "1246595"},
        {"openlumi.gw_router.dgnwg05lm", "OpenLumi", "LR-DGNWG05LM"},
        {"openlumi.gw_router.zhwg11lm", "OpenLumi", "LR-ZHWG11LM"},
        {"openlumi.gw_router.jn5169", "OpenLumi", "GWRJN5169"},
        {"C-ZB-SSFS", "Candeo", "C-ZB-SSFS"},
        {"SNZT-03P", "SONOFF", "SNZT-03P"}, {"SNZT-04P", "SONOFF", "SNZT-04P"},
        {"lumi.light.acn037", "Aqara", "GDSD12LM"},
        {"100042838900 ", "Atlantic", "100042838900"},
        {"100052992700", "Atlantic", "100052992400"},
        {"100052994300", "Atlantic", "100052994200"},
        {"CK-TLSR8258-L5PI-01(7009)", "eWeLink", "CK-TLSR8258-L5PI-01(7009)"},
        {"TS0001", "_TZ3000_w5s3mbyn", "KES-606US-L1"},
        {"ZG-303Z-z", "HOBEIAN", "ZG-303Z-z"},
        {"Hospitality on off plug", "Legrand", "WNP10"},
        {"OTH3600-GA-ZB", "Ouellet", "OTH3600-GA-ZB"},
        {"leakSMART Water Sensor V2", "Waxman", "8840100H"},
        {"TS0225", "_TZ3210_eep3fewj", "TS0225_EKAZA"},
        {"929004320801", "Signify Netherlands B.V.", "929004320801"},
    };
    for (const Want& w : wants) resolves(all, w);

    // Waxman leakSMART: alertsNotification lists the active alerts.
    auto alerts = [](std::initializer_list<std::uint8_t> body) {
        std::vector<std::uint8_t> f{0x09, 0x10, 0x01};
        f.insert(f.end(), body);
        return dispatch(devices::waxman::kDef_D8840100H, 0x0B02, 1, std::span<const std::uint8_t>(f.data(), f.size()));
    };
    { auto d = alerts({0x01, 0x82, 0x11, 0x00});
      check(r_bool(d, "battery_low", true) && r_bool(d, "water_leak", false), "leakSMART 0x1182 -> battery_low only"); }
    { auto d = alerts({0x01, 0x05, 0x12, 0x00});
      check(r_bool(d, "water_leak", true) && r_bool(d, "battery_low", false), "leakSMART unknown present alert -> water_leak"); }
    { auto d = alerts({0x01, 0x05, 0x02, 0x00});
      check(r_bool(d, "water_leak", false), "leakSMART recovered alert -> dry"); }
    { auto d = alerts({0x00});
      check(r_bool(d, "water_leak", false) && r_bool(d, "battery_low", false), "leakSMART empty list clears"); }
    // Owon PB206: SOS on zone-status bit 0.
    { auto f = ias_notif(0x0001);
      auto d = dispatch(devices::owon::kDef_PB206, 0x0500, 1, std::span<const std::uint8_t>(f.data(), f.size()));
      check(r_bool(d, "sos", true), "PB206 bit 0 -> sos"); }
    // SNZT-04P: contact from the zone, tamper only from 0xFC11 0x2000.
    { auto f = ias_notif(0x0005);
      auto d = dispatch(devices::sonoff::kDef_SNZT_04P, 0x0500, 1, std::span<const std::uint8_t>(f.data(), f.size()));
      check(r_bool(d, "contact", false) && r_find(d, "tamper") == nullptr, "SNZT-04P zone: contact only, no tamper"); }
    { Report r; r.u8(0x2000, 0x20, 1);
      auto d = dispatch(devices::sonoff::kDef_SNZT_04P, 0xFC11, 1, r.span());
      check(r_bool(d, "tamper", true), "SNZT-04P 0xFC11 0x2000 -> tamper"); }
    // SNZT-03P: hold time under 0x0010 or 0x3C00; offset written as int16 on 0xFC11.
    { Report r; r.u16(0x0010, 0x21, 30);
      auto d = dispatch(devices::sonoff::kDef_SNZT_03P, 0x0406, 1, r.span());
      check(approx(r_float(d, "pir_occupied_to_unoccupied_delay"), 30.f), "SNZT-03P 0x0010 -> 30 s"); }
    { Report r; r.u16(0x3C00, 0x21, 45);
      auto d = dispatch(devices::sonoff::kDef_SNZT_03P, 0x0406, 1, r.span());
      check(approx(r_float(d, "pir_occupied_to_unoccupied_delay"), 45.f), "SNZT-03P 0x3C00 -> 45 s"); }
    { auto e = encode(devices::sonoff::kDef_SNZT_03P, "illumination_compensation_offset", num(-100));
      check(e.ok && e.cluster == 0xFC11 && e.frame.size() >= 2 &&
            e.frame[e.frame.size() - 2] == 0x9C && e.frame[e.frame.size() - 1] == 0xFF, "SNZT-03P offset -100 -> int16"); }
    // Candeo C-ZB-SSFS: 0x8002 / 0x8000 on genOnOff, current / 1000.
    { Report r; r.u8(0x8002, 0x30, 2).u8(0x8000, 0x10, 1);
      auto d = dispatch(devices::candeo::kDef_C_ZB_SSFS, 0x0006, 1, r.span());
      check(r_str(d, "power_on_behavior", "previous") && r_bool(d, "child_lock", true), "C-ZB-SSFS POB previous + child_lock"); }
    { Report r; r.u16(0x0508, 0x21, 1500);
      auto d = dispatch(devices::candeo::kDef_C_ZB_SSFS, 0x0B04, 1, r.span());
      check(approx(r_float(d, "current"), 1.5f), "C-ZB-SSFS current / 1000"); }
    { auto e = encode(devices::candeo::kDef_C_ZB_SSFS, "child_lock", str("LOCK"));
      check(e.ok && e.cluster == 0x0006 && e.frame.size() >= 2 &&
            e.frame[e.frame.size() - 2] == 0x10 && e.frame[e.frame.size() - 1] == 1, "C-ZB-SSFS child_lock LOCK -> bool 1"); }
    // Atlantic: energy in Wh; Nirvana+ UI writes go to endpoint 230.
    { Report r; r.u32(0x0000, 0x23, 12345);
      auto d = dispatch(devices::atlantic::kDef_D100042838900, 0x0702, 1, r.span());
      check(approx(r_float(d, "energy"), 12.345f, 0.001f), "Equateur 5 energy Wh -> kWh"); }
    { auto e = encode(devices::atlantic::kDef_D100052992400, "keypad_lockout", str("lock1"));
      check(e.ok && e.cluster == 0x0204 && e.ep == 230, "Nirvana+ keypad_lockout -> endpoint 230"); }
    // ZG-303Z-z: endpoint 1 humidity is air, endpoint 2 is soil.
    { Report r; r.u16(0x0000, 0x21, 4550);
      auto d1 = dispatch(devices::zigbeetlc::kDef_ZG_303Z_z, 0x0405, 1, r.span());
      auto d2 = dispatch(devices::zigbeetlc::kDef_ZG_303Z_z, 0x0405, 2, r.span());
      check(approx(r_float(d1, "humidity"), 45.5f) && r_find(d1, "soil_moisture") == nullptr &&
            approx(r_float(d2, "soil_moisture"), 45.5f) && r_find(d2, "humidity") == nullptr, "ZG-303Z-z humidity by endpoint"); }
    // ZigbeeTLc calibration is written in hundredths (z2m scale 100).
    { auto e = encode(devices::zigbeetlc::kDef_ZG_303Z_z, "temperature_calibration", num(1.5));
      check(e.ok && e.frame.size() >= 2 && e.frame[e.frame.size() - 2] == 150 && e.frame[e.frame.size() - 1] == 0,
            "ZigbeeTLc temperature_calibration 1.5 -> 150"); }
    // WNP10: genBinaryInput presentValue is the relay state.
    { Report r; r.u8(0x0055, 0x10, 1);
      auto d = dispatch(devices::legrand::kDef_WNP10, 0x000F, 1, r.span());
      check(r_bool(d, "state", true), "WNP10 binary input -> state"); }
    // OTH3600-GA-ZB: running_state from the heating demand.
    { Report r; r.u8(0x0008, 0x20, 35);
      auto d = dispatch(devices::sinope::kDef_OTH3600_GA_ZB, 0x0201, 1, r.span());
      check(r_str(d, "running_state", "heat") && approx(r_float(d, "pi_heating_demand"), 35.f), "OTH3600 demand 35 -> heat"); }
    { Report r; r.u8(0x0008, 0x20, 5);
      auto d = dispatch(devices::sinope::kDef_OTH3600_GA_ZB, 0x0201, 1, r.span());
      check(r_str(d, "running_state", "idle"), "OTH3600 demand 5 -> idle"); }
    // Ekaza TS0225: datapoint 104 illuminance.
    { RuntimeContext ctx{}; FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{};
      dp_num(devices::ekaza::kDef_TS0225_EKAZA, 104, 321, ctx, o);
      check(approx(float_of(o, "illuminance"), 321.f), "TS0225_EKAZA DP104 illuminance"); }
}

// Detects: new fingerprints on existing families, and the generated stubs
// they would have landed on, graduated.
void test_detects_and_graduations() {
    std::printf("Detects onto existing families; Moes / CK-BL702 / Festavia / Efekta graduations\n");
    const auto& reg = registries();
    const std::span<const PreparedDefinition* const> all(reg.data(), reg.size());
    const Want wants[] = {
        {"TS0601", "_TZE204_58of2pfn", "TS0601_switch_4_gang_1"},
        {"TS0601", "_TZE284_znkkcauq", "TS0601_switch_6_gang"},
        {"TS0601", "_TZE204_lyqazpe6", "TOQCB2-80"}, {"TS0601", "_TZE284_lyqazpe6", "TOQCB2-80"},
        {"TS0601", "_TZE28C1000000_rzdkn5rx", "TS0601_multifunction_switch"},
        {"TS0601", "_TZE284_sndkanfr", "SZLMR10"},
        {"TS0601", "_TZE284_uenof8jd", "SFL02-Z-2"}, {"TS0601", "_TZE200_hktk6hze", "SFL02-Z-2"},
        {"TS0601", "JM720ES-EF-3.0", "ZC-HM"}, {"TS0601", "_TZE200_rjxqso4a", "ZC-HM"},
        {"TS0601", "_TZE2841000000_u68q868h", "FWJZCEH18A001"},
        {"CK-BL702-AL-02(7008)-1", "_TZ3210_any", "CK-BL702-AL-01(7008_Z102LG01-1)"},
        {"LXC015", "Signify Netherlands B.V.", "929003535301"}, {"LCX016", "Signify Netherlands B.V.", "929003535301"},
        {"EFEKTA_eTH_POW_E_WT", "EfektaLab", "EFEKTA_eTH_POW"},
        {"EFEKTA_ePST_POW_V2_E", "EfektaLab", "EFEKTA_ePST_POW_V2"},
    };
    for (const Want& w : wants) resolves(all, w);

    RuntimeContext ctx{};
    // SFL02-Z-2: scene datapoints carry a static action; words for 103 / 104.
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_enum(devices::moes::kDef_SFL02_Z_2_dp, 1, 0, ctx, o);
      check(str_is(o, "action", "scene_1"), "SFL02-Z-2 DP1 -> action scene_1"); }
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_enum(devices::moes::kDef_SFL02_Z_2_dp, 104, 2, ctx, o);
      check(str_is(o, "vibration_mode", "Gear 2"), "SFL02-Z-2 DP104 -> Gear 2"); }
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_bool(devices::moes::kDef_SFL02_Z_2_dp, 25, true, ctx, o);
      check(bool_is(o, "state_l2", true), "SFL02-Z-2 DP25 -> state_l2"); }
    // ZC-HM: trueFalse0 alarm.
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_enum(devices::moes::kDef_ZC_HM_dp, 1, 0, ctx, o);
      check(bool_is(o, "carbon_monoxide", true), "ZC-HM DP1 0 -> alarm"); }
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_enum(devices::moes::kDef_ZC_HM_dp, 1, 1, ctx, o);
      check(bool_is(o, "carbon_monoxide", false), "ZC-HM DP1 1 -> clear"); }
    // FWJZCEH18A001: a Tuya datapoint motor, not closuresWindowCovering.
    { FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{}; dp_enum(devices::moes::kDef_FWJZCEH18A001_dp, 11, 1, ctx, o);
      check(str_is(o, "motor_direction", "reversed"), "FWJZCEH18A001 DP11 -> reversed"); }
    { auto e = encode(devices::moes::kDef_FWJZCEH18A001_dp, "position", num(40));
      check(e.ok && e.cluster == 0xEF00, "FWJZCEH18A001 position -> Tuya datapoint"); }
    // CK-BL702: brightness as moveToLevel (z2m moveToLevelWithOnOffDisable).
    { auto e = encode(devices::tuya::kDef_CK_BL702_AL_01_Z102, "brightness", [] { Value v{}; v.type = ValueType::Uint; v.u = 128; return v; }());
      check(e.ok && e.cluster == 0x0008 && e.frame.size() > 2 && e.frame[2] == 0x00, "CK-BL702 brightness -> moveToLevel"); }
    // Efekta additions.
    { Report r; r.u8(0x0020, 0x10, 1);
      auto d = dispatch(devices::efekta::kDefEfekta_PST_V1, 0x0403, 1, r.span());
      check(r_str(d, "overheating", "TRUE"), "PST_V1 overheating TRUE"); }
    { Report r; r.u8(0x0020, 0x10, 0);
      auto d = dispatch(devices::efekta::kDefEfekta_PST_DUO_V1, 0x0403, 2, r.span());
      check(r_str(d, "overheating_2", "FALSE"), "PST_DUO_V1 endpoint 2 -> overheating_2"); }
    { Report r; r.u16(0x0341, 0x29, 1234).u16(0x0343, 0x29, 4567);
      auto d = dispatch(devices::efekta::kDefEfekta_TH_POW, 0x0402, 1, r.span());
      check(approx(r_float(d, "dew_point"), 12.34f, 0.01f) && approx(r_float(d, "air_enthalpy"), 45.67f, 0.01f), "TH_POW dew point / enthalpy"); }
    { Report r; r.u16(0x0340, 0x29, 85);
      auto d = dispatch(devices::efekta::kDefEfekta_eFlora, 0x0408, 1, r.span());
      check(approx(r_float(d, "vpd"), 0.85f, 0.01f), "eFlora vpd / 100"); }
}

// Pins, no fix: the window's _TZE2841000000_ / _TZE28C1000000_ twins whose
// base id an ez definition already lists resolve through the matcher's
// Pass 1b.
void test_twin_pins() {
    std::printf("Twin fingerprints resolve through Pass 1b (pins)\n");
    const auto& reg = registries();
    const std::span<const PreparedDefinition* const> all(reg.data(), reg.size());
    const char* twins[][2] = {
        {"_TZE28C1000000_v5xjyphj", "_TZE204_v5xjyphj"}, {"_TZE28C1000000_1youk3hj", "_TZE204_1youk3hj"},
        {"_TZE2841000000_n4ttsck2", "_TZE284_n4ttsck2"}, {"_TZE28C1000000_6fk3gewc", "_TZE204_6fk3gewc"},
        {"_TZE28C1000000_a2teqi5u", "_TZE284_a2teqi5u"}, {"_TZE2841000000_3mzb0sdz", "_TZE284_3mzb0sdz"},
        {"_TZE2841000000_6ycgarab", "_TZE284_6ycgarab"},
    };
    for (const auto& t : twins) {
        const PreparedDefinition* a = find_definition("TS0601", t[0], all);
        const PreparedDefinition* b = find_definition("TS0601", t[1], all);
        if (!a || !b || std::strcmp(a->model, b->model) != 0) {
            std::printf("  %s -> %s, %s -> %s\n", t[0], a ? a->model : "none", t[1], b ? b->model : "none");
            check(false, "twin resolves to its base id's model");
        }
    }
}

const Expose* expose_of(const PreparedDefinition& d, const char* name) {
    for (std::size_t i = 0; i < d.exposes_count; ++i)
        if (std::strcmp(d.exposes[i].name, name) == 0) return &d.exposes[i];
    return nullptr;
}
bool binds(const PreparedDefinition& d, std::uint8_t ep, std::uint16_t cluster) {
    for (std::size_t i = 0; i < d.bindings_count; ++i)
        if (d.bindings[i].endpoint == ep && d.bindings[i].cluster_id == cluster) return true;
    return false;
}

// Vendor changes of the window on existing definitions.
void test_vendor_fixes() {
    std::printf("Lock events, Yale LIA, Aqara curtain / T1, Ledvance, Schneider, Third Reality, Develco\n");
    // ZCL: operationEventNotification is 0x20, programmingEventNotification 0x21.
    { std::vector<std::uint8_t> f{0x09, 0x11, 0x20, 0x04, 0x02, 0x03, 0x00};
      auto d = dispatch(devices::yale::kDef_LIA, 0x0101, 1, std::span<const std::uint8_t>(f.data(), f.size()));
      check(r_str(d, "action", "unlock") && r_str(d, "action_source_name", "fingerprint") &&
            approx(r_float(d, "action_user"), 3.f), "LIA operation event 0x20 -> unlock by fingerprint, user 3"); }
    { std::vector<std::uint8_t> f{0x09, 0x12, 0x21, 0x00, 0x02, 0x07, 0x00};
      auto d = dispatch(devices::yale::kDef_LIA, 0x0101, 1, std::span<const std::uint8_t>(f.data(), f.size()));
      check(r_find(d, "action") == nullptr, "0x21 is not an operation event"); }
    // ZNMHLDJ01LM: Lumi curtain attributes on 0xFCC0 (manufacturer 0x115F).
    { Report r(0x115F); r.u8(0x0401, 0x10, 0).u8(0x0421, 0x20, 2).u8(0x0426, 0x20, 2);
      auto d = dispatch(devices::lumi::kDefZNMHLDJ01LM, 0xFCC0, 1, r.span());
      check(r_bool(d, "manual_open_close", true) && r_str(d, "status", "stopped") &&
            r_str(d, "calibration_status", "fully_calibrated"), "ZNMHLDJ01LM curtain attributes"); }
    { auto e = encode(devices::lumi::kDefZNMHLDJ01LM, "identify_beep", str("long"));
      check(e.ok && e.cluster == 0xFCC0 && e.frame.size() >= 3 && e.frame[1] == 0x5F && e.frame[2] == 0x11 &&
            e.frame.back() == 2, "ZNMHLDJ01LM identify_beep long, manufacturer-specific"); }
    // WSDCGQ12LM reports temperature / humidity / pressure / battery voltage (z2m v26.129.0 dropped the
    // batteryPercentageRemaining report: the device has no such attribute, the percentage comes from voltage).
    check(binds(devices::lumi::kDefWSDCGQ12LM, 1, 0x0402) && binds(devices::lumi::kDefWSDCGQ12LM, 1, 0x0403) &&
          devices::lumi::kDefWSDCGQ12LM.reports_count == 4 && expose_of(devices::lumi::kDefWSDCGQ12LM, "pressure"),
          "WSDCGQ12LM binds and reports its sensors");
    // Graduated definitions: what the registry hands out for these models.
    const auto& reg = registries();
    const std::span<const PreparedDefinition* const> all(reg.data(), reg.size());
    auto resolved = [&](const char* zm) { return find_definition(zm, "x", all); };
    { const auto* d = resolved("A60 RGBW T");
      check(d && expose_of(*d, "power_on_behavior"), "4058075729025 power_on_behavior"); }
    { const auto* d = resolved("TUBE_T8_CON_1200_16W_840ZBV");
      check(d && expose_of(*d, "brightness"), "4058075823976 brightness"); }
    { const auto* d = resolved("UFH");
      check(d && expose_of(*d, "demand_percentage") && expose_of(*d, "cycle_time"), "CCTFR6000 resolves with demand / cycle time"); }
    { const auto* d = resolved("3RDP01072Z");
      check(d && expose_of(*d, "metering_only_mode"), "3RDP01072Z resolves with metering_only_mode"); }
    { const auto* d = resolved("SPLZB-137");
      check(d && binds(*d, 2, 0x0006) && !binds(*d, 1, 0x0006), "SPLZB-137 resolves to the endpoint-2 binds"); }
    // CCTFR6000: demand per channel on 0xFF16.
    { Report r(0x105E); r.u8(0x0000, 0x20, 55);
      auto d = dispatch(devices::schneider::kDefSchneider_CCTFR6000, 0xFF16, 3, r.span());
      check(approx(r_float(d, "demand_percentage_3"), 55.f), "CCTFR6000 channel 3 demand 55 %"); }
    { auto e = encode(devices::schneider::kDefSchneider_CCTFR6000, "cycle_time", num(900));
      check(e.ok && e.cluster == 0xFF16 && e.frame.size() >= 3 && e.frame[1] == 0x5E && e.frame[2] == 0x10,
            "CCTFR6000 cycle_time write, manufacturer 0x105E"); }
    // 3RDP01072Z: metering-only mode per outlet.
    { Report r(0x1407); r.u8(0x0050, 0x20, 1);
      auto d = dispatch(devices::third_reality::kDefThirdReality_3RDP01072Z, 0xFF03, 2, r.span());
      check(r_bool(d, "metering_only_mode_2", true), "3RDP01072Z outlet 2 metering_only_mode"); }
    // Climax SRAC-23B-ZBSR max_duration 0..600.
    { const Expose* x = expose_of(devices::climax::kDef_SRAC_23B_ZBSR, "max_duration");
      check(x && x->value_max == 600, "SRAC-23B-ZBSR max_duration up to 600 s"); }
    // Develco: smoke alarm binds on its real endpoints; fault status.
    check(!binds(devices::develco::kDef_SMSZB_120, 1, 0x0402) && binds(devices::develco::kDef_SMSZB_120, 38, 0x0402) &&
          binds(devices::develco::kDef_SMSZB_120, 35, 0x000F), "SMSZB-120 binds endpoints 35 / 38");
    { Report r; r.u8(0x0067, 0x30, 7).u8(0x006F, 0x18, 1);
      auto d = dispatch(devices::develco::kDef_SMSZB_120, 0x000F, 35, r.span());
      check(r_str(d, "reliability", "unreliable_other") && r_bool(d, "fault", true), "SMSZB-120 reliability / fault"); }
    // Neo NAS-AB06B2 `_TZE200_nlrfgpny` was taken by an invented "TS0601_pressure".
    resolves(all, {"TS0601", "_TZE200_nlrfgpny", "NAS-AB06B2"});
}

// SONOFF sensors / relay and the HOBEIAN moves.
void test_snzb_06p() {
    using namespace devices::sonoff;
    const auto* def = find_definition("SNZB-06P", "SONOFF", {kSonoffRegistry, kSonoffRegistryCount});
    check(def != nullptr, "SNZB-06P resolves by model");
    if (!def) return;
    constexpr const char* keys[] = {"occupancy", "occupancy_timeout", "occupancy_sensitivity", "illumination"};
    check(def->exposes_count == std::size(keys), "SNZB-06P has four exposes");
    for (const char* key : keys) {
        bool found = false;
        for (std::size_t i = 0; i < def->exposes_count; ++i) {
            if (std::strcmp(key, def->exposes[i].name) == 0) found = true;
        }
        check(found, key);
    }

    for (std::uint8_t raw : {0, 1}) {
        Report motion;
        motion.u8(0, 0x18, raw);
        check(r_bool(dispatch(*def, 0x0406, 1, motion.span()), "occupancy", raw != 0), "occupancy report");
        Report light(0x1286);
        light.u8(0x2001, 0x20, raw);
        check(r_str(dispatch(*def, 0xFC11, 1, light.span()), "illumination", raw ? "bright" : "dim"), "light report");
    }

    constexpr std::uint8_t read_ids[] = {0, 0, 0x20, 0, 0x22, 0};
    check(def->config_steps_count == 1 && def->config_steps[0].op == ConfigStepOp::Read &&
          def->config_steps[0].cluster_id == 0x0406 && def->config_steps[0].endpoint == 1 &&
          def->config_steps[0].payload_len == sizeof(read_ids) &&
          std::memcmp(def->config_steps[0].payload, read_ids, sizeof(read_ids)) == 0, "configure reads three attributes");
    constexpr const char* levels[] = {"low", "medium", "high"};
    for (std::uint8_t raw = 1; raw <= 3; ++raw) {
        const std::uint8_t response[] = {0x18, 1, 0x01, 0, 0, 0, 0x18, 1,
                                         0x20, 0, 0, 0x21, 0x34, 0x12, 0x22, 0, 0, 0x20, raw};
        const auto result = dispatch(*def, 0x0406, 1, response);
        check(r_bool(result, "occupancy", true) && r_float(result, "occupancy_timeout") == 0x1234 &&
              r_str(result, "occupancy_sensitivity", levels[raw - 1]), "combined occupancy read response");
        const auto encoded = encode(*def, "occupancy_sensitivity", str(levels[raw - 1]));
        check(encoded.ok && encoded.cluster == 0x0406 &&
              encoded.frame == std::vector<std::uint8_t>{0x10, 0, 2, 0x22, 0, 0x20, raw}, "sensitivity write");
    }
    for (unsigned timeout : {15u, 65535u}) {
        const auto encoded = encode(*def, "occupancy_timeout", num(timeout));
        check(encoded.ok && encoded.cluster == 0x0406 &&
              encoded.frame == std::vector<std::uint8_t>{0x10, 0, 2, 0x20, 0, 0x21,
                  std::uint8_t(timeout), std::uint8_t(timeout >> 8)}, "timeout write at boundary");
    }
    for (double invalid : {14., 65536., 30.5}) {
        check(!encode(*def, "occupancy_timeout", num(invalid)).ok, "invalid timeout rejected");
    }
    check(!encode(*def, "occupancy_sensitivity", str("auto")).ok, "unknown sensitivity rejected");
    check(!encode(*def, "illumination", str("bright")).ok && !encode(*def, "occupancy", boolean(true)).ok,
          "sensor states cannot be set");
}

void test_sonoff_hobeian() {
    std::printf("SONOFF SNZB-02LD / 02WD / 02M / MINI-ZBD; HOBEIAN ZG-102ZA / 204Z / 223Z / 103Z\n");
    const auto& reg = registries();
    const std::span<const PreparedDefinition* const> all(reg.data(), reg.size());
    auto resolved = [&](const char* zm, const char* manu) { return find_definition(zm, manu, all); };
    { const auto* d = resolved("SNZB-02LD", "SONOFF");
      Report r; r.u16(0x0000, 0x29, 2150);
      check(d && approx(r_float(dispatch(*d, 0x0402, 1, r.span()), "temperature"), 21.5f), "SNZB-02LD temperature"); }
    { const auto* d = resolved("SNZB-02WD", "SONOFF");
      Report r; r.u16(0x0000, 0x21, 5530);
      check(d && approx(r_float(dispatch(*d, 0x0405, 1, r.span()), "humidity"), 55.3f), "SNZB-02WD humidity");
      auto e = d ? encode(*d, "humidity_calibration", num(-1.5)) : Encoded{};
      check(e.ok && e.cluster == 0xFC11 && e.frame.size() >= 2 &&
            e.frame[e.frame.size() - 2] == 0x6A && e.frame[e.frame.size() - 1] == 0xFF, "SNZB-02WD humidity_calibration -1.5 -> -150"); }
    { const auto* d = resolved("SNZB-02M", "SONOFF");
      Report r; r.u32(0x0004, 0x2B, 101325);
      check(d && approx(r_float(dispatch(*d, 0x0403, 1, r.span()), "pressure"), 1013.25f, 0.01f), "SNZB-02M pressure from 0x0004"); }
    { const auto* d = resolved("ZBMINIR2", "SONOFF");
      Report r; r.u8(0x0028, 0x20, 2);
      check(d && r_str(dispatch(*d, 0xFC11, 1, r.span()), "action", "double_click"), "ZBMINIR2 0x0028 -> double_click"); }
    const Want wants[] = {
        {"ZG-102Z", "HOBEIAN", "ZG-102ZA"},
        {"HS118Z", "HYSYIOT", "ZG-223Z"}, {"ZG-223Z", "HOBEIAN", "ZG-223Z"}, {"TS0601", "_TZE200_gt1gge3x", "ZG-223Z"},
        {"TS0601", "_TZE200_yjryxpot", "ZG-102ZM"}, {"ZG-103Z", "HOBEIAN", "ZG-103Z"},
        {"AY-101Z", "AOYAN  ", "TS0203"},
    };
    for (const Want& w : wants) resolves(all, w);
    { const auto* d = resolved("ZG-204Z", "HOBEIAN");
      auto f = ias_notif(0x000D);   // motion + tamper + battery_low bits
      auto r = d ? dispatch(*d, 0x0500, 1, std::span<const std::uint8_t>(f.data(), f.size())) : DispatchResult{};
      check(d && r_bool(r, "occupancy", true) && r_find(r, "tamper") == nullptr && r_find(r, "battery_low") == nullptr,
            "ZG-204Z zone: occupancy only"); }
    { const auto* d = resolved("ZG-102Z", "HOBEIAN");
      Report r; r.u16(0x0002, 0x19, 0x0000);
      auto x = d ? dispatch(*d, 0x0500, 1, r.span()) : DispatchResult{};
      check(d && r_bool(x, "contact", true), "ZG-102ZA zoneStatus report 0 -> contact"); }
    { const auto* d = resolved("TS0601", "_TZE200_gt1gge3x");
      RuntimeContext ctx{}; FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{};
      if (d) dp_enum(*d, 1, 1, ctx, o);
      check(d && str_is(o, "rainwater", "raining"), "ZG-223Z DP1 -> raining"); }
}

// Tuya TS0001 / cover_1 / TO-Q-SYS-JZT and Namron 540139X.
void test_tuya_namron() {
    std::printf("TS0001 p26flek3, TS0601_cover_1 tilt, TO-Q-SYS-JZT, Namron 540139X\n");
    const auto& reg = registries();
    const std::span<const PreparedDefinition* const> all(reg.data(), reg.size());
    auto resolved = [&](const char* zm, const char* manu) { return find_definition(zm, manu, all); };
    RuntimeContext ctx{};
    { const auto* d = resolved("TS0001", "_TZ3000_p26flek3");
      Report r; r.u8(0x8001, 0x30, 2);
      auto x = d ? dispatch(*d, 0x0006, 1, r.span()) : DispatchResult{};
      check(d && r_str(x, "indicator_mode", "on/off") && expose_of(*d, "switch_type"), "TS0001 p26flek3 indicator_mode + switch_type"); }
    { const auto* d = resolved("TS0601", "_TZE204_wzre8hu2");
      FixedPayload<ZHC_FIXED_PAYLOAD_CAP> o{};
      if (d) dp_num(*d, 21, 90, ctx, o);
      check(d && approx(float_of(o, "tilt"), 50.f, 0.1f) && approx(float_of(o, "flip_angle"), 90.f), "cover_1 wzre8hu2 DP21 90 -> tilt 50 %");
      auto e = d ? encode(*d, "tilt", num(50)) : Encoded{};
      check(e.ok && e.cluster == 0xEF00 && e.frame.size() >= 4 && e.frame.back() == 90, "cover_1 tilt 50 % -> DP21 90"); }
    { const auto* d = resolved("TS0601", "_TZE284_6ocnqlhn");
      FixedPayload<ZHC_FIXED_PAYLOAD_CAP> a{}, b{}, c{};
      if (d) { dp_num(*d, 32, 5000, ctx, a); dp_num(*d, 32, 50, ctx, b); dp_num(*d, 140, 4, ctx, c); }
      check(d && approx(float_of(a, "ac_frequency"), 50.f) && approx(float_of(b, "ac_frequency"), 50.f) &&
            approx(float_of(c, "lcd_brightness"), 80.f, 0.01f), "TO-Q-SYS-JZT ac_frequency rule and lcd_brightness x20"); }
    { const auto* d = resolved("5401392", "Namron AS");
      Report r; r.u8(0x0000, 0x30, 1);
      auto x = d ? dispatch(*d, 0x0204, 1, r.span()) : DispatchResult{};
      check(d && r_str(x, "temperature_display_mode", "fahrenheit"), "Namron 540139X temperature_display_mode"); }
}

}  // namespace

int main() {
    std::printf("== z2m parity window v26.105.0 -> v26.115.1 ==\n");
    test_illuminance_lux();
    test_attr_map_and_write_multiplier();
    test_zosung_learn_stop();
    test_tuya_covers();
    test_tuya_thermostats_meters();
    test_misc_fixes();
    test_new_devices();
    test_new_zcl_devices();
    test_detects_and_graduations();
    test_twin_pins();
    test_vendor_fixes();
    test_sonoff_hobeian();
    test_snzb_06p();
    test_tuya_namron();
    if (g_failures) { std::printf("FAILED: %d check(s)\n", g_failures); return 1; }
    std::printf("all parity-26115 checks passed\n");
    return 0;
}
